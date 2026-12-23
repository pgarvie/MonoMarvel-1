#pragma once
#include "Common.h"

namespace mm
{
// OSC 1 + OSC 2 with hard sync (OSC 1's reset pulse also resets OSC 2) and polyBLEP / polyBLAMP
// on every edge and corner, including the sync resets. All waves are bipolar (-1..+1).
//   OSC 1: sawtooth, triangle, 10 % rectangular pulse
//   OSC 2: sawtooth, triangle, 50 % square (reset by OSC 1 when sync is on)
// The sawtooth falls from +1 to -1; the triangle is folded from it exactly as the Prodigy's Q15 stage does
// (it starts at its maximum with the phase reset); the pulses are high at the start of the period.
class ToneSources
{
public:
    struct Out { float saw1, tri1, pul1, saw2, tri2, sq2; };

    void reset()
    {
        p1 = p2 = 0.0f;
        for (auto& c : ch) c.reset (1.0f);        // phase 0: saw +1, triangle +1, pulses high
    }
    void setDuty (float d1) { duty1 = clampf (d1, 0.02f, 0.5f); }

    // inc1/inc2: cycles per sample (< 0.5).
    Out tick (float inc1, float inc2, bool sync)
    {
        Ev ev[24]; int ne = 0;
        auto add = [&] (float t, int w, float step, float corner) { if (ne < 24) ev[ne++] = { t, w, step, corner }; };

        // ---- OSC 1 (free running) ----
        float tReset = -1.0f;
        {
            float p = p1, t = 0.0f;
            for (int guard = 0; guard < 3; ++guard)
            {
                const float pEnd = p + inc1 * (1.0f - t);
                if (p < duty1 && pEnd >= duty1) add (t + (duty1 - p) / inc1, 2, -2.0f, 0.0f);
                if (p < 0.5f && pEnd >= 0.5f)   add (t + (0.5f - p) / inc1, 1, 0.0f, 8.0f * inc1);
                if (pEnd >= 1.0f)
                {
                    const float te = t + (1.0f - p) / inc1;
                    add (te, 0, 2.0f, 0.0f);
                    add (te, 2, 2.0f, 0.0f);
                    add (te, 1, 0.0f, -8.0f * inc1);
                    if (tReset < 0.0f) tReset = te;
                    p = 0.0f; t = te;
                    continue;
                }
                p = pEnd; break;
            }
            p1 = p;
        }

        // ---- OSC 2 ----
        auto runSeg2 = [&] (float t0)
        {
            float p = p2, t = t0;
            for (int guard = 0; guard < 3; ++guard)
            {
                const float pEnd = p + inc2 * (1.0f - t);
                if (p < 0.5f && pEnd >= 0.5f)
                {
                    const float te = t + (0.5f - p) / inc2;
                    add (te, 5, -2.0f, 0.0f);
                    add (te, 4, 0.0f, 8.0f * inc2);
                }
                if (pEnd >= 1.0f)
                {
                    const float te = t + (1.0f - p) / inc2;
                    add (te, 3, 2.0f, 0.0f);
                    add (te, 5, 2.0f, 0.0f);
                    add (te, 4, 0.0f, -8.0f * inc2);
                    p = 0.0f; t = te;
                    continue;
                }
                p = pEnd; break;
            }
            p2 = p;
        };
        // (the 1 - t scaling above runs the phase from t to the end of the sample)
        if (sync && tReset >= 0.0f)
        {
            // advance OSC 2 only up to the reset instant
            float p = p2, t = 0.0f;
            const float tr = tReset;
            for (int guard = 0; guard < 3; ++guard)
            {
                const float pEnd = p + inc2 * (tr - t);
                if (p < 0.5f && pEnd >= 0.5f)
                {
                    const float te = t + (0.5f - p) / inc2;
                    add (te, 5, -2.0f, 0.0f);
                    add (te, 4, 0.0f, 8.0f * inc2);
                }
                if (pEnd >= 1.0f)
                {
                    const float te = t + (1.0f - p) / inc2;
                    add (te, 3, 2.0f, 0.0f);
                    add (te, 5, 2.0f, 0.0f);
                    add (te, 4, 0.0f, -8.0f * inc2);
                    p = 0.0f; t = te;
                    continue;
                }
                p = pEnd; break;
            }
            // reset: OSC 2 jumps to phase 0
            if (p > 1.0e-6f) add (tr, 3, 2.0f * p, 0.0f);
            if (p >= 0.5f) add (tr, 5, 2.0f, 0.0f);
            const float oldSlope = (p < 0.5f ? -4.0f : 4.0f) * inc2;
            add (tr, 4, 1.0f - tri (p), -4.0f * inc2 - oldSlope);
            p2 = 0.0f;
            runSeg2 (tr);
        }
        else
            runSeg2 (0.0f);

        float before[6] = {}, after[6] = {};
        for (int i = 0; i < ne; ++i)
        {
            const float d = 1.0f - ev[i].t;     // distance from the edge to the end of the sample
            if (ev[i].step != 0.0f) BlepChannel::addEdge (before[ev[i].w], after[ev[i].w], ev[i].step, d);
            if (ev[i].corner != 0.0f)
            {
                before[ev[i].w] += ev[i].corner * d * d * d * (1.0f / 6.0f);
                const float e = 1.0f - d;
                after[ev[i].w]  += ev[i].corner * e * e * e * (1.0f / 6.0f);
            }
        }
        const float raw[6] = { saw (p1), tri (p1), pul (p1, duty1), saw (p2), tri (p2), pul (p2, 0.5f) };
        float y[6];
        for (int i = 0; i < 6; ++i) y[i] = ch[i].tick (raw[i], before[i], after[i]);
        return { y[0], y[1], y[2], y[3], y[4], y[5] };
    }

private:
    struct Ev { float t; int w; float step; float corner; };
    static float saw (float p) { return 1.0f - 2.0f * p; }
    static float tri (float p) { return 4.0f * std::fabs (p - 0.5f) - 1.0f; }
    static float pul (float p, float duty) { return p < duty ? 1.0f : -1.0f; }
    float p1 = 0.0f, p2 = 0.0f, duty1 = 0.10f;
    BlepChannel ch[6];
};
} // namespace mm
