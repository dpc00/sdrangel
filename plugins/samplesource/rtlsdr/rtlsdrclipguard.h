///////////////////////////////////////////////////////////////////////////////////
// Copyright (C) 2026                                                             //
//                                                                               //
// This program is free software; you can redistribute it and/or modify          //
// it under the terms of the GNU General Public License as published by          //
// the Free Software Foundation as version 3 of the License, or                  //
// (at your option) any later version.                                           //
//                                                                               //
// This program is distributed in the hope that it will be useful,               //
// but WITHOUT ANY WARRANTY; without even the implied warranty of                //
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the                  //
// GNU General Public License V3 for more details.                               //
//                                                                               //
// You should have received a copy of the GNU General Public License             //
// along with this program. If not, see <http://www.gnu.org/licenses/>.          //
///////////////////////////////////////////////////////////////////////////////////

#ifndef INCLUDE_RTLSDRCLIPGUARD_H
#define INCLUDE_RTLSDRCLIPGUARD_H

#include <algorithm>

// ADS-B clip guard. Two rules only:
//   1. If any sample clips, or the worst block peak reaches -3 dBFS, drop the gain by
//      the profile backoff (2 dB). Actual ADC clipping is always acted on, even during
//      the short post-backoff holdoff.
//   2. Otherwise hold the gain. After a long clean run (~10 s) raise it by 0.5 dB.
// There is no automatic recovery ramp back into the signal, so the gain does not
// bounce up and down around the peak threshold.
struct RtlSdrAdsbClipGuard
{
    int holdSteps = 0;                  // post-backoff holdoff before clean time counts
    int cleanSteps = 0;                 // clean control steps since the last action
    int holdoffSteps = 8;               // ~0.16 s at the 20 ms control period
    int cleanStepsBeforeProbe = 500;    // ~10 s clean before a +0.5 dB step
    float probeStepDb = 0.5f;           // slow upward step
    float peakGuardDb = -3.0f;          // peak limit with 3 dB headroom below full scale

    void reset()
    {
        holdSteps = 0;
        cleanSteps = 0;
    }

    template <typename TotalDbAtPct>
    float apply(float pct, float slopeDbPerPct, float clipPct, float peakDb,
                float dropDb, TotalDbAtPct totalDbAtPct)
    {
        (void) totalDbAtPct;
        const float slope = std::max(slopeDbPerPct, 1.0e-4f);
        if (holdSteps > 0) {
            --holdSteps;
            if (clipPct <= 0.0f) {
                return pct;
            }
        }
        if (clipPct > 0.0f || peakDb >= peakGuardDb) {
            holdSteps = holdoffSteps;
            cleanSteps = 0;
            return std::max(0.0f, pct - dropDb / slope);
        }
        if (holdSteps > 0) {
            return pct;
        }
        if (++cleanSteps < cleanStepsBeforeProbe) {
            return pct;
        }
        cleanSteps = 0;
        return std::min(100.0f, pct + probeStepDb / slope);
    }
};

#endif // INCLUDE_RTLSDRCLIPGUARD_H
