// Checks the filter: (1) self-oscillation pitch tracks the cutoff, (2) slope, (3) resonance peak, (4) level, (5) stability
#include <cstdio>
#include <vector>
#include <cmath>
#include "Filter.h"
using namespace psy;

static double measureFreq (double fs, float fc, float res)
{
    LadderFilter f; f.setSampleRate (fs); f.setParams (fc, res);
    std::vector<float> y; const int N = (int) (fs * 0.8);
    for (int i = 0; i < N; ++i) y.push_back (f.process (i < 40 ? 0.01f * (float) std::sin (i * 0.9) : 0.0f));
    int cross = 0; long first = -1, last = -1;
    for (int i = (int) (N * 0.5); i < N - 1; ++i)
        if (y[i] <= 0 && y[i + 1] > 0) { if (first < 0) first = i; last = i; ++cross; }
    if (cross < 3) return 0.0;
    return (double) (cross - 1) / ((double) (last - first) / fs);
}
static double gainAt (double fs, float fc, float res, double freq, double amp = 0.02)
{
    LadderFilter f; f.setSampleRate (fs); f.setParams (fc, res);
    const int N = (int) (fs * 0.6); double sum = 0, sumIn = 0;
    for (int i = 0; i < N; ++i)
    {
        const float x = (float) (amp * std::sin (6.2831853 * freq * i / fs));
        const float y = f.process (x);
        if (i > N / 2) { sum += y * y; sumIn += x * x; }
    }
    return std::sqrt (sum / sumIn);
}
int main()
{
    const double fs = 88200.0;
    printf ("== self-oscillation pitch (res=1.0) ==\n  cutoff   measured   error\n");
    for (float fc : { 40.0f, 120.0f, 400.0f, 1000.0f, 3000.0f, 8000.0f, 16000.0f })
    {
        const double m = measureFreq (fs, fc, 1.0f);
        printf ("  %6.0f  %8.1f   %+5.1f%%\n", fc, m, m > 0 ? 100.0 * (m - fc) / fc : -100.0);
    }
    printf ("== response at fc=1000, res=0 (linear, small signal) ==\n");
    double g1 = gainAt (fs, 1000, 0, 100), g2 = gainAt (fs, 1000, 0, 2000), g4 = gainAt (fs, 1000, 0, 4000), g8 = gainAt (fs, 1000, 0, 8000);
    printf ("  100 Hz %.2f dB | fc %.2f dB | 2fc %.1f dB | 4fc %.1f dB | 8fc %.1f dB\n", 20*log10(g1), 20*log10(gainAt(fs,1000,0,1000)), 20*log10(g2), 20*log10(g4), 20*log10(g8));
    printf ("  slope 4fc->8fc: %.1f dB/oct\n", 20*log10(g8/g4));
    printf ("== resonance peak (fc=1000) ==\n");
    for (float res : { 0.5f, 0.7f, 0.85f, 0.92f })
    {
        double best = 0, at = 0; for (double fr = 600; fr <= 1400; fr += 20) { double g = gainAt (fs, 1000, res, fr); if (g > best) { best = g; at = fr; } }
        printf ("  res %.2f  peak %+5.1f dB at %.0f Hz   (bass @100Hz %+5.1f dB)\n", res, 20 * log10 (best), at, 20 * log10 (gainAt (fs, 1000, res, 100)));
    }
    printf ("== stability sweep + level (saw input 0.5, fast cutoff sweeps) ==\n");
    int bad = 0; float worst = 0;
    for (float res : { 0.0f, 0.5f, 0.9f, 1.0f })
    {
        LadderFilter f; f.setSampleRate (fs); float peak = 0; double ph = 0;
        for (int i = 0; i < (int) fs * 2; ++i)
        {
            ph += 110.0 / fs; if (ph >= 1) ph -= 1;
            f.setParams (10.0f * std::pow (1800.0f, 0.5f + 0.5f * (float) std::sin (i * 0.0004)), res);
            float y = f.process ((float) (2 * ph - 1) * 0.5f);
            if (! std::isfinite (y)) ++bad; peak = std::max (peak, std::fabs (y));
        }
        printf ("  res %.1f  peak %.2f\n", res, peak); worst = std::max (worst, peak);
    }
    printf ("non-finite samples: %d, worst peak %.2f\n", bad, worst);
    return bad;
}
