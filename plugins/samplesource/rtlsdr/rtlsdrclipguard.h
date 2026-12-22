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

// ADS-B clip guard (latched back-off). It ignores the RMS target (ADS-B pulse RMS is low
// even for strong aircraft) and regulates peak headroom only by reducing gain:
//   - any ADC clipping, or a 20 ms step peak at or above -3 dBFS, drops the gain by the
//     profile backoff (2 dB); actual clipping is always acted on, even in the holdoff;
//   - otherwise the reduced gain is held for the rest of the session. There is no upward
//     release/rebound when peaks fall; a strong burst therefore leaves the gain lower
//     instead of ramping it back up toward the clipping edge.
// Selecting/restarting the profile starts from the current gain with no jump.
struct RtlSdrAdsbClipGuard
{
    int holdSteps = 0;                      // post-backoff holdoff before peak-only triggers count
    int holdoffSteps = 8;                   // ~0.16 s at the 20 ms control period
    float peakGuardDb = -3.0f;              // hard peak limit (triggers backoff)

    void reset()
    {
        holdSteps = 0;
    }

    template <typename TotalDbAtPct>
    float apply(float pct, float slopeDbPerPct, float clipPct, float peakDb,
                float dropDb, TotalDbAtPct totalDbAtPct)
    {
        (void) totalDbAtPct;
        const float slope = std::max(slopeDbPerPct, 1.0e-4f);
        const bool inHold = holdSteps > 0;
        if (inHold) {
            --holdSteps;
        }
        if (clipPct > 0.0f || (!inHold && peakDb >= peakGuardDb)) {
            holdSteps = holdoffSteps;
            return std::max(0.0f, pct - dropDb / slope);
        }
        return pct;
    }
};

#endif // INCLUDE_RTLSDRCLIPGUARD_H
