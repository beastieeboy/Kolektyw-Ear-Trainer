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
    e.setTask ({ { 1000, 12, 1.4f } });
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
        Engine m; m.prepare (48000); m.outGainDb = 0; m.loudnessMatch = true; m.setTask ({ { 1000, 12, 1.4f } });
        std::vector<float> a, b; runSine (m, 8000, 0, a, 2); runSine (m, 8000, 1, b, 2);
        const double comp = rmsDb (b, 48000) - rmsDb (a, 48000);
        CHECK (comp < -0.5 && comp > -4.0, "static loudness comp far from band %.2f dB (small, steady)", comp);
    }

    // 5. scoring
    // values computed from the reference formula
    CHECK (scoreAnswer (1000, 9, 1000, 9) == 100, "exact = 100");
    CHECK (scoreAnswer (1000, 9, 1250, 9) == 93, "1 step = 93 (%d)", scoreAnswer (1000, 9, 1250, 9));
    CHECK (scoreAnswer (1000, 9, 1600, 9) == 87, "2 steps = 87 (%d)", scoreAnswer (1000, 9, 1600, 9));
    CHECK (scoreAnswer (1000, 9, 2000, 9) == 81, "3 steps = 81 (%d)", scoreAnswer (1000, 9, 2000, 9));
    CHECK (scoreAnswer (1000, 9, 4000, 9) == 64, "6 steps = 64 (%d)", scoreAnswer (1000, 9, 4000, 9));
    CHECK (scoreAnswer (1000, 9, 1000, -9) == 59, "wrong sign 9 dB = 59 (%d)", scoreAnswer (1000, 9, 1000, -9));

    // 6. bands, spread, multi scoring
    {
        CHECK (spreadBands (3).size() == 3 && spreadBands (20).size() == 20 && spreadBands (31).size() == 31, "band counts 3/20/31");
        auto b5 = spreadBands (5);
        CHECK (b5.front() == 80.0f && b5.back() == 16000.0f, "5 bands span 80 Hz .. 16 kHz (%g .. %g)", b5.front(), b5.back());
        std::mt19937 r (1);
        bool okSpread = true;
        for (int t = 0; t < 200; ++t) { auto p = pickSpread (12, 3, r); for (size_t i = 1; i < p.size(); ++i) if (p[i] - p[i-1] < 3) okSpread = false; }
        CHECK (okSpread, "3 of 12 bands always >= 3 tiles apart");
        bool noAdj = true;
        for (int t = 0; t < 200; ++t) { auto p = pickSpread (6, 3, r); for (size_t i = 1; i < p.size(); ++i) if (p[i] - p[i-1] < 2) noAdj = false; }
        CHECK (noAdj, "3 of 6 bands never neighbours");
        std::vector<EqMove> c { { 100, 6, 1 }, { 1000, -6, 1 } };
        CHECK (scoreMulti (c, { { 1000, -6, 1 }, { 100, 6, 1 } }) == 100, "multi exact (order-free) = 100");
        CHECK (scoreMulti (c, { { 100, 6, 1 }, { 2000, -6, 1 } }) == 90, "multi one exact, one 1 oct off = 90 (%d)", scoreMulti (c, { { 100, 6, 1 }, { 2000, -6, 1 } }));
        // two-band task through engine
        Engine e2; e2.prepare (48000); e2.loudnessMatch = false; e2.outGainDb = 0;
        e2.setTask ({ { 250, 12, 1.4f }, { 4000, -12, 1.4f } });
        std::vector<float> a1, b1, a2, b2;
        runSine (e2, 250, 0, a1); runSine (e2, 250, 1, b1); runSine (e2, 4000, 0, a2); runSine (e2, 4000, 1, b2);
        CHECK (std::abs (rmsDb (b1, 48000) - rmsDb (a1, 48000) - 12) < 0.2, "2-point task: 250 Hz %+.2f dB", rmsDb (b1, 48000) - rmsDb (a1, 48000));
        CHECK (std::abs (rmsDb (b2, 48000) - rmsDb (a2, 48000) + 12) < 0.2, "2-point task: 4 kHz %+.2f dB", rmsDb (b2, 48000) - rmsDb (a2, 48000));
    }

    // 6b. shelves: half gain at corner, full gain far away
    {
        Biquad ls; ls.setShelf (48000, 250, 1.2, 9, false);
        CHECK (std::abs (ls.magnitudeDb (48000, 250) - 4.5) < 0.05, "low shelf at f0 = %.2f dB (4.5)", ls.magnitudeDb (48000, 250));
        CHECK (std::abs (ls.magnitudeDb (48000, 20) - 9.0) < 0.2, "low shelf at 20 Hz = %.2f dB (~9)", ls.magnitudeDb (48000, 20));
        CHECK (std::abs (ls.magnitudeDb (48000, 8000)) < 0.1, "low shelf at 8 kHz = %.2f dB (~0)", ls.magnitudeDb (48000, 8000));
        Biquad hs; hs.setShelf (48000, 4000, 1.2, -6, true);
        CHECK (std::abs (hs.magnitudeDb (48000, 4000) + 3.0) < 0.05, "high shelf at f0 = %.2f dB (-3)", hs.magnitudeDb (48000, 4000));
        CHECK (std::abs (hs.magnitudeDb (48000, 100)) < 0.1, "high shelf at 100 Hz = %.2f dB (~0)", hs.magnitudeDb (48000, 100));
        CHECK (scoreAnswer (250, 9, 250, 9, LowShelf, Bell) == 90, "bell instead of LS = 90 (%d)", scoreAnswer (250, 9, 250, 9, LowShelf, Bell));
    }

    // 6b. piano note names (Polish H = B natural) and the Spotify status line parser
    {
        CHECK (noteName (440.0f) == "A4", "440 Hz = %s (A4)", noteName (440.0f).toRawUTF8());
        CHECK (noteName (1000.0f) == "H5", "1 kHz = %s (H5)", noteName (1000.0f).toRawUTF8());
        CHECK (noteName (261.6f) == "C4", "261.6 Hz = %s (C4)", noteName (261.6f).toRawUTF8());
        CHECK (noteName (125.0f) == "H2", "125 Hz = %s (H2)", noteName (125.0f).toRawUTF8());
        CHECK (noteName (4000.0f) == "H7", "4 kHz = %s (H7)", noteName (4000.0f).toRawUTF8());
        SpotifyBar sb;
        sb.applyPoll (juce::String (juce::CharPointer_UTF8 ("75|200|Wish You Were Here|Pink Floyd")));
        CHECK (std::abs (sb.seekValue() - 75.0) < 0.01, "seek after poll = %.1f (75)", sb.seekValue());
        CHECK (sb.trackText().contains ("Pink Floyd"), "track label = %s", sb.trackText().toRawUTF8());
    }

    // 7. UI snapshots
    auto snap = [] (MainComponent& mc, const char* path)
    {
        auto img = mc.createComponentSnapshot (mc.getLocalBounds());
        juce::File out (path); out.deleteFile();
        juce::FileOutputStream fos (out);
        juce::PNGImageFormat().writeImageToStream (img, fos);
        std::printf ("snapshot -> %s\n", path);
    };
    {
        MainComponent mc (false);
        mc.setLevel (3);
        mc.setListen (Listen::Task);
        // answer: one right, others wrong
        const auto& f = mc.board.freqs;
        int picked = 0;
        for (auto& m : mc.taskMoves) for (size_t i = 0; i < f.size() && picked < 1; ++i) if (f[i] == m.freq) { mc.board.toggle ((int) i, m.gainDb > 0 ? 1 : -1); ++picked; }
        for (size_t i = 0; i < f.size() && mc.board.selectedCount() < 3; ++i) if (mc.board.sel[i] == 0) mc.board.toggle ((int) i, 1);
        mc.checkAnswer();
        snap (mc, argc > 1 ? argv[1] : "/tmp/ket.png");
        MainComponent m2 (false);
        m2.setLevel (19);
        m2.board.toggle (5, 1);
        m2.board.testHover (5, m2.board.bandPoint (5, 9.0));
        {
            juce::Image fake (juce::Image::RGB, 64, 64, true);
            juce::Graphics fg (fake);
            fg.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a6b5a), 0, 0, juce::Colour (0xffd9a441), 64, 64, false));
            fg.fillAll();
            for (auto* mm : { &m2 }) { mm->spotifyBar().applyPoll (juce::String (juce::CharPointer_UTF8 ("75|200|Wish You Were Here|Pink Floyd|"))); mm->spotifyBar().testArt (fake); }
        }
        snap (m2, "/tmp/ket31.png");
        {
            MainComponent m5 (false);
            m5.setSize (1512, 949);
            m5.testSideHidden (false);
            m5.setLevel (39);
            m5.board.toggle (3, 1);
            m5.board.testHover (3, m5.board.bandPoint (3, 9.0));
            if (m5.board.onHover) m5.board.onHover (m5.board.freqs[3]);
            snap (m5, "/tmp/ket-small.png");
            m5.testSideHidden (true);
            snap (m5, "/tmp/ket-wide.png");
            m5.testSideHidden (false);
        }
        MainComponent m3 (false);
        m3.setLevel (1); m3.board.toggle (0, 1); m3.checkAnswer(); snap (m3, "/tmp/ket1.png");
        {
            MainComponent m4 (false);
            auto& ts = m4.teacherStore();
            ts.classes.clear();
            SchoolClass c; c.year = "2026/2027"; c.name = "3A"; c.rounds = 2;
            const char* names[] = { "Ania Kowalska", "Bartek Nowak", "Celina Wójcik", "Darek Lis", "Ewa Mazur", "Filip Zając" };
            int pts[] = { 6, 2, 11, 0, 4, 5 };
            for (int i = 0; i < 6; ++i) { Student st; st.name = juce::String (juce::CharPointer_UTF8 (names[i])); st.round = pts[i]; st.total = pts[i] + 3; if (i % 2 == 0) st.grades.add (5); c.students.push_back (st); }
            ts.classes.push_back (c); ts.current = 0;
            {
                MainComponent mt (false);
                auto& t2 = mt.teacherStore(); t2.classes.clear();
                SchoolClass k; k.year = "2026/2027"; k.name = "T"; Student a; a.name = "A"; Student b; b.name = "B"; k.students = { a, b };
                t2.classes.push_back (k); t2.current = 0;
                mt.setTeacherMode (true); mt.setLevel (3);
                mt.teacherAward (1, 1); mt.teacherAward (1, 1);
                for (int i = 0; i < 5; ++i) mt.teacherAward (0, 1);
                auto* cc = t2.cls();
                CHECK (cc->students[0].grades.size() == 1 && cc->students[0].grades[0] == 5, "first win = (5), grades %d", cc->students[0].grades.size());
                CHECK (cc->rounds == 2 && cc->students[1].round == 0, "round ended for all: rounds %d, B round %d", cc->rounds, cc->students[1].round);
                CHECK (mt.getLevel() == 4, "level up after round: %d (4)", mt.getLevel());
                for (int i = 0; i < 5; ++i) mt.teacherAward (0, 1);
                CHECK (cc->students[0].grades.getLast() == 6, "second win = (6): %d", cc->students[0].grades.getLast());
                CHECK (cc->students[0].total == 10 && cc->students[1].total == 2, "totals kept: %d, %d", cc->students[0].total, cc->students[1].total);
            }
            m4.setSize (1620, 860);
            m4.setTeacherMode (true);
            m4.setLevel (12);
            m4.spotifyBar().applyPoll (juce::String (juce::CharPointer_UTF8 ("75|200|Shine On You Crazy Diamond (Pts. 1-5)|Pink Floyd|")));
            snap (m4, "/tmp/ket-teacher.png");
        }
    }

    // 7. app icon + logo preview
    if (argc > 2)
    {
        juce::Image icon (juce::Image::ARGB, 1024, 1024, true);
        { juce::Graphics g (icon); LogoComponent::drawIcon (g, { 0, 0, 1024, 1024 }); }
        juce::File f (argv[2]); f.deleteFile(); juce::FileOutputStream fo (f);
        juce::PNGImageFormat().writeImageToStream (icon, fo);
        std::printf ("icon -> %s\n", argv[2]);
    }
    std::printf (fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
    return fails ? 1 : 0;
}
