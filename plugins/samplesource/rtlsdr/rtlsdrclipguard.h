///////////////////////////////////////////////////////////////////////////////////
// Copyright (C) 2026                                                             //
//                                                                               //
// This program is free software; you can redistribute it and/or modify          //
// it under the terms of the GNU General Public License as published by          //
// the Free Software Foundation as version 3 of the License, or                  //
// (at your option) any later version.                                           //
///////////////////////////////////////////////////////////////////////////////////

#ifndef INCLUDE_RTLSDRCLIPGUARD_H
#define INCLUDE_RTLSDRCLIPGUARD_H

#include <algorithm>

// ADS-B clip-guard state machine. ADS-B pulses have a low RMS for their peak, so an
// RMS-target loop cannot regulate them: it either rails trying to reach the target or
// backs off far more than needed. This guard instead holds maximum gain, backs off by a
// fixed dB amount only when the ADC clips or a peak gets near full scale, waits a holdoff
// for the gain write/measure path to settle, then smoothly ramps back to full gain after a
// short clean period (1 s clean + 6 s ramp). Actual ADC clipping is always acted on even
// during the holdoff.
struct RtlSdrAdsbClipGuard
{
    int holdSteps = 0;              // control steps left before another peak backoff is allowed
    int cleanSteps = 0;             // control steps since last clip/backoff
    int holdoffSteps = 8;           // ~0.16 s at the 20 ms control period (write/measure settle)
    int cleanStepsBeforeRecovery = 50; // ~1 s clean before the recovery ramp starts
    int recoverySteps = 0;          // steps elapsed in the current recovery ramp
    int recoveryTotalSteps = 300;   // ~6 s ramp back to 100% from the backoff depth
    float recoveryStartPct = 100.0f;
    bool recovering = false;
    float peakGuardDb = -3.0f;      // peak guard with 3 dB headroom below full scale

    void reset()
    {
        holdSteps = 0;
        cleanSteps = 0;
        recoverySteps = 0;
        recoveryStartPct = 100.0f;
        recovering = false;
    }

    // Returns the new shared percentage. totalDbAtPct(p) is the calibrated sum of the three
    // tandem stage gains at percentage p, used to convert a dB drop into a percentage drop
    // (the VGA curve has flat plateaus, so a fixed percentage drop would not be a fixed dB drop).
    template <typename TotalDbAtPct>
    float apply(float pct, float slopeDbPerPct, float clipPct, float peakDb,
                float dropDb, TotalDbAtPct totalDbAtPct)
    {
        if (holdSteps > 0) {
            --holdSteps;
            if (clipPct <= 0.0f) {
                return pct;
            }
            // Never ignore actual ADC clipping while the gain write/measure path settles.
        }
        if (clipPct > 0.0f || peakDb >= peakGuardDb) {
            const float targetDb = totalDbAtPct(pct) - dropDb;
            float newPct = 0.0f;
            for (float p = pct - 0.1f; p >= 0.0f; p -= 0.1f) {
                if (totalDbAtPct(p) <= targetDb) {
                    newPct = p;
                    break;
                }
            }
            holdSteps = holdoffSteps;
            cleanSteps = 0;
            recoverySteps = 0;
            recovering = false;
            return newPct;
        }
        if (pct >= 99.999f) {
            cleanSteps = 0;
            recovering = false;
            recoverySteps = 0;
            return 100.0f;
        }
        if (!recovering) {
            if (cleanSteps < 1000000) {
                ++cleanSteps;
            }
            if (cleanSteps < cleanStepsBeforeRecovery) {
                return pct;
            }
            recovering = true;
            recoverySteps = 0;
            recoveryStartPct = pct;
        }
        if (recoverySteps < recoveryTotalSteps) {
            ++recoverySteps;
        }
        if (recoverySteps >= recoveryTotalSteps) {
            recovering = false;
            recoverySteps = 0;
            (void) slopeDbPerPct;
            return 100.0f;
        }
        const float f = (float) recoverySteps / (float) recoveryTotalSteps;
        return recoveryStartPct + (100.0f - recoveryStartPct) * f;
    }
};

#endif // INCLUDE_RTLSDRCLIPGUARD_H
