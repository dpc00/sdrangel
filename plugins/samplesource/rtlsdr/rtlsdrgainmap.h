///////////////////////////////////////////////////////////////////////////////////
// Copyright (C) 2026                                                     //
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

#ifndef INCLUDE_RTLSDRGAINMAP_H
#define INCLUDE_RTLSDRGAINMAP_H

#include <cmath>
#include <cstdlib>
#include "rtlsdrgaincurve.h"
#include "rtlsdrvgain.h"

// R820T/R828D stage gain tables (dB, cumulative from index 0), from the tuner's measured
// step tables used by librtlsdr. Index 15 of the mixer is 0.8 dB below index 14 on the
// R820T, so the mixer useful range is indices 0..14.
static const float kRtlSdrLnaGainDb[16] = {
    0.0f, 0.9f, 2.2f, 6.2f, 10.0f, 11.3f, 14.4f, 16.6f,
    19.2f, 22.3f, 24.9f, 26.3f, 28.2f, 28.7f, 32.2f, 33.5f
};
static const float kRtlSdrMixGainDb[16] = {
    0.0f, 0.5f, 1.5f, 2.5f, 4.4f, 5.3f, 6.3f, 8.8f,
    10.5f, 11.5f, 12.3f, 13.9f, 15.2f, 15.8f, 16.1f, 15.3f
};

// The main Gain slider and SAGC use a linear-dB ladder in 0.01 dB steps: position 0..9960
// is 0.00..99.60 dB total gain. LNA index 0..15 and MIX index 0..14 are the nearest entries
// to the same percentage of each stage's own maximum gain, and the VGA pin word is
// linearized through the inverse reference spline to the exact dB remainder.
static const int kRtlSdrAgcLadderSize = 9961; // positions 0..9960, one step = 0.01 dB
static constexpr float kRtlSdrAgcLadderStepDb = 0.01f;
static const int kRtlSdrGainMaxLnaIndex = 15;
static const int kRtlSdrGainMaxMixIndex = 14;
static const int kRtlSdrVgaRawMin = -8192;
static const int kRtlSdrVgaRawMax = 8191;

struct RtlSdrGainStep
{
    int lna;
    int mix;
    int vgaWord;
    int lnaTenths;
    int mixTenths;
    int vgaTenths;
    int frontEndTenths;
};

// Total gain span of the reference tables: LNA 33.5 dB + MIX 16.1 dB + VGA 50.0 dB.
static constexpr float kRtlSdrAgcMaxDb = 99.6f;
static constexpr float kRtlSdrAgcStepDb = kRtlSdrAgcMaxDb / 100.0f;

static constexpr float kRtlSdrLnaMaxDb = 33.5f;
static constexpr float kRtlSdrMixMaxDb = 16.1f;
static constexpr float kRtlSdrVgaMaxDb = 50.0f;

// Stage-ordered gain allocation for best noise figure: fill the earliest stage first (LNA),
// then the mixer, and let the VGA supply only the remainder. The LNA is the receiver's first
// active stage and dominates the system noise figure; mixer gain follows; the post-mixer VGA
// contributes least to SNR. Ascending total gain therefore runs LNA 0..15, then MIX 0..14,
// then VGA 0..50 dB. The inverse spline gives the exact VGA remainder for the 0.01 dB target.
static inline RtlSdrGainStep rtlSdrGainStepForDb(float targetDb, int preferLna = -1, int preferMix = -1)
{
    (void) preferLna;
    (void) preferMix;
    targetDb = targetDb < 0.0f ? 0.0f : (targetDb > kRtlSdrAgcMaxDb ? kRtlSdrAgcMaxDb : targetDb);

    int bestL = 0;
    for (int l = 0; l <= kRtlSdrGainMaxLnaIndex; l++) {
        if (rtlsdrLnaGainDb(l) <= targetDb + 1.0e-4f) bestL = l;
        else break;
    }
    const float lnaDb = rtlsdrLnaGainDb(bestL);
    const float afterLnaDb = targetDb - lnaDb;

    int bestM = 0;
    for (int m = 0; m <= kRtlSdrGainMaxMixIndex; m++) {
        if (rtlsdrMixGainDb(m) <= afterLnaDb + 1.0e-4f) bestM = m;
        else break;
    }
    const float mixDb = rtlsdrMixGainDb(bestM);
    const float vgaDb = targetDb - lnaDb - mixDb < 0.0f ? 0.0f
                      : (targetDb - lnaDb - mixDb > kRtlSdrVgaMaxDb ? kRtlSdrVgaMaxDb : targetDb - lnaDb - mixDb);

    RtlSdrGainStep step;
    step.lna = bestL;
    step.mix = bestM;
    step.vgaWord = r82xxGainDbToIfAgcRaw(vgaDb);
    const float actualVgaDb = r82xxIfAgcRawToGainDb(step.vgaWord);
    step.lnaTenths = (int) std::lround(lnaDb * 10.0f);
    step.mixTenths = (int) std::lround(mixDb * 10.0f);
    step.vgaTenths = (int) std::lround(actualVgaDb * 10.0f);
    step.frontEndTenths = step.lnaTenths + step.mixTenths;
    return step;
}

static inline RtlSdrGainStep rtlSdrGainStepForPercentTenths(int percentTenths)
{
    percentTenths = percentTenths < 0 ? 0 : (percentTenths > 1000 ? 1000 : percentTenths);
    return rtlSdrGainStepForDb((float) percentTenths * kRtlSdrAgcStepDb / 10.0f);
}

static inline RtlSdrGainStep rtlSdrGainStepForPercentMilli(int percentMilli, int preferLna = -1, int preferMix = -1)
{
    percentMilli = percentMilli < 0 ? 0 : (percentMilli > 100000 ? 100000 : percentMilli);
    return rtlSdrGainStepForDb((float) percentMilli * kRtlSdrAgcStepDb / 1000.0f, preferLna, preferMix);
}

static inline float rtlSdrAgcLadderGainDb(float percent)
{
    percent = percent < 0.0f ? 0.0f : (percent > 100.0f ? 100.0f : percent);
    return percent * kRtlSdrAgcStepDb;
}

static inline RtlSdrGainStep rtlSdrAgcLadderEntry(int pos)
{
    pos = pos < 0 ? 0 : (pos >= kRtlSdrAgcLadderSize ? kRtlSdrAgcLadderSize - 1 : pos);
    return rtlSdrGainStepForDb((float) pos * kRtlSdrAgcLadderStepDb);
}

// WebAPI gain remains a 0..496 (0.0..49.6 dB) stock-scale composite value mapped linearly to
// the full 0.00..99.60 dB (0.01 dB step) slider range.
static inline int rtlSdrGainTenths(int lna, int mix)
{
    lna = lna < 0 ? 0 : (lna > 15 ? 15 : lna);
    mix = mix < 0 ? 0 : (mix > 15 ? 15 : mix);
    return (int) std::lround((rtlsdrLnaGainDb(lna) + rtlsdrMixGainDb(mix)) * 10.0f);
}

static inline int rtlSdrAgcLadderGainTenths(int pos)
{
    pos = pos < 0 ? 0 : (pos >= kRtlSdrAgcLadderSize ? kRtlSdrAgcLadderSize - 1 : pos);
    return (int) std::lround((float) pos * 496.0f / 9960.0f);
}

static inline int rtlSdrAgcLadderFrontEndTenths(int pos)
{
    return rtlSdrAgcLadderEntry(pos).frontEndTenths;
}

static inline int rtlSdrAgcLadderPosForGain(int gainTenths)
{
    int pos = (int) std::lround((float) gainTenths * 9960.0f / 496.0f);
    return pos < 0 ? 0 : (pos >= kRtlSdrAgcLadderSize ? kRtlSdrAgcLadderSize - 1 : pos);
}

static inline int rtlSdrAgcLadderPosForStages(int lna, int mix, int vgaWord)
{
    lna = lna < 0 ? 0 : (lna > kRtlSdrGainMaxLnaIndex ? kRtlSdrGainMaxLnaIndex : lna);
    mix = mix < 0 ? 0 : (mix > kRtlSdrGainMaxMixIndex ? kRtlSdrGainMaxMixIndex : mix);
    vgaWord = vgaWord < kRtlSdrVgaRawMin ? kRtlSdrVgaRawMin
            : (vgaWord > kRtlSdrVgaRawMax ? kRtlSdrVgaRawMax : vgaWord);
    const float totalDb = rtlsdrLnaGainDb(lna) + rtlsdrMixGainDb(mix) + r82xxIfAgcRawToGainDb(vgaWord);
    int pos = (int) std::lround(totalDb / kRtlSdrAgcLadderStepDb);
    return pos < 0 ? 0 : (pos >= kRtlSdrAgcLadderSize ? kRtlSdrAgcLadderSize - 1 : pos);
}

// Composite stock/WebAPI gain (tenths of a dB on the 0..49.6 scale) -> tandem percentage
// ladder step.
static inline void rtlSdrGainToStages(int gainTenths, int *lnaIdx, int *mixIdx, int *vgaWord)
{
    const int pos = rtlSdrAgcLadderPosForGain(gainTenths);
    const RtlSdrGainStep step = rtlSdrAgcLadderEntry(pos);
    if (lnaIdx) *lnaIdx = step.lna;
    if (mixIdx) *mixIdx = step.mix;
    if (vgaWord) *vgaWord = step.vgaWord;
}

#endif // INCLUDE_RTLSDRGAINMAP_H
