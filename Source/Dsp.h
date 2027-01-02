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

    // a centre at or above Nyquist would make the filter unstable (e.g. AirPods in 16 kHz call mode)
    static bool tooHigh (double fs, double f) { return f >= 0.49 * fs; }

    void setPeak (double fs, double f, double q, double gainDb)
    {
        if (tooHigh (fs, f)) { setBypass(); return; }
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
        if (tooHigh (fs, f)) { setBypass(); return; }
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

// Stereo-linked safety limiter with lookahead: never lets a sample over the ceiling and does
// nothing at all below it, so boosted material cannot crackle and give the answer away.
class Limiter
{
public:
    static constexpr int N = 64;
    static constexpr float ceiling = 0.89f; // -1 dBFS
    void prepare (double fs) { rel = (float) (1.0 - std::exp (-1.0 / (0.12 * fs))); reset(); }
    void reset()
    {
        for (int i = 0; i < N; ++i) { dl[0][i] = dl[1][i] = 0; need[i] = hold[i] = 1.0f; }
        pos = 0; env = 1.0f; sum = N; idle = 2 * N;
    }
    void process (float& l, float& r)
    {
        const float pk = std::fmax (std::fabs (l), std::fabs (r));
        const float g = pk > ceiling ? ceiling / pk : 1.0f;
        need[pos] = g;
        if (g < 1.0f) idle = 0; else if (idle < 2 * N) ++idle;
        float m = 1.0f;
        if (idle < N) for (float v : need) m = std::fmin (m, v);
        env = m < env ? m : env + (m - env) * rel;
        if (env > 0.99999f) env = 1.0f;
        sum += env - hold[pos];
        hold[pos] = env;
        const int next = (pos + 1) % N;
        if (next == 0) { sum = 0; for (float v : hold) sum += v; } // no rounding drift
        const float gain = std::fmin (1.0f, (float) (sum / N));
        std::swap (l, dl[0][pos]); std::swap (r, dl[1][pos]);
        l = dl[0][next] * gain; r = dl[1][next] * gain;
        pos = next;
        reduction = std::fmin (reduction, gain);
    }
    float reduction = 1.0f; // lowest gain since the caller last reset it
private:
    float dl[2][N] {}, need[N] {}, hold[N] {};
    double sum = N;
    float env = 1.0f, rel = 0.0002f;
    int pos = 0, idle = 0;
};

// One EQ path that changes its curve without a click: the new curve starts in a second, clean
// cascade and the two are crossfaded.
struct SmoothEq
{
    Cascade c[2];
    float comp[2] { 1.0f, 1.0f };
    int act = 0;
    float x = 1.0f; // weight of the active cascade

    bool busy() const { return x < 1.0f; }
    void begin (double fs, const std::vector<EqMove>& m, float compensation)
    {
        act ^= 1;
        c[act].reset();
        c[act].set (fs, m);
        comp[act] = compensation;
        x = 0.0f;
    }
    void reset() { c[0].reset(); c[1].reset(); x = 1.0f; }
    void process (const float* in, float* out, float match)   // match 0..1: how much of the loudness compensation is in
    {
        const float ga = 1.0f + (comp[act] - 1.0f) * match, gb = 1.0f + (comp[act ^ 1] - 1.0f) * match;
        for (int ch = 0; ch < 2; ++ch)
        {
            out[ch] = c[act].process (ch, in[ch]) * ga;
            if (x < 1.0f) out[ch] = out[ch] * x + c[act ^ 1].process (ch, in[ch]) * gb * (1.0f - x);
        }
    }
    void advance (float step) { if (x < 1.0f) x = std::fmin (1.0f, x + step); }
};

// Audio engine: always computes clean / task / answer paths and crossfades between them.
class Engine
{
public:
    std::atomic<int> listen { (int) Listen::Clean };
    std::atomic<int> source { (int) Source::Input };
    std::atomic<float> outGainDb { 0.0f };
    std::atomic<bool> loudnessMatch { true };
    std::atomic<bool> inputArmed { true };      // false: ignore the input (a device we did not choose)
    std::atomic<float> inLevel { 0.0f };        // what is being played into the exercise
    std::atomic<float> rawIn { 0.0f };          // the input device alone
    std::atomic<float> limiterGain { 1.0f };    // below 1 while the safety limiter works

    void setTask (const std::vector<EqMove>& m)   { std::lock_guard<std::mutex> l (mx); pendingTask = m;   taskVersion.fetch_add (1); }
    void setAnswer (const std::vector<EqMove>& m) { std::lock_guard<std::mutex> l (mx); pendingAnswer = m; answerVersion.fetch_add (1); }

    void prepare (double sampleRate)
    {
        fs = sampleRate > 0 ? sampleRate : 48000.0;
        task.reset(); answer.reset();
        appliedTask = appliedAnswer = -1;
        fadeStep = (float) (1.0 / (0.015 * fs)); // 15 ms crossfade
        smooth = (float) (1.0 - std::exp (-1.0 / (0.01 * fs)));
        outG = std::pow (10.0f, outGainDb.load() / 20.0f);
        armed = 0.0f;
        matchMix = loudnessMatch.load() ? 1.0f : 0.0f;
        limiter.prepare (fs);
    }

    void process (const float* const* in, int numIn, float* const* out, int numOut, int n)
    {
        updateCurves();
        const int target = listen.load();
        const float pinkT = source.load() == (int) Source::Pink ? 1.0f : 0.0f;
        const float outT = std::pow (10.0f, outGainDb.load() / 20.0f);
        const float armT = inputArmed.load() ? 1.0f : 0.0f;
        const float matchT = loudnessMatch.load() ? 1.0f : 0.0f;
        float inPk = 0, rawPk = 0;
        bool broken = false;
        limiter.reduction = 1.0f;

        for (int i = 0; i < n; ++i)
        {
            auto ramp = [this] (float& v, float t) { if (v < t) v = std::fmin (t, v + fadeStep); else if (v > t) v = std::fmax (t, v - fadeStep); };
            ramp (pinkMix, pinkT);
            ramp (armed, armT);
            ramp (matchMix, matchT);
            for (int k = 0; k < 3; ++k) ramp (w[k], k == target ? 1.0f : 0.0f);
            outG += (outT - outG) * smooth;

            float x[2];
            x[0] = numIn > 0 && in[0] ? in[0][i] : 0.0f;
            x[1] = numIn > 1 && in[1] ? in[1][i] : x[0];
            for (float& v : x) { if (! std::isfinite (v)) v = 0.0f; v *= armed; }
            rawPk = std::fmax (rawPk, std::fmax (std::fabs (x[0]), std::fabs (x[1])));
            if (pinkMix > 0.0f)
            {
                const float p = noise.next() * 0.5f * pinkMix;
                for (float& v : x) v = v * (1.0f - pinkMix) + p;
            }
            inPk = std::fmax (inPk, std::fmax (std::fabs (x[0]), std::fabs (x[1])));

            float t[2], a[2], o[2];
            task.process (x, t, matchMix);
            answer.process (x, a, matchMix);
            task.advance (fadeStep); answer.advance (fadeStep);
            for (int ch = 0; ch < 2; ++ch)
            {
                o[ch] = (w[0] * x[ch] + w[1] * t[ch] + w[2] * a[ch]) * outG;
                if (! std::isfinite (o[ch])) { o[ch] = 0.0f; broken = true; }
            }
            limiter.process (o[0], o[1]);
            if (numOut == 1) { if (out[0]) out[0][i] = 0.5f * (o[0] + o[1]); }
            else for (int ch = 0; ch < 2 && ch < numOut; ++ch) if (out[ch]) out[ch][i] = o[ch];
        }
        for (int ch = 2; ch < numOut; ++ch)
            if (out[ch]) for (int i = 0; i < n; ++i) out[ch][i] = 0.0f;
        if (broken) { task.reset(); answer.reset(); limiter.reset(); }
        inLevel.store (std::fmax (inPk, inLevel.load() * 0.8f));
        rawIn.store (rawPk);
        limiterGain.store (limiter.reduction);
    }

    double sampleRate() const { return fs; }

    // Static loudness compensation: inverse of how much the EQ changes the K-weighted (BS.1770)
    // power of typical music (pink spectrum falling a further 1.5 dB per octave).
    static float loudnessComp (double fs, const std::vector<EqMove>& m)
    {
        Cascade c; c.set (fs, m);
        Biquad k1, k2; // the BS.1770 pre-filter, given for 48 kHz
        k1.b0 = 1.53512485958697; k1.b1 = -2.69169618940638; k1.b2 = 1.19839281085285; k1.a1 = -1.69065929318241; k1.a2 = 0.73248077421585;
        k2.b0 = 1.0; k2.b1 = -2.0; k2.b2 = 1.0; k2.a1 = -1.99004745483398; k2.a2 = 0.99007225036621;
        double sum = 0, ref = 0;
        for (double f = 31.5; f <= 16000.0 && f < 0.45 * fs; f *= std::pow (2.0, 1.0 / 6.0))
        {
            const double wt = std::pow (10.0, (k1.magnitudeDb (48000, f) + k2.magnitudeDb (48000, f) - 1.5 * std::log2 (f / 100.0)) / 10.0);
            ref += wt;
            sum += wt * std::pow (10.0, c.magnitudeDb (fs, f) / 10.0);
        }
        return sum > 0 ? (float) std::sqrt (ref / sum) : 1.0f;
    }

private:
    void updateCurves()
    {
        const int tv = taskVersion.load(), av = answerVersion.load();
        const bool doT = tv != appliedTask && ! task.busy(), doA = av != appliedAnswer && ! answer.busy();
        if (! doT && ! doA) return;
        std::unique_lock<std::mutex> l (mx, std::try_to_lock);
        if (! l.owns_lock()) return;
        if (doT) { task.begin (fs, pendingTask, loudnessComp (fs, pendingTask)); appliedTask = tv; }
        if (doA) { answer.begin (fs, pendingAnswer, loudnessComp (fs, pendingAnswer)); appliedAnswer = av; }
    }

    double fs = 48000.0;
    SmoothEq task, answer;
    Limiter limiter;
    PinkNoise noise;
    std::mutex mx;
    std::vector<EqMove> pendingTask, pendingAnswer;
    std::atomic<int> taskVersion { 0 }, answerVersion { 0 };
    int appliedTask = -1, appliedAnswer = -1;
    float w[3] { 1.0f, 0.0f, 0.0f };
    float pinkMix = 0.0f, armed = 0.0f, outG = 1.0f, matchMix = 1.0f;
    float fadeStep = 0.001f, smooth = 0.002f;
};

// ---------- quiz logic ----------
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

// shelves only where you can hear them
inline bool lowShelfOk (float f)  { return f >= 63.0f && f <= 500.0f; }
inline bool highShelfOk (float f) { return f >= 2000.0f && f <= 12500.0f; }

// Draws one question: k EQ moves on different bands. Every band of the set can come up; bands are at
// least 0.6 octave apart, and a draw where neighbouring moves cancel each other is thrown away
// (each move must keep 60% of its effect at its own frequency).
// dirMode: 1 boost, 2 cut, 3 both. typeMode: 1 bell, 2 shelves (bells only from the third move on), 3 mixed.
template <typename Rng>
inline std::vector<EqMove> makeTask (const std::vector<float>& bands, int k, int dirMode, float gain, float q, int typeMode, Rng& rng)
{
    const int n = (int) bands.size();
    k = std::min (k, n);
    std::vector<int> idx ((size_t) n);
    for (int i = 0; i < n; ++i) idx[(size_t) i] = i;
    std::vector<EqMove> best; double bestKeep = -1e9;
    for (int t = 0; t < 900; ++t)
    {
        const double minOct = t < 300 ? 0.6 : t < 600 ? 0.3 : 0.0;
        std::shuffle (idx.begin(), idx.end(), rng);
        bool ok = true;
        for (int i = 0; i < k && ok; ++i)
            for (int j = 0; j < i && ok; ++j)
                ok = std::fabs (std::log2 (bands[(size_t) idx[(size_t) i]] / bands[(size_t) idx[(size_t) j]])) >= minOct;
        if (! ok) continue;

        std::vector<EqMove> mv;
        bool usedLow = false, usedHigh = false;
        int bells = 0;
        for (int i = 0; i < k; ++i)
        {
            const float f = bands[(size_t) idx[(size_t) i]];
            const float sign = dirMode == 1 ? 1.0f : dirMode == 2 ? -1.0f : (rng() & 1) ? 1.0f : -1.0f;
            int ty = Bell;
            if (typeMode >= 2)
            {
                const bool lo = lowShelfOk (f) && ! usedLow, hi = highShelfOk (f) && ! usedHigh;
                if ((lo || hi) && (typeMode == 2 || (rng() & 1))) ty = lo ? LowShelf : HighShelf;
                usedLow |= ty == LowShelf; usedHigh |= ty == HighShelf;
            }
            bells += ty == Bell;
            mv.push_back ({ f, sign * gain, q, ty });
        }
        if (typeMode == 2 && t < 600 && bells > std::max (0, k - 2)) continue;

        double keep = 1e9;
        Cascade all; all.set (48000.0, mv);
        for (auto& m : mv)
        {
            Cascade one; one.set (48000.0, { m });
            keep = std::min (keep, all.magnitudeDb (48000.0, m.freq) / one.magnitudeDb (48000.0, m.freq));
        }
        if (keep > bestKeep) { bestKeep = keep; best = mv; }
        if (keep >= 0.6) break;
    }
    return best;
}

inline bool sameTask (std::vector<EqMove> a, std::vector<EqMove> b)
{
    auto less = [] (const EqMove& x, const EqMove& y) { return x.freq < y.freq; };
    std::sort (a.begin(), a.end(), less); std::sort (b.begin(), b.end(), less);
    return a.size() == b.size() && std::equal (a.begin(), a.end(), b.begin(), [] (const EqMove& x, const EqMove& y)
           { return x.freq == y.freq && x.gainDb == y.gainDb && x.type == y.type; });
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
