#pragma once
#include <cmath>
#include <atomic>
#include <array>
#include <cstdint>
#include <vector>
#include <mutex>
#include <algorithm>
#include <random>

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

    // RBJ shelves with slope S (the reference app uses S = 1.2)
    void setShelf (double fs, double f, double S, double gainDb, bool high)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * M_PI * f / fs;
        const double c = std::cos (w), sn = std::sin (w);
        const double arg = std::max (0.0, (A + 1.0 / A) * (1.0 / S - 1.0) + 2.0);
        const double alpha = sn / 2.0 * std::sqrt (arg);
        const double sq = 2.0 * std::sqrt (A) * alpha;
        double B0, B1, B2, A0, A1, A2;
        if (! high)
        {
            B0 = A * ((A + 1) - (A - 1) * c + sq);
            B1 = 2 * A * ((A - 1) - (A + 1) * c);
            B2 = A * ((A + 1) - (A - 1) * c - sq);
            A0 = (A + 1) + (A - 1) * c + sq;
            A1 = -2 * ((A - 1) + (A + 1) * c);
            A2 = (A + 1) + (A - 1) * c - sq;
        }
        else
        {
            B0 = A * ((A + 1) + (A - 1) * c + sq);
            B1 = -2 * A * ((A - 1) + (A + 1) * c);
            B2 = A * ((A + 1) + (A - 1) * c - sq);
            A0 = (A + 1) - (A - 1) * c + sq;
            A1 = 2 * ((A - 1) - (A + 1) * c);
            A2 = (A + 1) - (A - 1) * c - sq;
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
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
enum FilterType : int { Bell = 0, LowShelf = 1, HighShelf = 2 };
struct EqMove
{
    float freq = 1000.0f, gainDb = 0.0f, q = 1.2f;
    int type = Bell;
};
constexpr double shelfSlope = 1.2;

// A cascade of peaking filters (one EQ "picture": up to 31 moves)
struct Cascade
{
    static constexpr int maxBands = 31;
    Biquad b[maxBands];
    int n = 0;
    void set (double fs, const std::vector<EqMove>& moves)
    {
        n = 0;
        for (auto& m : moves)
            if (n < maxBands && m.gainDb != 0.0f)
            {
                if (m.type == Bell) b[n].setPeak (fs, m.freq, m.q, m.gainDb);
                else b[n].setShelf (fs, m.freq, shelfSlope, m.gainDb, m.type == HighShelf);
                ++n;
            }
    }
    inline float process (int ch, float x) { for (int i = 0; i < n; ++i) x = b[i].process (ch, x); return x; }
    void reset() { for (auto& f : b) f.reset(); }
    double magnitudeDb (double fs, double f) const { double s = 0; for (int i = 0; i < n; ++i) s += b[i].magnitudeDb (fs, f); return s; }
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

    void setTask (const std::vector<EqMove>& m)   { std::lock_guard<std::mutex> l (mx); pendingTask = m;   taskVersion.fetch_add (1); }
    void setAnswer (const std::vector<EqMove>& m) { std::lock_guard<std::mutex> l (mx); pendingAnswer = m; answerVersion.fetch_add (1); }

    void prepare (double sampleRate)
    {
        fs = sampleRate > 0 ? sampleRate : 48000.0;
        task.reset(); answer.reset();
        appliedTask = appliedAnswer = -1;
        fadeStep = (float) (1.0 / (0.015 * fs)); // 15 ms crossfade
        rmsCoef = (float) std::exp (-1.0 / (1.5 * fs));
        gainSmooth = (float) std::exp (-1.0 / (0.01 * fs));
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
            if (pink) { const float p = noise.next() * 0.5f; x[0] = x[1] = p; }
            else
            {
                x[0] = numIn > 0 && in[0] ? in[0][i] : 0.0f;
                x[1] = numIn > 1 && in[1] ? in[1][i] : x[0];
            }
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
                const float o = (w[0] * c + w[1] * t * gComp[1] + w[2] * a * gComp[2]) * outG;
                if (ch < numOut && out[ch]) out[ch][i] = o;
                inPk = std::fmax (inPk, std::fabs (c));
                outPk = std::fmax (outPk, std::fabs (o));
            }
            (void) ms;
            for (int k = 1; k < 3; ++k)
            {
                const float want = match ? staticComp[k] : 1.0f;
                gComp[k] = gainSmooth * gComp[k] + (1.0f - gainSmooth) * want;
            }
        }
        for (int ch = 2; ch < numOut; ++ch)
            if (out[ch]) for (int i = 0; i < n; ++i) out[ch][i] = 0.0f;
        inLevel.store (std::fmax (inPk, inLevel.load() * 0.8f));
        outLevel.store (std::fmax (outPk, outLevel.load() * 0.8f));
    }

    double sampleRate() const { return fs; }

private:
    void updateCoefs()
    {
        const int tv = taskVersion.load(), av = answerVersion.load();
        if (tv == appliedTask && av == appliedAnswer) return;
        std::unique_lock<std::mutex> l (mx, std::try_to_lock);
        if (! l.owns_lock()) return;
        if (tv != appliedTask)   { task.set (fs, pendingTask);     appliedTask = tv;   staticComp[1] = loudnessComp (task); }
        if (av != appliedAnswer) { answer.set (fs, pendingAnswer); appliedAnswer = av; staticComp[2] = loudnessComp (answer); }
    }

    // Static loudness compensation: inverse of the filter's average power gain over
    // 63 Hz..12.5 kHz with equal weight per third octave (≈ pink / music spectrum).
    float loudnessComp (const Cascade& c) const
    {
        double sum = 0; int n = 0;
        for (double f = 63.0; f <= 12600.0; f *= std::pow (2.0, 1.0 / 6.0), ++n)
            sum += std::pow (10.0, c.magnitudeDb (fs, f) / 10.0);
        const double p = n > 0 ? sum / n : 1.0;
        return (float) (1.0 / std::sqrt (std::max (1e-6, p)));
    }
    float staticComp[3] { 1.0f, 1.0f, 1.0f };

    double fs = 48000.0;
    Cascade task, answer;
    PinkNoise noise;
    std::mutex mx;
    std::vector<EqMove> pendingTask, pendingAnswer;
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

// All 31 ISO third-octave centres 20 Hz .. 20 kHz
inline std::vector<float> iso31()
{
    return { 20, 25, 31.5f, 40, 50, 63, 80, 100, 125, 160, 200, 250, 315, 400, 500, 630, 800,
             1000, 1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000, 20000 };
}

// N candidate bands taken from the third-octave grid, spread as far apart as possible.
// N < 31: evenly over 80 Hz .. 16 kHz (24 thirds); N >= 31: all 31 bands.
// Bands chosen for learning: start from the most important ones (250 Hz, 1 kHz, 4 kHz) and add the next important ones.
inline std::vector<float> importantBands (int n)
{
    // Grzegorz's own TrainYourEars progression: each set keeps the previous bands and adds one
    // (4: 125/800/4k/8k, 5: +200, 6: +2k, 7: +400, 8: +1.25k, 9: +12.5k, 10: +1k, 11: +315, 12: +2.5k,
    //  13: +6.3k, 14: +630, 15: +3.15k, 16: +5k, then on to the 23 thirds 100 Hz..16 kHz, then all 31)
    static const float prio[] = { 125, 800, 4000, 8000, 200, 2000, 400, 1250, 12500, 1000, 315, 2500, 6300, 630, 3150, 5000,
                                  250, 500, 160, 1600, 10000, 100, 16000, 80, 63, 50, 40, 31.5f, 25, 20, 20000 };
    n = std::max (1, std::min (31, n));
    std::vector<float> v (prio, prio + n);
    std::sort (v.begin(), v.end());
    return v;
}

inline std::vector<float> spreadBands (int n)
{
    auto all = iso31();
    if (n >= 31) return all;
    n = std::max (1, n);
    const int lo = 6, hi = 29; // 80 Hz .. 16 kHz
    std::vector<float> v;
    for (int i = 0; i < n; ++i)
    {
        const int idx = n == 1 ? (lo + hi) / 2 : lo + (int) std::lround (i * (hi - lo) / (double) (n - 1));
        if (v.empty() || v.back() != all[(size_t) idx]) v.push_back (all[(size_t) idx]);
    }
    return v;
}

// Pick k distinct indices out of n, preferring sets where no two are neighbours.
template <typename Rng>
inline std::vector<int> pickSpread (int n, int k, Rng& rng)
{
    k = std::min (k, n);
    std::vector<int> best; int bestGap = -1;
    std::vector<int> idx (n); for (int i = 0; i < n; ++i) idx[i] = i;
    for (int t = 0; t < 300; ++t)
    {
        std::shuffle (idx.begin(), idx.end(), rng);
        std::vector<int> s (idx.begin(), idx.begin() + k);
        std::sort (s.begin(), s.end());
        int gap = 1000;
        for (size_t i = 1; i < s.size(); ++i) gap = std::min (gap, s[i] - s[i - 1]);
        if (gap > bestGap) { bestGap = gap; best = s; }
        if (gap >= 3 || (gap >= 2 && t > 100)) break;
    }
    return best;
}

// Index on the third-octave grid (distance in grid steps, like the reference app)
inline double gridIndex (float f) { return 3.0 * std::log2 (f / 1000.0); }

// TYE-compatible score for one band (Bell only, same Q):
//   f1 = 1 - steps/28, g1 = 1 - |dG|/36, g2 = g1*f1, q3 = t3 = f1*g2
//   score = (f1^2 + g2^1.5 + q3 + t3) / 4 * 100
inline double typeMatch (int s, int a)
{
    if (s == a) return 1.0;
    if (s == Bell || a == Bell) return 0.6;
    return 0.15; // low shelf vs high shelf
}

inline int scoreAnswer (float correctF, float correctGain, float answerF, float answerGain, int correctType = Bell, int answerType = Bell)
{
    const double steps = std::fabs (std::round (gridIndex (answerF) - gridIndex (correctF)));
    const double f1 = std::max (0.0, 1.0 - steps / 28.0);
    const double g1 = std::max (0.0, 1.0 - std::fabs (correctGain - answerGain) / 36.0);
    const double g2 = g1 * f1;
    const double q3 = f1 * g2, t3 = typeMatch (correctType, answerType) * f1 * g2;
    return (int) std::lround ((f1 * f1 + std::pow (g2, 1.5) + q3 + t3) / 4.0 * 100.0);
}
// Multi-point score: each correct move is matched with the closest unused answer (greedy by distance).
inline int scoreMulti (const std::vector<EqMove>& correct, const std::vector<EqMove>& ans, std::vector<int>* perMove = nullptr, std::vector<int>* pairOut = nullptr)
{
    if (correct.empty()) return 0;
    struct P { double d; int c, a; };
    std::vector<P> ps;
    for (int c = 0; c < (int) correct.size(); ++c)
        for (int a = 0; a < (int) ans.size(); ++a)
            ps.push_back ({ 100.0 - scoreAnswer (correct[(size_t) c].freq, correct[(size_t) c].gainDb, ans[(size_t) a].freq, ans[(size_t) a].gainDb, correct[(size_t) c].type, ans[(size_t) a].type), c, a });
    std::sort (ps.begin(), ps.end(), [] (auto& x, auto& y) { return x.d < y.d; });
    std::vector<int> pts (correct.size(), 0);
    std::vector<bool> usedC (correct.size()), usedA (ans.size());
    std::vector<int> pair (correct.size(), -1);
    for (auto& p : ps)
        if (! usedC[(size_t) p.c] && ! usedA[(size_t) p.a])
        {
            usedC[(size_t) p.c] = usedA[(size_t) p.a] = true;
            pair[(size_t) p.c] = p.a;
            pts[(size_t) p.c] = scoreAnswer (correct[(size_t) p.c].freq, correct[(size_t) p.c].gainDb, ans[(size_t) p.a].freq, ans[(size_t) p.a].gainDb, correct[(size_t) p.c].type, ans[(size_t) p.a].type);
        }
    int sum = 0; for (int x : pts) sum += x;
    if (perMove) *perMove = pts;
    if (pairOut) *pairOut = pair;
    return sum / (int) correct.size();
}
} // namespace sl
