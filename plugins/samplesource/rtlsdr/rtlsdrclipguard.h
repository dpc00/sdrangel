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

// ADS-B clip guard. It ignores the RMS target (ADS-B pulse RMS is low even for strong
// aircraft) and regulates peak headroom instead:
//   - meaningful ADC clipping in a 20 ms step (clip percentage at or above
//     clipTriggerPct, so isolated single-sample rail spikes/noise do not trigger) drops the
//     gain by the profile backoff (2 dB); clipping is acted on even in the holdoff;
//   - otherwise the gain crawls slowly toward the level that puts the recent peak at
//     -6.5 dBFS: up at 20 dB per 15 s (~1.33 dB/s) when peaks are lower than that, held
//     when they are at or above it, with a short exponential settle near the target.
// The recent peak is the worst non-clipped step peak seen with slow decay (~1 dB/s), so
// isolated rail/noise spikes neither cause a backoff/climb limit cycle nor pull the gain
// down; the gain settles at a headroom-appropriate level without hunting.
// Selecting/restarting the profile starts from the current gain with no jump.
struct RtlSdrAdsbClipGuard
{
    int holdSteps = 0;                      // post-backoff holdoff before resuming upward crawl
    int holdoffSteps = 8;                   // ~0.16 s at the 20 ms control period
    float peakSlowDb = -120.0f;             // worst recent non-clipped step peak, slow decay
    float peakDecayPerStepDb = 0.02f;       // ~1 dB/s at 20 ms control steps
    float clipTriggerPct = 0.01f;           // % clipped in a step before backoff (ignores isolated rail samples)
    float targetPeakDb = -6.5f;             // headroom target for upward gain adjustment
    float maxRiseStepDb = 20.0f / 750.0f;   // 20 dB over 15 s at 20 ms steps (~1.33 dB/s)
    float riseGain = 0.2f;                  // fraction of remaining headroom per step near target

    void reset()
    {
        holdSteps = 0;
        peakSlowDb = -120.0f;
    }

    template <typename TotalDbAtPct>
    float apply(float pct, float slopeDbPerPct, float clipPct, float peakDb,
                float dropDb, TotalDbAtPct totalDbAtPct)
    {
        (void) totalDbAtPct;
        const float slope = std::max(slopeDbPerPct, 1.0e-4f);
        if ((clipPct <= 0.0f) && (peakDb > peakSlowDb)) {
            peakSlowDb = peakDb;
        } else {
            peakSlowDb = std::max(-120.0f, peakSlowDb - peakDecayPerStepDb);
        }
        const bool inHold = holdSteps > 0;
        if (inHold) {
            --holdSteps;
        }
        if (clipPct >= clipTriggerPct) {
            holdSteps = holdoffSteps;
            // Estimate the peak after the backoff; the next step measures it for real.
            peakSlowDb = std::max(-120.0f, peakDb - dropDb);
            return std::max(0.0f, pct - dropDb / slope);
        }
        if (holdSteps > 0) {
            return pct;
        }
        const float headroomDb = targetPeakDb - peakSlowDb;
        if (headroomDb <= 0.0f) {
            return pct;
        }
        const float riseDb = std::min(maxRiseStepDb, headroomDb * riseGain);
        return std::min(100.0f, pct + riseDb / slope);
    }
};

#endif // INCLUDE_RTLSDRCLIPGUARD_H
