#pragma once
#include <cmath>
#include <atomic>
#include <array>
#include <cstdint>

namespace sl
{
// RBJ peaking biquad, direct form II transposed, stereo.
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1[2] {}, z2[2] {};

    void setPeak (double fs, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * M_PI * f / fs;
        const double alpha = std::sin (w) / (2.0 * q);
        const double c = std::cos (w);
        const double a0 = 1.0 + alpha / A;
        b0 = (1.0 + alpha * A) / a0;
        b1 = (-2.0 * c) / a0;
        b2 = (1.0 - alpha * A) / a0;
        a1 = (-2.0 * c) / a0;
        a2 = (1.0 - alpha / A) / a0;
    }

    void setBypass() { b0 = 1; b1 = b2 = a1 = a2 = 0; }
    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }

    inline float process (int ch, float x)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }

    // magnitude in dB at frequency f
    double magnitudeDb (double fs, double f) const
    {
        const double w = 2.0 * M_PI * f / fs;
        const double cr = std::cos (w), ci = -std::sin (w);
        const double c2r = std::cos (2 * w), c2i = -std::sin (2 * w);
        const double nr = b0 + b1 * cr + b2 * c2r, ni = b1 * ci + b2 * c2i;
        const double dr = 1 + a1 * cr + a2 * c2r, di = a1 * ci + a2 * c2i;
        return 10.0 * std::log10 ((nr * nr + ni * ni) / (dr * dr + di * di));
    }
};

// Paul Kellet's pink noise
struct PinkNoise
{
    double b[7] {};
    uint32_t seed = 22222;
    inline float white() { seed = seed * 196314165u + 907633515u; return (float) ((int32_t) seed) * (1.0f / 2147483648.0f); }
    inline float next()
    {
        const double w = white();
        b[0] = 0.99886 * b[0] + w * 0.0555179;
        b[1] = 0.99332 * b[1] + w * 0.0750759;
        b[2] = 0.96900 * b[2] + w * 0.1538520;
        b[3] = 0.86650 * b[3] + w * 0.3104856;
        b[4] = 0.55000 * b[4] + w * 0.5329522;
        b[5] = -0.7616 * b[5] - w * 0.0168980;
        const double p = b[0] + b[1] + b[2] + b[3] + b[4] + b[5] + b[6] + w * 0.5362;
        b[6] = w * 0.115926;
        return (float) (p * 0.11);
    }
};

// One EQ move: frequency, gain (signed dB), Q
struct EqMove
{
    float freq = 1000.0f, gainDb = 0.0f, q = 1.4f;
};

enum class Listen : int { Clean = 0, Task = 1, Answer = 2 };
enum class Source : int { Input = 0, Pink = 1 };

// Audio engine: always computes clean / task / answer paths and crossfades between them.
class Engine
{
public:
    std::atomic<int> listen { (int) Listen::Clean };
    std::atomic<int> source { (int) Source::Input };
    std::atomic<float> outGainDb { 0.0f };
    std::atomic<bool> loudnessMatch { true };
    std::atomic<float> inLevel { 0.0f }, outLevel { 0.0f };

    void setTask (EqMove m)   { pendingTask = m;   taskVersion.fetch_add (1); }
    void setAnswer (EqMove m) { pendingAnswer = m; answerVersion.fetch_add (1); }

    void prepare (double sampleRate)
    {
        fs = sampleRate > 0 ? sampleRate : 48000.0;
        task.reset(); answer.reset();
        appliedTask = appliedAnswer = -1;
        fadeStep = (float) (1.0 / (0.015 * fs)); // 15 ms crossfade
        const double rmsTime = 1.5;
        rmsCoef = (float) std::exp (-1.0 / (rmsTime * fs));
        gainSmooth = (float) std::exp (-1.0 / (0.3 * fs));
    }

    void process (const float* const* in, int numIn, float* const* out, int numOut, int n)
    {
        updateCoefs();
        const int target = listen.load();
        const bool pink = source.load() == (int) Source::Pink;
        const float outG = std::pow (10.0f, outGainDb.load() / 20.0f);
        const bool match = loudnessMatch.load();
        float inPk = 0, outPk = 0;

        for (int i = 0; i < n; ++i)
        {
            float x[2];
            if (pink)
            {
                const float p = noise.next() * 0.5f;
                x[0] = x[1] = p;
            }
            else
            {
                x[0] = numIn > 0 && in[0] ? in[0][i] : 0.0f;
                x[1] = numIn > 1 && in[1] ? in[1][i] : x[0];
            }

            // move crossfade weights toward target
            for (int k = 0; k < 3; ++k)
            {
                const float t = (k == target) ? 1.0f : 0.0f;
                if (w[k] < t) w[k] = std::fmin (t, w[k] + fadeStep);
                else if (w[k] > t) w[k] = std::fmax (t, w[k] - fadeStep);
            }

            float ms[3] = { 0, 0, 0 };
            for (int ch = 0; ch < 2; ++ch)
            {
                const float c = x[ch];
                const float t = task.process (ch, c);
                const float a = answer.process (ch, c);
                ms[0] += c * c; ms[1] += t * t; ms[2] += a * a;
                const float y = w[0] * c + w[1] * t * gComp[1] + w[2] * a * gComp[2];
                const float o = y * outG;
                if (ch < numOut && out[ch]) out[ch][i] = o;
                inPk = std::fmax (inPk, std::fabs (c));
                outPk = std::fmax (outPk, std::fabs (o));
            }
            for (int k = 0; k < 3; ++k)
                rms[k] = rmsCoef * rms[k] + (1.0f - rmsCoef) * ms[k] * 0.5f;

            for (int k = 1; k < 3; ++k)
            {
                float want = 1.0f;
                if (match && rms[k] > 1e-9f && rms[0] > 1e-9f)
                    want = std::fmin (4.0f, std::fmax (0.25f, std::sqrt (rms[0] / rms[k])));
                gComp[k] = gainSmooth * gComp[k] + (1.0f - gainSmooth) * want;
            }
        }
        for (int ch = 2; ch < numOut; ++ch)
            if (out[ch]) for (int i = 0; i < n; ++i) out[ch][i] = 0.0f;

        inLevel.store (std::fmax (inPk, inLevel.load() * 0.8f));
        outLevel.store (std::fmax (outPk, outLevel.load() * 0.8f));
    }

    double sampleRate() const { return fs; }
    float compensationDb (int k) const { return 20.0f * std::log10 (gComp[k]); }

private:
    void updateCoefs()
    {
        const int tv = taskVersion.load();
        if (tv != appliedTask)
        {
            const EqMove m = pendingTask;
            if (m.gainDb == 0.0f) task.setBypass(); else task.setPeak (fs, m.freq, m.q, m.gainDb);
            appliedTask = tv;
        }
        const int av = answerVersion.load();
        if (av != appliedAnswer)
        {
            const EqMove m = pendingAnswer;
            if (m.gainDb == 0.0f) answer.setBypass(); else answer.setPeak (fs, m.freq, m.q, m.gainDb);
            appliedAnswer = av;
        }
    }

    double fs = 48000.0;
    Biquad task, answer;
    PinkNoise noise;
    EqMove pendingTask, pendingAnswer; // written from UI thread before version bump (benign: small POD)
    std::atomic<int> taskVersion { 0 }, answerVersion { 0 };
    int appliedTask = -1, appliedAnswer = -1;
    float w[3] { 1.0f, 0.0f, 0.0f };
    float fadeStep = 0.001f;
    float rms[3] { 0, 0, 0 };
    float gComp[3] { 1.0f, 1.0f, 1.0f };
    float rmsCoef = 0.9999f, gainSmooth = 0.999f;
};

// ---------- quiz logic ----------
inline const float* isoThirds (int& count)
{
    static const float f[] = { 25, 31.5f, 40, 50, 63, 80, 100, 125, 160, 200, 250, 315, 400, 500, 630, 800,
                               1000, 1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000 };
    count = (int) (sizeof (f) / sizeof (f[0]));
    return f;
}
inline const float* isoOctaves (int& count)
{
    static const float f[] = { 31.5f, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000 };
    count = 10; return f;
}

// Points for one answer: frequency distance in octaves + direction.
inline int scoreAnswer (float correctF, float correctGain, float answerF, float answerGain)
{
    const double d = std::fabs (std::log2 (answerF / correctF));
    int pts = 0;
    if (d < 0.05) pts = 100;
    else if (d <= 0.34) pts = 70;
    else if (d <= 0.67) pts = 40;
    else if (d <= 1.01) pts = 20;
    const bool dirOk = (correctGain > 0) == (answerGain > 0);
    if (! dirOk) pts /= 2;
    return pts;
}
} // namespace sl
