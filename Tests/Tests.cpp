#include "MainComponent.h"
#include <cstdio>

using namespace sl;
static int fails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++fails; std::printf ("FAIL: " __VA_ARGS__); std::printf ("\n"); } else { std::printf ("ok:   " __VA_ARGS__); std::printf ("\n"); } } while (0)

static double rmsDb (const std::vector<float>& v, size_t from)
{
    double s = 0; for (size_t i = from; i < v.size(); ++i) s += v[i] * (double) v[i];
    return 10 * std::log10 (s / (v.size() - from) + 1e-30);
}

static void runSine (Engine& e, double f, int listen, std::vector<float>& outL, int seconds = 3)
{
    const double fs = 48000; const int n = 480, total = (int) fs * seconds;
    e.listen = listen;
    std::vector<float> in (n), oL (n), oR (n);
    outL.clear();
    static double ph = 0;
    for (int done = 0; done < total; done += n)
    {
        for (int i = 0; i < n; ++i) { in[i] = 0.25f * (float) std::sin (ph); ph += 2 * M_PI * f / fs; }
        const float* ins[2] = { in.data(), in.data() };
        float* outs[2] = { oL.data(), oR.data() };
        e.process (ins, 2, outs, 2, n);
        outL.insert (outL.end(), oL.begin(), oL.end());
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    // 1. biquad magnitude at centre
    for (float g : { 3.f, 6.f, 12.f, -12.f })
    {
        Biquad b; b.setPeak (48000, 1000, 1.4, g);
        CHECK (std::abs (b.magnitudeDb (48000, 1000) - g) < 0.01, "peak %+.0f dB -> %.3f dB @1k", g, b.magnitudeDb (48000, 1000));
    }

    // 2. engine: clean null, task gain measured, no loudness match
    Engine e; e.prepare (48000); e.outGainDb = 0; e.loudnessMatch = false; e.source = 0;
    e.setTask ({ 1000, 12, 1.4f });
    std::vector<float> c, t;
    runSine (e, 1000, 0, c);
    runSine (e, 1000, 1, t);
    const double dc = rmsDb (c, 48000), dt = rmsDb (t, 48000);
    CHECK (std::abs (dc - (20*std::log10 (0.25) - 3.0103)) < 0.05, "clean path level %.3f dB (expect -15.05)", dc);
    CHECK (std::abs ((dt - dc) - 12.0) < 0.1, "task path +%.2f dB at 1 kHz (expect 12)", dt - dc);
    std::vector<float> t2; runSine (e, 8000, 1, t2);
    std::vector<float> c2; runSine (e, 8000, 0, c2);
    CHECK (std::abs (rmsDb (t2, 48000) - rmsDb (c2, 48000)) < 0.3, "task path far from centre ~0 dB (%.2f)", rmsDb (t2, 48000) - rmsDb (c2, 48000));

    // 3. crossfade: no jump larger than signal allows
    {
        std::vector<float> a, b; runSine (e, 1000, 0, a, 1);
        runSine (e, 1000, 1, b, 1);
        float maxStep = 0; for (size_t i = 1; i < 2000; ++i) maxStep = std::max (maxStep, std::abs (b[i] - b[i - 1]));
        const float sineMaxStep = (float) (4 * 0.25 * 2 * M_PI * 1000 / 48000);
        CHECK (maxStep < sineMaxStep * 1.2f, "crossfade click-free (max step %.4f < %.4f)", maxStep, sineMaxStep * 1.2f);
    }

    // 4. loudness match brings task close to clean
    {
        Engine m; m.prepare (48000); m.outGainDb = 0; m.loudnessMatch = true; m.setTask ({ 1000, 12, 1.4f });
        std::vector<float> a, b; runSine (m, 1000, 0, a, 2); runSine (m, 1000, 1, b, 8);
        CHECK (std::abs (rmsDb (b, 48000 * 6) - rmsDb (a, 48000)) < 0.5, "loudness match diff %.2f dB", rmsDb (b, 48000 * 6) - rmsDb (a, 48000));
    }

    // 5. scoring
    CHECK (scoreAnswer (1000, 6, 1000, 6) == 100, "exact = 100");
    CHECK (scoreAnswer (1000, 6, 1250, 6) == 70, "1/3 oct = 70");
    CHECK (scoreAnswer (1000, 6, 2000, 6) == 20, "1 oct = 20");
    CHECK (scoreAnswer (1000, 6, 4000, 6) == 0, "2 oct = 0");
    CHECK (scoreAnswer (1000, 6, 1000, -6) == 50, "wrong dir = 50");

    // 6. UI snapshot
    {
        MainComponent mc (false);
        mc.setSize (1100, 700);
        mc.selectFreq (3);
        mc.checkAnswer();
        mc.setListen (Listen::Task);
        auto img = mc.createComponentSnapshot (mc.getLocalBounds());
        juce::File out (argc > 1 ? argv[1] : "/tmp/sluch.png");
        out.deleteFile();
        juce::FileOutputStream fos (out);
        juce::PNGImageFormat().writeImageToStream (img, fos);
        std::printf ("snapshot -> %s\n", out.getFullPathName().toRawUTF8());
    }
    // 7. app icon + logo preview
    if (argc > 2)
    {
        juce::Image icon (juce::Image::ARGB, 1024, 1024, true);
        { juce::Graphics g (icon); drawLogoMark (g, { 0, 0, 1024, 1024 }, true); }
        juce::File f (argv[2]); f.deleteFile(); juce::FileOutputStream fo (f);
        juce::PNGImageFormat().writeImageToStream (icon, fo);
        std::printf ("icon -> %s\n", argv[2]);
    }
    std::printf (fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
    return fails ? 1 : 0;
}
