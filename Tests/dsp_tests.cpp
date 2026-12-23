// MonoMarvel-1 - DSP core tests (no JUCE). Synthetic signals only.
#include "../Source/DSP/Engine.h"
#include <chrono>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace mm;
static int g_fail = 0, g_pass = 0;
#define CHECK(name, cond, ...)                                                       \
    do {                                                                              \
        const bool ok_ = (cond);                                                      \
        std::printf ("[%s] %s  ", ok_ ? "PASS" : "FAIL", name);                       \
        std::printf (__VA_ARGS__); std::printf ("\n");                                \
        ok_ ? ++g_pass : ++g_fail;                                                    \
    } while (0)

// ---------- helpers ----------
static void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2.0 * 3.14159265358979323846 / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v; w *= wl;
            }
        }
    }
}
static std::vector<double> powerSpectrum (const std::vector<float>& x, size_t start, size_t n)
{
    std::vector<std::complex<double>> a (n);
    for (size_t i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2.0 * 3.14159265358979323846 * (double) i / (double) n);
        a[i] = (double) x[start + i] * w;
    }
    fft (a);
    std::vector<double> p (n / 2);
    for (size_t i = 0; i < n / 2; ++i) p[i] = std::norm (a[i]);
    return p;
}
// positive-going zero crossings with linear interpolation -> frequency
static double zeroCrossFreq (const std::vector<float>& x, double fs, size_t from = 0)
{
    double first = -1, last = -1; int cnt = 0;
    for (size_t i = from + 1; i < x.size(); ++i)
        if (x[i - 1] < 0 && x[i] >= 0)
        {
            const double t = (double) (i - 1) + (double) (-x[i - 1]) / (double) (x[i] - x[i - 1]);
            if (first < 0) first = t; else ++cnt;
            last = t;
        }
    return cnt > 0 ? (double) cnt * fs / (last - first) : 0.0;
}
static std::vector<float> render (Engine& e, int n)
{
    std::vector<float> o ((size_t) n);
    for (int i = 0; i < n; i += 480) e.process (o.data() + i, std::min (480, n - i));
    return o;
}
static double rms (const std::vector<float>& x, size_t a, size_t b)
{
    double s = 0; for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / (double) (b - a));
}
static Params openParams()
{
    Params p; p.mixOsc1 = 1; p.lSustain = 1; p.lAttack = 0; p.cutoff = 5.0f; p.contourAmt = 0; p.kbdTrack = 0; p.masterVolume = 0.75f;
    p.oct1 = 1; p.wave1 = 0; p.ageYear = 1979.0f; return p;
}
static bool finiteAll (const std::vector<float>& x) { for (float v : x) if (! std::isfinite (v)) return false; return true; }
static const double FS = 48000.0;

// ---------- keyboard ----------
static void testKeyboard()
{
    Keyboard k; k.reset();
    CHECK ("kb out of range ignored", ! k.noteOn (40, 1.0f) && ! k.noteOn (73, 1.0f), "notes 40 and 73 refused");
    k.noteOn (60, 1.0f);
    CHECK ("kb first key gives a trigger", k.takeTrigger(), "S-trigger on first key");
    k.noteOn (50, 1.0f);
    CHECK ("kb low note priority", k.priorityKey() == 50 - kLowNote, "key=%d", k.priorityKey());
    CHECK ("kb legato gives no new trigger", ! k.takeTrigger(), "single triggering");
    k.noteOff (50);
    CHECK ("kb falls back to remaining key", k.priorityKey() == 60 - kLowNote, "key=%d", k.priorityKey());
    k.noteOff (60);
    CHECK ("kb holds last pitch when released", k.priorityKey() == 60 - kLowNote && ! k.anyHeld(), "track-and-hold");
    k.noteOn (70, 1.0f);
    CHECK ("kb trigger again after all released", k.takeTrigger(), "new S-trigger");
}

// ---------- pitch ----------
static void testPitch()
{
    Engine e; e.prepare (FS); Params p = openParams(); e.setParams (p);
    e.noteOn (41, 100); render (e, 480);
    CHECK ("pitch F2 at 16'", std::fabs (e.osc1Frequency() - 87.3071) < 0.05, "%.3f Hz", e.osc1Frequency());
    e.noteOff (41); e.noteOn (72, 100); render (e, 480);
    CHECK ("pitch C5 (1 V/octave over 31 keys)", std::fabs (e.osc1Frequency() - 523.25) < 0.5, "%.2f Hz", e.osc1Frequency());
    CHECK ("OSC 2 16' = OSC 1 16'", std::fabs (e.osc2Frequency() / e.osc1Frequency() - 1.0) < 1e-4, "ratio %.5f", e.osc2Frequency() / e.osc1Frequency());
    e.noteOff (72); e.noteOn (60, 100);
    p.oct2 = 1; e.setParams (p); render (e, 480);
    CHECK ("OSC 2 8' one octave above 16'", std::fabs (e.osc2Frequency() / e.osc1Frequency() - 2.0) < 1e-3, "ratio %.4f", e.osc2Frequency() / e.osc1Frequency());
    p.oct2 = 0; p.oct1 = 0; e.setParams (p); render (e, 480);
    CHECK ("OSC 1 32' one octave below", std::fabs (e.osc2Frequency() / e.osc1Frequency() - 2.0) < 1e-3, "ratio %.4f", e.osc2Frequency() / e.osc1Frequency());
    p.oct1 = 1; p.interval = 1.0f; e.setParams (p); render (e, 480);
    CHECK ("Interval +P5", std::fabs (e.osc2Frequency() / e.osc1Frequency() - std::pow (2.0, 7.0 / 12.0)) < 1e-3, "ratio %.4f", e.osc2Frequency() / e.osc1Frequency());
    p.interval = -1.0f; e.setParams (p); render (e, 480);
    CHECK ("Interval -P5", std::fabs (e.osc2Frequency() / e.osc1Frequency() - std::pow (2.0, -7.0 / 12.0)) < 1e-3, "ratio %.4f", e.osc2Frequency() / e.osc1Frequency());
    p.interval = 0; p.tune = 1.0f; e.setParams (p); render (e, 480);
    const double f1 = e.osc1Frequency();
    p.tune = 0; e.setParams (p); render (e, 480);
    CHECK ("Tune +3 semitones, both oscillators", std::fabs (f1 / e.osc1Frequency() - std::pow (2.0, 3.0 / 12.0)) < 1e-3 && std::fabs (e.osc2Frequency() / e.osc1Frequency() - 1.0) < 1e-4, "ratio %.4f", f1 / e.osc1Frequency());
    p.pitchWheel = 1.0f; e.setParams (p); render (e, 480);
    const double r = e.osc1Frequency() / (261.6256 / 1.0);
    CHECK ("Pitch wheel bends both oscillators by more than a fifth", r > std::pow (2.0, 7.0 / 12.0) && std::fabs (e.osc2Frequency() / e.osc1Frequency() - 1.0) < 1e-4, "x%.4f", r);
    p.sync = true; e.setParams (p); render (e, 480);
    CHECK ("sync: Pitch wheel moves OSC 2 only", std::fabs (e.osc1Frequency() - 261.6256) < 0.3 && e.osc2Frequency() > 1.5 * e.osc1Frequency(), "osc1 %.2f osc2 %.2f", e.osc1Frequency(), e.osc2Frequency());
}

// ---------- audible frequency, zero crossings ----------
static void testTuning()
{
    Engine e; e.prepare (FS); Params p = openParams(); p.cutoff = 5; e.setParams (p);
    e.noteOn (60, 100); render (e, 9600);
    auto x = render (e, 48000);
    const double f = zeroCrossFreq (x, FS);
    CHECK ("audible pitch C4", std::fabs (f / 261.6256 - 1.0) < 0.002, "%.3f Hz (%.2f cents)", f, 1200.0 * std::log2 (f / 261.6256));
}

// ---------- glide ----------
static void testGlide()
{
    Engine e; e.prepare (FS); Params p = openParams(); p.glide = 0.5f; e.setParams (p);
    e.noteOn (41, 100); render (e, 4800); e.noteOff (41);
    e.noteOn (72, 100);
    render (e, (int) (0.025 * FS)); const float v25 = e.currentVoltage();
    render (e, (int) (0.025 * FS)); const float v50 = e.currentVoltage();
    const float rate = 0.8f * (31.0f / 12.0f) / (0.002f * std::sqrt (1500.0f));
    CHECK ("glide linear, 10-90 % rate", std::fabs (v50 - rate * 0.05f) < 0.12f && std::fabs (v25 * 2.0f - v50) < 0.15f, "v25=%.3f v50=%.3f expected %.3f", v25, v50, rate * 0.05f);
    render (e, (int) (0.4 * FS));
    CHECK ("glide reaches the key", std::fabs (e.currentVoltage() - 31.0f / 12.0f) < 1e-3f, "%.4f V", e.currentVoltage());
    // release mid-glide: sample-and-hold freezes
    Engine g; g.prepare (FS); g.setParams (p); g.noteOn (41, 100); render (g, 4800); g.noteOff (41); g.noteOn (72, 100);
    render (g, (int) (0.03 * FS)); g.noteOff (72); const float vh = g.currentVoltage(); render (g, (int) (0.3 * FS));
    CHECK ("glide held when all keys are released", std::fabs (g.currentVoltage() - vh) < 1e-5f && vh < 2.5f, "%.4f -> %.4f", vh, g.currentVoltage());
    Engine z; z.prepare (FS); Params q = openParams(); q.glide = 0.0f; z.setParams (q);
    z.noteOn (41, 100); render (z, 4800); z.noteOff (41); z.noteOn (72, 100); render (z, 480);
    CHECK ("no glide: instant", std::fabs (z.currentVoltage() - 31.0f / 12.0f) < 1e-4f, "%.4f V", z.currentVoltage());
}

// ---------- waveforms (sources) ----------
static std::vector<double> harmonics (int which, float inc1, float inc2, bool sync, int nh)
{
    ToneSources t; t.reset();
    const int N = 8192; std::vector<float> x ((size_t) N + 4096);
    for (size_t i = 0; i < x.size(); ++i)
    {
        const auto o = t.tick (inc1, inc2, sync);
        const float v[6] = { o.saw1, o.tri1, o.pul1, o.saw2, o.tri2, o.sq2 };
        x[i] = v[which];
    }
    auto ps = powerSpectrum (x, 4096, (size_t) N);
    std::vector<double> a ((size_t) nh + 1);
    const int bin1 = (int) std::lround (inc1 * N);
    for (int h = 1; h <= nh; ++h) a[(size_t) h] = std::sqrt (ps[(size_t) (bin1 * h)]) + std::sqrt (ps[(size_t) (bin1 * h - 1)]) * 0.0;
    return a;
}
static void testWaveforms()
{
    const float inc = 1.0f / 64.0f;
    auto saw = harmonics (0, inc, inc, false, 8);
    bool sawOk = true; for (int h = 2; h <= 8; ++h) sawOk = sawOk && std::fabs (20 * std::log10 (saw[(size_t) h] / saw[1] * h)) < 0.7;
    CHECK ("saw harmonics follow 1/n", sawOk, "h2 %.2f dB h8 %.2f dB", 20 * std::log10 (saw[2] / saw[1] * 2), 20 * std::log10 (saw[8] / saw[1] * 8));
    auto tri = harmonics (1, inc, inc, false, 9);
    bool triOk = true; for (int h = 3; h <= 9; h += 2) triOk = triOk && std::fabs (20 * std::log10 (tri[(size_t) h] / tri[1] * h * h)) < 0.7;
    CHECK ("triangle: odd harmonics follow 1/n^2", triOk, "h3 %.2f dB h9 %.2f dB", 20 * std::log10 (tri[3] / tri[1] * 9), 20 * std::log10 (tri[9] / tri[1] * 81));
    CHECK ("triangle: even harmonics absent", 20 * std::log10 (tri[2] / tri[1]) < -60 && 20 * std::log10 (tri[6] / tri[1]) < -60, "h2 %.1f dB", 20 * std::log10 (tri[2] / tri[1]));
    auto sq = harmonics (5, inc, inc, false, 9);
    CHECK ("OSC 2 square 50 %%: even harmonics absent", 20 * std::log10 (sq[2] / sq[1]) < -60 && 20 * std::log10 (sq[4] / sq[1]) < -60, "h2 %.1f dB", 20 * std::log10 (sq[2] / sq[1]));
    CHECK ("OSC 2 square: odd harmonics follow 1/n", std::fabs (20 * std::log10 (sq[3] / sq[1] * 3)) < 0.7 && std::fabs (20 * std::log10 (sq[9] / sq[1] * 9)) < 0.7, "h3 %.2f dB", 20 * std::log10 (sq[3] / sq[1] * 3));
    // 10 % pulse (period of 128 samples so that harmonics fall on FFT bins)
    const float inc10 = 1.0f / 128.0f;
    auto pl = harmonics (2, inc10, inc10, false, 12);
    CHECK ("OSC 1 pulse is 10 %%: harmonics 10 absent", 20 * std::log10 (pl[10] / pl[1]) < -55, "h10 %.1f dB", 20 * std::log10 (pl[10] / pl[1]));
    const double e1 = std::fabs (std::sin (3.14159265 * 0.1)), e3 = std::fabs (std::sin (3.14159265 * 0.3)) / 3;
    CHECK ("OSC 1 pulse 10 %%: h3/h1 matches sinc law", std::fabs (20 * std::log10 (pl[3] / pl[1]) - 20 * std::log10 (e3 / e1)) < 0.7, "%.2f dB (expected %.2f)", 20 * std::log10 (pl[3] / pl[1]), 20 * std::log10 (e3 / e1));
    // output levels: all three oscillator waves swing +-1 (equal peak-to-peak on the instrument)
    ToneSources t; t.reset(); float mx[6] = { -9, -9, -9, -9, -9, -9 }, mn[6] = { 9, 9, 9, 9, 9, 9 };
    for (int i = 0; i < 4000; ++i) { auto o = t.tick (0.0137f, 0.0191f, false); const float v[6] = { o.saw1, o.tri1, o.pul1, o.saw2, o.tri2, o.sq2 }; if (i > 200) for (int k = 0; k < 6; ++k) { mx[k] = std::max (mx[k], v[k]); mn[k] = std::min (mn[k], v[k]); } }
    bool lv = true; for (int k = 0; k < 6; ++k) lv = lv && mx[k] > 0.95f && mx[k] < 1.12f && mn[k] < -0.95f && mn[k] > -1.12f;
    CHECK ("all six waves peak-to-peak 2", lv, "saw1 %.2f/%.2f tri1 %.2f/%.2f pul1 %.2f/%.2f", mx[0], mn[0], mx[1], mn[1], mx[2], mn[2]);
}

// ---------- aliasing (as in the plugin: sources at 2x, then the half-band decimator) ----------
static double aliasDb (int which, double f0, bool oversampled)
{
    const double fs = 48000.0; ToneSources t; t.reset(); Decimator2x dec; const int N = 65536; std::vector<float> x ((size_t) N + 256);
    for (auto& v : x)
    {
        auto pick = [&] (const ToneSources::Out& o) { const float w[6] = { o.saw1, o.tri1, o.pul1, o.saw2, o.tri2, o.sq2 }; return w[which]; };
        if (oversampled) { const float inc = (float) (f0 / (2 * fs)); const float a = pick (t.tick (inc, inc, false)), b = pick (t.tick (inc, inc, false)); v = dec.push2 (a, b); }
        else { const float inc = (float) (f0 / fs); v = pick (t.tick (inc, inc, false)); }
    }
    { double m = 0; for (float v : x) m += v; m /= (double) x.size(); for (auto& v : x) v -= (float) m; }   // no DC leakage into the low bins
    auto P = powerSpectrum (x, 128, (size_t) N); const double binHz = fs / (double) N; double fund = 0, alias = 0;
    for (size_t i = 1; i < P.size(); ++i)
    {
        const double f = (double) i * binHz, h = std::round (f / f0);
        if (h >= 1 && std::fabs (f - h * f0) < 6 * binHz) { if (h == 1) fund += P[i]; } else if (f < 16000.0) alias += P[i];
    }
    return 10 * std::log10 (alias / fund);
}
static void testAliasing()
{
    const double f0 = 3137.0;
    const double s = aliasDb (0, f0, true), tr = aliasDb (1, f0, true), pl = aliasDb (2, f0, true), sq = aliasDb (5, f0, true);
    CHECK ("alias: sawtooth", s < -45, "%.1f dB (naive: %.1f dB)", s, aliasDb (0, f0, false));
    CHECK ("alias: triangle", tr < -55, "%.1f dB", tr);
    CHECK ("alias: 10 %% pulse", pl < -42, "%.1f dB", pl);
    CHECK ("alias: square", sq < -45, "%.1f dB", sq);
    const double lo = aliasDb (0, 1047.0, true);
    CHECK ("alias: sawtooth near C6", lo < -50, "%.1f dB", lo);
}

// ---------- hard sync ----------
static void testSync()
{
    const float inc1 = 1.0f / 64.0f;
    for (int w = 3; w <= 5; ++w)
    {
        ToneSources t; t.reset(); std::vector<float> x;
        for (int i = 0; i < 64 * 40; ++i) { auto o = t.tick (inc1, 0.0331f, true); const float v[6] = { o.saw1, o.tri1, o.pul1, o.saw2, o.tri2, o.sq2 }; x.push_back (v[w]); }
        double dmax = 0; for (size_t i = 64 * 10; i + 64 < x.size(); ++i) dmax = std::max (dmax, (double) std::fabs (x[i + 64] - x[i]));
        CHECK ("sync: OSC 2 wave locked to OSC 1 period", dmax < 2.5e-3, "wave %d max period difference %.5f", w, dmax);
    }
    // the sync reset must not generate aliasing garbage in the triangle: bounded and no large excursions
    ToneSources t; t.reset(); float mx = 0;
    for (int i = 0; i < 20000; ++i) { auto o = t.tick (0.0123f, 0.0371f, true); mx = std::max ({ mx, std::fabs (o.saw2), std::fabs (o.tri2), std::fabs (o.sq2) }); }
    CHECK ("sync: waves stay bounded", mx < 1.2f, "peak %.3f", mx);
}

// ---------- contour ----------
static void testContour()
{
    CHECK ("time scale: anchors", std::fabs (TimeScale::seconds (0.0f) - 0.001f) < 1e-6f && std::fabs (TimeScale::seconds (1.0f) - 10.0f) < 1e-4f && std::fabs (TimeScale::seconds (TimeScale::position (0.4f)) - 0.4f) < 1e-4f, "1 ms .. 10 s, 400 ms round trip");
    Contour c; c.reset(); const float fs = 48000.0f;
    c.setParams (TimeScale::position (0.1f), TimeScale::position (0.4f), 0.5f, true, fs);
    int n = 0; float v = 0; float vHalf = 0;
    while (v < 1.0f && n < 480000) { v = c.tick (true, n == 0); ++n; if (n == (int) (0.05f * fs)) vHalf = v; }
    CHECK ("contour attack time", std::fabs ((float) n / fs - 0.1f) < 0.004f, "%.4f s for a 100 ms setting", (float) n / fs);
    CHECK ("contour attack: exponential towards 12 V, cut at 8 V", std::fabs (vHalf - 0.634f) < 0.012f, "v(T/2) = %.3f (expected 0.634)", vHalf);
    for (int i = 0; i < (int) (0.4f * fs); ++i) v = c.tick (true, false);
    CHECK ("contour decay reaches the sustain voltage", std::fabs (v - (0.5f + 0.0249f)) < 0.006f, "%.4f (sustain 0.5)", v);
    for (int i = 0; i < (int) (2.0f * fs); ++i) v = c.tick (true, false);
    CHECK ("contour holds the sustain level", std::fabs (v - 0.5f) < 0.001f, "%.5f", v);
    Contour off; off.reset (); off.setParams (0.0f, TimeScale::position (0.4f), 0.5f, false, fs);
    for (int i = 0; i < 2000; ++i) off.tick (true, i == 0);
    for (int i = 0; i < (int) (0.02f * fs); ++i) v = off.tick (false, false);
    CHECK ("Release OFF: abrupt end", v < 0.01f, "%.5f after 20 ms", v);
    for (int i = 0; i < (int) (0.4f * fs); ++i) v = c.tick (false, false);
    CHECK ("Release ON: same rate as the decay", v < 0.5f * 0.06f && v > 0.5f * 0.04f, "%.4f after 0.4 s (decay setting 400 ms)", v);
    // interrupted attack: key released at half attack -> release starts from the present level
    Contour q; q.reset (); q.setParams (1.0f, TimeScale::position (0.1f), 1.0f, true, fs);
    for (int i = 0; i < (int) (0.5f * fs); ++i) v = q.tick (true, i == 0);
    const float vr = v; for (int i = 0; i < 2400; ++i) v = q.tick (false, false);
    CHECK ("key released during the attack: release from the present level", vr > 0.05f && vr < 0.5f && v < vr, "%.3f -> %.3f", vr, v);
    // sustain 0: tone cannot be held
    Contour z; z.reset (); z.setParams (0.0f, TimeScale::position (0.1f), 0.0f, false, fs);
    for (int i = 0; i < (int) (1.0f * fs); ++i) v = z.tick (true, i == 0);
    CHECK ("sustain 0: the contour dies even with the key down", v < 1.0e-3f, "%.6f", v);
}

// ---------- single triggering (engine) ----------
static void testSingleTrigger()
{
    Engine e; e.prepare (FS); Params p = openParams(); p.lAttack = TimeScale::position (0.5f); p.lDecay = TimeScale::position (0.01f); p.lSustain = 0.5f; e.setParams (p);
    e.noteOn (60, 100); render (e, (int) (1.5 * FS));
    const float susA = e.loudnessContour();
    e.noteOn (64, 100); render (e, (int) (0.05 * FS));
    CHECK ("legato: no new trigger", std::fabs (e.loudnessContour() - susA) < 0.01f && std::fabs (susA - 0.5f) < 0.02f, "contour %.3f -> %.3f", susA, e.loudnessContour());
    e.noteOff (60); render (e, 480); e.noteOff (64); render (e, (int) (0.5 * FS));
    e.noteOn (60, 100); render (e, (int) (0.1 * FS));
    CHECK ("after all keys released a new key retriggers", e.loudnessContour() > 0.1f, "contour %.3f", e.loudnessContour());
    // note off + note on in the same sample: the trigger must not be lost
    Engine g; g.prepare (FS); g.setParams (p); g.noteOn (60, 100); render (g, (int) (1.5 * FS));
    g.noteOff (60); g.noteOn (62, 100); render (g, (int) (0.05 * FS));
    CHECK ("back-to-back notes retrigger", g.loudnessContour() > 0.2f || g.loudnessContour() < 0.0f, "contour %.3f", g.loudnessContour());
}

// ---------- LFO / modulation depths ----------
static void testLfo()
{
    CHECK ("LFO rate range 0.26 .. 31 Hz", std::fabs (Lfo::rateHz (0.0f) - 0.26f) < 1e-4f && std::fabs (Lfo::rateHz (1.0f) - 31.0f) < 1e-2f, "%.3f .. %.2f", Lfo::rateHz (0.0f), Lfo::rateHz (1.0f));
    Lfo l; l.prepare (48000); float tmn = 9, tmx = -9, smn = 9, smx = -9;
    for (int i = 0; i < 48000; ++i) { l.advance (0.6f, 0, 16); tmn = std::min (tmn, l.value()); tmx = std::max (tmx, l.value()); }
    for (int i = 0; i < 48000; ++i) { l.advance (0.6f, 1, 16); smn = std::min (smn, l.value()); smx = std::max (smx, l.value()); }
    CHECK ("LFO triangle +-0.5, square 0..1", tmn < -0.49f && tmx > 0.49f && std::fabs (smn) < 1e-6f && std::fabs (smx - 1.0f) < 1e-6f, "tri %.2f/%.2f sq %.2f/%.2f", tmn, tmx, smn, smx);
    for (int shape = 0; shape < 2; ++shape)
    {
        Engine e; e.prepare (FS); Params p = openParams(); p.modOsc = true; p.modWheel = 1.0f; p.lfoRate = 0.5f; p.lfoShape = shape; e.setParams (p);
        e.noteOn (60, 100); double mn = 1e9, mx = 0;
        for (int i = 0; i < 200; ++i) { render (e, 480); mn = std::min (mn, (double) e.osc1Frequency()); mx = std::max (mx, (double) e.osc1Frequency()); }
        CHECK (shape ? "Osc Mod, square: 1 octave at full wheel" : "Osc Mod, triangle: 1 octave p-p at full wheel", std::fabs (mx / mn - 2.0) < 0.06, "%.3f octaves", std::log2 (mx / mn));
    }
    Engine e; e.prepare (FS); Params p = openParams(); p.modVcf = true; p.modWheel = 1.0f; p.lfoRate = 0.5f; p.cutoff = 0; e.setParams (p);
    e.noteOn (60, 100); double mn = 1e9, mx = 0;
    for (int i = 0; i < 200; ++i) { render (e, 480); mn = std::min (mn, (double) e.filterCutoffHz()); mx = std::max (mx, (double) e.filterCutoffHz()); }
    CHECK ("Filter Mod: 4.5 octaves at full wheel", std::fabs (std::log2 (mx / mn) - 4.5) < 0.12, "%.3f octaves", std::log2 (mx / mn));
    Engine f; f.prepare (FS); Params q = openParams(); q.modOsc = true; q.modWheel = 0.0f; q.lfoRate = 0.5f; f.setParams (q);
    f.noteOn (60, 100); mn = 1e9; mx = 0;
    for (int i = 0; i < 100; ++i) { render (f, 480); mn = std::min (mn, (double) f.osc1Frequency()); mx = std::max (mx, (double) f.osc1Frequency()); }
    CHECK ("Mod wheel at zero: no modulation", mx / mn < 1.0001, "ratio %.5f", mx / mn);
}

// ---------- filter ----------
static bool singleTone (const std::vector<float>& x)
{
    auto ps = powerSpectrum (x, 4096, 16384); size_t pk = 1;
    for (size_t i = 1; i < ps.size(); ++i) if (ps[i] > ps[pk]) pk = i;
    double tot = 0, nearSum = 0;
    for (size_t i = 1; i < ps.size(); ++i) { tot += ps[i]; if (i + 6 > pk && i < pk + 7) nearSum += ps[i]; }
    return nearSum / tot > 0.97;
}
static double rmsTail (const std::vector<float>& x) { return rms (x, x.size() / 2, x.size()); }
static void testFilter()
{
    Params p = openParams(); p.mixOsc1 = 0; p.mixOsc2 = 0; p.emphasis = 1.0f; p.cutoff = 0; p.lSustain = 1; p.kbdTrack = 0;
    Engine e; e.prepare (FS); e.setParams (p); e.noteOn (41, 100); render (e, 48000);
    auto x = render (e, 96000);
    const double f = zeroCrossFreq (x, FS);
    CHECK ("filter self-oscillates at 666 Hz (control at 0)", std::fabs (f / 666.0 - 1.0) < 0.04 && rmsTail (x) > 0.02 && rmsTail (x) < 0.9, "%.1f Hz, rms %.3f", f, rmsTail (x));
    CHECK ("self-oscillation is a clean sine", singleTone (x), "stable single tone");
    Params h = p; h.kbdTrack = 2; Engine a; a.prepare (FS); a.setParams (h); a.noteOn (72, 100); render (a, 48000);
    auto y = render (a, 96000); const double fh = zeroCrossFreq (y, FS);
    CHECK ("full tracking: 1 V/oct (666 Hz x 6 at C5)", std::fabs (fh / (666.0 * std::pow (2.0, 31.0 / 12.0)) - 1.0) < 0.06, "%.1f Hz", fh);
    h.kbdTrack = 1; Engine b; b.prepare (FS); b.setParams (h); b.noteOn (72, 100); render (b, 48000);
    auto z = render (b, 96000); const double fhh = zeroCrossFreq (z, FS);
    CHECK ("half tracking: 2 octaves of key per octave of filter", std::fabs (fhh / (666.0 * std::pow (2.0, 31.0 / 24.0)) - 1.0) < 0.06, "%.1f Hz", fhh);
    // threshold: Emphasis 7 must not sustain oscillation, 9 must
    Params t = p; t.emphasis = 0.7f; Engine c; c.prepare (FS); c.setParams (t); c.noteOn (41, 100);
    Params kick = t; kick.mixOsc1 = 1; kick.wave1 = 2; c.setParams (kick); render (c, 2400); c.setParams (t); render (c, 48000);
    auto w = render (c, 48000);
    CHECK ("Emphasis 7: rings but does not self-oscillate", rms (w, 0, w.size()) < 1.0e-3, "rms %.6f", rms (w, 0, w.size()));
    // cutoff ranges
    Params r = p; r.emphasis = 0; r.cutoff = -5; Engine d; d.prepare (FS); d.setParams (r); d.noteOn (41, 100); render (d, 480);
    const double lo = d.filterCutoffHz(); r.cutoff = 5; d.setParams (r); render (d, 480);
    CHECK ("Cutoff control spans 8 octaves", std::fabs (std::log2 (d.filterCutoffHz() / lo) - 8.0) < 0.02, "%.1f .. %.1f Hz", lo, d.filterCutoffHz());
    // filter contour: 8 octaves at Contour Amount 10
    Params k = p; k.emphasis = 0; k.cutoff = -5; k.contourAmt = 1.0f; k.fSustain = 1.0f; k.fAttack = 0.0f; Engine g; g.prepare (FS); g.setParams (k); g.noteOn (41, 100);
    render (g, 4800);
    CHECK ("filter contour sweeps 8 octaves at full amount", std::fabs (std::log2 (g.filterCutoffHz() / lo) - 8.0) < 0.1, "%.2f octaves", std::log2 (g.filterCutoffHz() / lo));
    // contour amount 0: filter contour inactive
    k.contourAmt = 0.0f; g.setParams (k); render (g, 4800);
    CHECK ("Contour Amount 0: the filter contour is not used", std::fabs (std::log2 (g.filterCutoffHz() / lo)) < 0.02, "%.2f octaves", std::log2 (g.filterCutoffHz() / lo));
}

// ---------- engine ----------
static void testEngine()
{
    Params p = openParams(); p.mixOsc1 = 1; p.mixOsc2 = 1; p.wave2 = 2; p.cutoff = 0; p.emphasis = 0.4f;
    Engine e; e.prepare (FS); e.setParams (p); e.noteOn (48, 110); auto x = render (e, 48000);
    CHECK ("engine: audible and finite", finiteAll (x) && rms (x, 24000, 48000) > 0.02, "rms %.4f", rms (x, 24000, 48000));
    e.noteOff (48); render (e, 24000); auto y = render (e, 4800);   // (the output high-pass rings out its DC step in ~0.3 s)
    CHECK ("engine: silent after the release (Release OFF)", rms (y, 0, y.size()) < 1.0e-4, "rms %.7f", rms (y, 0, y.size()));
    Params m = p; m.masterVolume = 0; Engine z; z.prepare (FS); z.setParams (m); z.noteOn (48, 110); auto w = render (z, 9600);
    CHECK ("Master Volume 0: no sound", rms (w, 4800, 9600) < 1.0e-5, "rms %.8f", rms (w, 4800, 9600));
    Params lo2 = p; lo2.wave2 = 0; lo2.mixOsc1 = 0.5f; lo2.mixOsc2 = 0.5f; Engine a; a.prepare (FS); a.setParams (lo2); a.noteOn (48, 110); render (a, 9600); auto xa = render (a, 24000);
    Params hi2 = lo2; hi2.mixOsc1 = 1.0f; hi2.mixOsc2 = 1.0f; Engine b; b.prepare (FS); b.setParams (hi2); b.noteOn (48, 110); render (b, 9600); auto xb = render (b, 24000);
    CHECK ("mixer: both levels at 10 overdrive the filter (compression)", rms (xb, 0, xb.size()) / rms (xa, 0, xa.size()) < 1.8, "x%.2f for doubled levels", rms (xb, 0, xb.size()) / rms (xa, 0, xa.size()));
    // Loudness contour is the only VCA control
    Params cp = p; cp.lAttack = 0.0f; cp.lDecay = TimeScale::position (0.1f); cp.lSustain = 0.0f; Engine d; d.prepare (FS); d.setParams (cp); d.noteOn (48, 110);
    render (d, 4800); auto dec = render (d, 24000);
    CHECK ("Sustain 0: the note dies away while the key is held", rms (dec, 12000, 24000) < 0.002, "rms %.5f", rms (dec, 12000, 24000));
}

// ---------- stress ----------
static void testStress()
{
    Engine e; e.prepare (FS); Rng r; r.seed (99); bool fin = true; float pk = 0;
    for (int blk = 0; blk < 800; ++blk)
    {
        Params p; p.masterVolume = r.uni(); p.tune = r.bi(); p.glide = r.uni(); p.pitchWheel = r.bi(); p.modWheel = r.uni(); p.lfoRate = r.uni();
        p.lfoShape = (int) (r.uni() * 2); p.modOsc = r.uni() > 0.5f; p.modVcf = r.uni() > 0.5f; p.oct1 = (int) (r.uni() * 3); p.wave1 = (int) (r.uni() * 3);
        p.sync = r.uni() > 0.5f; p.oct2 = (int) (r.uni() * 3); p.wave2 = (int) (r.uni() * 3); p.interval = r.bi(); p.mixOsc1 = r.uni(); p.mixOsc2 = r.uni();
        p.cutoff = r.bi() * 5; p.emphasis = r.uni(); p.contourAmt = r.uni(); p.kbdTrack = (int) (r.uni() * 3);
        p.fAttack = r.uni(); p.fDecay = r.uni(); p.fSustain = r.uni(); p.lAttack = r.uni() * 0.5f; p.lDecay = r.uni(); p.lSustain = r.uni(); p.release = r.uni() > 0.5f;
        p.ageYear = 1979.0f + r.uni() * 47.0f; e.setParams (p);
        if (r.uni() > 0.5f) e.noteOn (kLowNote + (int) (r.uni() * 32), 1 + (int) (r.uni() * 126)); else e.noteOff (kLowNote + (int) (r.uni() * 32));
        if (blk % 97 == 0) e.allNotesOff();
        auto x = render (e, 256 + (int) (r.uni() * 700));
        for (float v : x) { fin = fin && std::isfinite (v); pk = std::max (pk, std::fabs (v)); }
    }
    CHECK ("stress: finite and bounded under random notes and controls", fin && pk <= 1.0001f, "peak %.4f", pk);
}

int main()
{
    testKeyboard(); testPitch(); testTuning(); testGlide(); testWaveforms(); testAliasing(); testSync();
    testContour(); testSingleTrigger(); testLfo(); testFilter(); testEngine(); testStress();
    std::printf ("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
