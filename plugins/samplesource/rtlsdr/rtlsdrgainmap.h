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

// R820T/R828D stage gain maxima and the RTL2832U DVGA gain span.
static constexpr float kRtlSdrLnaMaxDb = 33.5f;
static constexpr float kRtlSdrMixMaxDb = 16.1f;
static constexpr float kRtlSdrVgaMaxDb = 50.0f;
// RTL2832U DVGA (the digital/ADC variable-gain stage) when the DAGC loop is off:
// page 0 0x18, 7 bits. Bench-verified linear voltage gain = code / 16:
// code 16 = 0 dB, code 8 = -6 dB, code 32 = +6 dB, code 127 = +17.99 dB, code 1 = -24.08 dB.
static constexpr float kRtlSdrDvgaMaxDb = 17.993675f; // 20*log10(127/16)
static const int kRtlSdrDvgaMinCode = 1;
static const int kRtlSdrDvgaMaxCode = 127;
static const int kRtlSdrDvgaUnityCode = 16;
// Digital AGC readback (dagc_val, page 3 0x05) is displayed relative to the manual DVGA 0 dB
// stage so SAGC's DVGA and DAGC's replacement stage read on the same scale. The datasheet
// gives dagc_val/16 for the DAGC block, but bench comparison at identical analog stages
// measured a fixed -9.54 dB offset against manual DVGA 0 dB (dagc_val 55.7 read +1.3 dB
// louder than p0 0x18 code 16): unity relative to DVGA 0 dB is code 48 (3 * 16).
static const int kRtlSdrDagcUnityCode = 48;

// The main Gain slider and SAGC use a linear-dB ladder in 0.01 dB steps: position 0..11759
// is 0.00..117.59 dB total gain across the four stages LNA + MIX + VGA + DVGA. LNA index
// 0..15 and MIX index 0..14 are chosen from the selected distribution plan, the DVGA code
// 1..127 contributes its positive share, and the VGA pin word absorbs the exact dB remainder.
// DVGA attenuation (codes below unity 16) is used only as residual trim when hardware-owned
// stages already exceed the requested total.
static constexpr float kRtlSdrAnalogMaxDb =
        kRtlSdrLnaMaxDb + kRtlSdrMixMaxDb + kRtlSdrVgaMaxDb; // 99.60 dB (LNA+MIX+VGA)
static constexpr float kRtlSdrAgcMaxDb =
        kRtlSdrAnalogMaxDb + kRtlSdrDvgaMaxDb; // 117.593675
static constexpr float kRtlSdrAgcStepDb = kRtlSdrAgcMaxDb / 100.0f;
static constexpr float kRtlSdrAgcLadderStepDb = 0.01f;
static const int kRtlSdrAgcLadderSize = 11760; // positions 0..11759, one step = 0.01 dB
static const int kRtlSdrAnalogLadderSize = 9961; // positions 0..9960 = 0.00..99.60 dB
static const int kRtlSdrGainMaxLnaIndex = 15;
static const int kRtlSdrGainMaxMixIndex = 14;
static const int kRtlSdrVgaRawMin = -8192;
static const int kRtlSdrVgaRawMax = 8191;

struct RtlSdrGainStep
{
    int lna;
    int mix;
    int vgaWord;
    int dvga;
    int lnaTenths;
    int mixTenths;
    int vgaTenths;
    int dvgaTenths;
    int frontEndTenths;
    int totalTenths;
};

static inline float rtlSdrDvgaGainDb(int code)
{
    code = code < kRtlSdrDvgaMinCode ? kRtlSdrDvgaMinCode
         : (code > kRtlSdrDvgaMaxCode ? kRtlSdrDvgaMaxCode : code);
    return 20.0f * std::log10((float) code / (float) kRtlSdrDvgaUnityCode);
}

static inline int rtlSdrDvgaNearestCode(float gainDb)
{
    if (gainDb <= -40.0f) return kRtlSdrDvgaMinCode;
    if (gainDb >= kRtlSdrDvgaMaxDb) return kRtlSdrDvgaMaxCode;
    const float linear = (float) kRtlSdrDvgaUnityCode * std::pow(10.0f, gainDb / 20.0f);
    const int center = (int) std::lround(linear);
    int best = center < kRtlSdrDvgaMinCode ? kRtlSdrDvgaMinCode
             : (center > kRtlSdrDvgaMaxCode ? kRtlSdrDvgaMaxCode : center);
    float bestErr = std::fabs(rtlSdrDvgaGainDb(best) - gainDb);
    for (int c = center - 2; c <= center + 2; c++) {
        if (c < kRtlSdrDvgaMinCode || c > kRtlSdrDvgaMaxCode) continue;
        const float err = std::fabs(rtlSdrDvgaGainDb(c) - gainDb);
        if (err < bestErr - 1.0e-6f) {
            bestErr = err;
            best = c;
        }
    }
    return best;
}

// Gain-distribution plans. The SAGC and manual ladder choose a total target gain in dB and
// then split it across the R820T stages plus the RTL2832U DVGA according to the selected plan.
// Every plan fills LNA/MIX/VGA first; DVGA is only the range extension above the analog
// ceiling. The six priority permutations fill
// LNA/MIX/VGA in the listed order with the DVGA taking whatever remains above 99.6 dB. AUTO
// uses LNA-first for the ADS-B profile (weak-pulse sensitivity) and equal-percentage for
// everything else and for the manual gain control. The live sweep in CHARACTERISATION.md
// section 21 was traffic-noise limited and did not establish a better default.
typedef enum {
    RTL_SDR_GAIN_DIST_AUTO = 0,
    RTL_SDR_GAIN_DIST_EQUAL_PERCENT = 1,
    RTL_SDR_GAIN_DIST_EQUAL_DB = 2,
    RTL_SDR_GAIN_DIST_EQUAL_INDEX = 3,
    RTL_SDR_GAIN_DIST_CAP_75 = 4,
    RTL_SDR_GAIN_DIST_CAP_50 = 5,
    RTL_SDR_GAIN_DIST_CAP_25 = 6,
    RTL_SDR_GAIN_DIST_LNA_MIX_VGA = 7,
    RTL_SDR_GAIN_DIST_LNA_VGA_MIX = 8,
    RTL_SDR_GAIN_DIST_MIX_LNA_VGA = 9,
    RTL_SDR_GAIN_DIST_MIX_VGA_LNA = 10,
    RTL_SDR_GAIN_DIST_VGA_LNA_MIX = 11,
    RTL_SDR_GAIN_DIST_VGA_MIX_LNA = 12,
    RTL_SDR_GAIN_DIST_COUNT = 13
} RtlSdrGainDist;

static inline int rtlSdrEffectiveGainDist(int dist, bool adsbProfile)
{
    if (dist == RTL_SDR_GAIN_DIST_AUTO) {
        return adsbProfile ? RTL_SDR_GAIN_DIST_LNA_MIX_VGA : RTL_SDR_GAIN_DIST_EQUAL_PERCENT;
    }
    if (dist < RTL_SDR_GAIN_DIST_AUTO || dist >= RTL_SDR_GAIN_DIST_COUNT) {
        return RTL_SDR_GAIN_DIST_EQUAL_PERCENT;
    }
    return dist;
}

static inline int rtlSdrNearestLnaIndex(float targetDb, int preferLna = -1)
{
    int best = 0;
    float bestScore = 1.0e9f;
    for (int i = 0; i <= kRtlSdrGainMaxLnaIndex; i++) {
        float score = std::fabs(rtlsdrLnaGainDb(i) - targetDb);
        if (i == preferLna) score -= 0.15f;
        if (score < bestScore - 1.0e-5f) {
            bestScore = score;
            best = i;
        }
    }
    return best;
}

static inline int rtlSdrNearestMixIndex(float targetDb, int preferMix = -1)
{
    int best = 0;
    float bestScore = 1.0e9f;
    for (int i = 0; i <= kRtlSdrGainMaxMixIndex; i++) {
        float score = std::fabs(rtlsdrMixGainDb(i) - targetDb);
        if (i == preferMix) score -= 0.15f;
        if (score < bestScore - 1.0e-5f) {
            bestScore = score;
            best = i;
        }
    }
    return best;
}

static inline int rtlSdrFloorLnaIndex(float maxDb)
{
    int best = 0;
    for (int i = 0; i <= kRtlSdrGainMaxLnaIndex; i++) {
        if (rtlsdrLnaGainDb(i) <= maxDb + 1.0e-4f) best = i;
        else break;
    }
    return best;
}

static inline int rtlSdrFloorMixIndex(float maxDb)
{
    int best = 0;
    for (int i = 0; i <= kRtlSdrGainMaxMixIndex; i++) {
        if (rtlsdrMixGainDb(i) <= maxDb + 1.0e-4f) best = i;
        else break;
    }
    return best;
}

static inline RtlSdrGainStep rtlSdrGainStepForDb(float targetDb, int dist = RTL_SDR_GAIN_DIST_EQUAL_PERCENT,
                                                  int preferLna = -1, int preferMix = -1,
                                                  bool lnaFixed = false, int fixedLnaIdx = 0,
                                                  bool mixFixed = false, int fixedMixIdx = 0,
                                                  bool dagcOwnsDvga = false)
{
    targetDb = targetDb < 0.0f ? 0.0f : (targetDb > kRtlSdrAgcMaxDb ? kRtlSdrAgcMaxDb : targetDb);
    dist = rtlSdrEffectiveGainDist(dist, false);
    fixedLnaIdx = fixedLnaIdx < 0 ? 0 : (fixedLnaIdx > kRtlSdrGainMaxLnaIndex ? kRtlSdrGainMaxLnaIndex : fixedLnaIdx);
    fixedMixIdx = fixedMixIdx < 0 ? 15 : (fixedMixIdx > 15 ? 15 : fixedMixIdx);

    const float fixedLnaDb = lnaFixed ? rtlsdrLnaGainDb(fixedLnaIdx) : 0.0f;
    const float fixedMixDb = mixFixed ? rtlsdrMixGainDb(fixedMixIdx) : 0.0f;
    const float fixedTotal = fixedLnaDb + fixedMixDb;
    const float capL = lnaFixed ? 0.0f : kRtlSdrLnaMaxDb;
    const float capM = mixFixed ? 0.0f : kRtlSdrMixMaxDb;
    const float capV = kRtlSdrVgaMaxDb;
    // With the RTL2832U DAGC loop enabled the chip owns DVGA (p0 0x18), so the manual
    // ladder must allocate only the three analog stages. Without this the ladder placed a
    // DVGA share that was never written, and the readback snapped the slider down by it.
    const float capD = dagcOwnsDvga ? 0.0f : kRtlSdrDvgaMaxDb;
    const float analogCap = capL + capM + capV;
    const float analogMax = fixedTotal + analogCap;
    const float maxTarget = analogMax + capD;
    if (targetDb > maxTarget) targetDb = maxTarget;
    // DVGA is the last-resort range extension: every distribution plan allocates the target
    // across LNA/MIX/VGA first, and DVGA gets 0 dB unless the analog stages (or the stages not
    // locked by hardware AGC plus VGA) cannot supply the requested total. This keeps weak-signal
    // sensitivity in the analog front end instead of trading it for post-ADC digital gain.
    const float excessDvgaDb = targetDb > analogMax ? (targetDb - analogMax) : 0.0f;
    const float analogTargetDb = targetDb > analogMax ? analogMax : targetDb;
    const float totalCap = analogCap;
    const float budgetDb = targetDb - fixedTotal;
    const float analogBudgetDb = analogTargetDb - fixedTotal;
    const float remDb = analogBudgetDb <= 0.0f ? 0.0f : (analogBudgetDb < totalCap ? analogBudgetDb : totalCap);
    // When DVGA is unavailable the VGA word has to absorb the exact remainder, so round the
    // discrete LNA/MIX indices down instead of up. That keeps LNA+MIX <= target and avoids a
    // negative VGA remainder that only DVGA attenuation used to absorb.
    auto nearestLna = [&](float db) {
        return dagcOwnsDvga ? rtlSdrFloorLnaIndex(db) : rtlSdrNearestLnaIndex(db, preferLna);
    };
    auto nearestMix = [&](float db) {
        return dagcOwnsDvga ? rtlSdrFloorMixIndex(db) : rtlSdrNearestMixIndex(db, preferMix);
    };

    int bestL = lnaFixed ? fixedLnaIdx : 0;
    int bestM = mixFixed ? fixedMixIdx : 0;
    float lnaDb = fixedLnaDb;
    float mixDb = fixedMixDb;
    float dvgaDb = 0.0f;

    if (dist == RTL_SDR_GAIN_DIST_EQUAL_PERCENT) {
        const float pct = totalCap > 0.0f ? remDb / totalCap : 0.0f;
        if (!lnaFixed) {
            bestL = nearestLna(pct * kRtlSdrLnaMaxDb);
            lnaDb = rtlsdrLnaGainDb(bestL);
        }
        if (!mixFixed) {
            bestM = nearestMix(pct * kRtlSdrMixMaxDb);
            mixDb = rtlsdrMixGainDb(bestM);
        }
        dvgaDb = 0.0f;
    } else if (dist == RTL_SDR_GAIN_DIST_EQUAL_DB) {
        // Equal dB share across the available stages, with water-filling at each cap.
        float alloc[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        const float cap[4] = { capL, capM, capV, 0.0f };
        bool open[4] = { capL > 0.0f, capM > 0.0f, true, false };
        float rem = remDb;
        for (int iter = 0; iter < 4; iter++) {
            const int n = (open[0] ? 1 : 0) + (open[1] ? 1 : 0)
                        + (open[2] ? 1 : 0) + (open[3] ? 1 : 0);
            if (n == 0) break;
            const float share = rem / (float) n;
            bool capped = false;
            for (int i = 0; i < 4; i++) {
                if (!open[i]) continue;
                const float room = cap[i] - alloc[i];
                if (room <= share + 1.0e-5f) {
                    alloc[i] = cap[i];
                    rem -= room;
                    open[i] = false;
                    capped = true;
                }
            }
            if (!capped) {
                for (int i = 0; i < 4; i++) {
                    if (open[i]) alloc[i] += share;
                }
                break;
            }
        }
        if (!lnaFixed) {
            bestL = nearestLna(alloc[0]);
            lnaDb = rtlsdrLnaGainDb(bestL);
        }
        if (!mixFixed) {
            bestM = nearestMix(alloc[1]);
            mixDb = rtlsdrMixGainDb(bestM);
        }
        dvgaDb = 0.0f;
    } else if (dist == RTL_SDR_GAIN_DIST_EQUAL_INDEX) {
        // Same fraction of each discrete index range (LNA 0..15, MIX 0..14); DVGA takes the
        // same fraction of its positive gain range and VGA supplies the exact dB remainder.
        const float frac = totalCap > 0.0f ? remDb / totalCap : 0.0f;
        if (!lnaFixed) {
            const float lnaSteps = frac * kRtlSdrGainMaxLnaIndex;
            bestL = dagcOwnsDvga ? (int) std::floor(lnaSteps) : (int) std::lround(lnaSteps);
            bestL = bestL < 0 ? 0 : (bestL > kRtlSdrGainMaxLnaIndex ? kRtlSdrGainMaxLnaIndex : bestL);
            lnaDb = rtlsdrLnaGainDb(bestL);
        }
        if (!mixFixed) {
            const float mixSteps = frac * kRtlSdrGainMaxMixIndex;
            bestM = dagcOwnsDvga ? (int) std::floor(mixSteps) : (int) std::lround(mixSteps);
            bestM = bestM < 0 ? 0 : (bestM > kRtlSdrGainMaxMixIndex ? kRtlSdrGainMaxMixIndex : bestM);
            mixDb = rtlsdrMixGainDb(bestM);
        }
        dvgaDb = 0.0f;
    } else if (dist == RTL_SDR_GAIN_DIST_CAP_75 || dist == RTL_SDR_GAIN_DIST_CAP_50
               || dist == RTL_SDR_GAIN_DIST_CAP_25) {
        // Balanced allocation with the LNA/MIX share capped at 75/50/25 % of their maximum.
        // The back-end takes the rest in VGA; if the cap + VGA cannot reach the analog target
        // the front-end is allowed past the cap. DVGA is added only above the analog ceiling.
        const float capFrac = dist == RTL_SDR_GAIN_DIST_CAP_75 ? 0.75f
                            : (dist == RTL_SDR_GAIN_DIST_CAP_50 ? 0.50f : 0.25f);
        const float feCap = capL + capM;
        const float fracAll = totalCap > 0.0f ? remDb / totalCap : 0.0f;
        const float feEqual = fracAll * feCap;
        const float feCapped = capFrac * feCap;
        const float backendCap = capV;
        const float feNeededForBackend = remDb > backendCap ? remDb - backendCap : 0.0f;
        const float feTarget = std::fmax(std::fmin(feEqual, feCapped), feNeededForBackend);
        if (!lnaFixed && !mixFixed && feCap > 0.0f) {
            const float feFrac = feTarget / feCap;
            bestL = nearestLna(feFrac * kRtlSdrLnaMaxDb);
            bestM = nearestMix(feFrac * kRtlSdrMixMaxDb);
            lnaDb = rtlsdrLnaGainDb(bestL);
            mixDb = rtlsdrMixGainDb(bestM);
        } else if (!lnaFixed) {
            bestL = nearestLna(std::fmin(feTarget, capL));
            lnaDb = rtlsdrLnaGainDb(bestL);
        } else if (!mixFixed) {
            bestM = nearestMix(std::fmin(feTarget, capM));
            mixDb = rtlsdrMixGainDb(bestM);
        }
        // Above the VGA+DVGA capacity the front-end must supply feNeededForBackend. Nearest
        // index rounding can fall below that requirement; step the owned front-end up until
        // the minimum is met so the top of the extended range stays reachable.
        if (remDb > backendCap) {
            for (int guard = 0; guard < 32; guard++) {
                const float ownedFeNow = (lnaFixed ? 0.0f : lnaDb) + (mixFixed ? 0.0f : mixDb);
                if (ownedFeNow >= feTarget - 0.01f) break;
                const bool canL = !lnaFixed && bestL < kRtlSdrGainMaxLnaIndex;
                const bool canM = !mixFixed && bestM < kRtlSdrGainMaxMixIndex;
                if (!canL && !canM) break;
                const float nextL = canL ? rtlsdrLnaGainDb(bestL + 1) - lnaDb : 1.0e9f;
                const float nextM = canM ? rtlsdrMixGainDb(bestM + 1) - mixDb : 1.0e9f;
                if (nextL <= nextM) {
                    ++bestL;
                    lnaDb = rtlsdrLnaGainDb(bestL);
                } else {
                    ++bestM;
                    mixDb = rtlsdrMixGainDb(bestM);
                }
            }
        }
        dvgaDb = 0.0f;
    } else {
        int order[3] = { 2, 1, 0 }; // VGA, MIX, LNA default
        switch (dist) {
        case RTL_SDR_GAIN_DIST_LNA_MIX_VGA: order[0] = 0; order[1] = 1; order[2] = 2; break;
        case RTL_SDR_GAIN_DIST_LNA_VGA_MIX: order[0] = 0; order[1] = 2; order[2] = 1; break;
        case RTL_SDR_GAIN_DIST_MIX_LNA_VGA: order[0] = 1; order[1] = 0; order[2] = 2; break;
        case RTL_SDR_GAIN_DIST_MIX_VGA_LNA: order[0] = 1; order[1] = 2; order[2] = 0; break;
        case RTL_SDR_GAIN_DIST_VGA_LNA_MIX: order[0] = 2; order[1] = 0; order[2] = 1; break;
        case RTL_SDR_GAIN_DIST_VGA_MIX_LNA: order[0] = 2; order[1] = 1; order[2] = 0; break;
        default: break;
        }
        float remaining = remDb;
        for (int k = 0; k < 3; k++) {
            if (order[k] == 0 && !lnaFixed) {
                const float take = remaining < capL ? remaining : capL;
                bestL = rtlSdrFloorLnaIndex(take);
                lnaDb = rtlsdrLnaGainDb(bestL);
                remaining -= lnaDb;
            } else if (order[k] == 1 && !mixFixed) {
                const float take = remaining < capM ? remaining : capM;
                bestM = rtlSdrFloorMixIndex(take);
                mixDb = rtlsdrMixGainDb(bestM);
                remaining -= mixDb;
            } else if (order[k] == 2) {
                const float take = remaining < capV ? remaining : capV;
                remaining -= take;
            }
        }
        // DVGA is filled only from the excess above the analog ceiling (handled below).
        dvgaDb = 0.0f;
    }

    dvgaDb = dagcOwnsDvga ? 0.0f : excessDvgaDb;
    int dvgaCode = dagcOwnsDvga ? kRtlSdrDvgaUnityCode : rtlSdrDvgaNearestCode(dvgaDb);
    float dvgaActualDb = dagcOwnsDvga ? 0.0f : rtlSdrDvgaGainDb(dvgaCode);
    const float ownedLnaDb = lnaFixed ? 0.0f : lnaDb;
    const float ownedMixDb = mixFixed ? 0.0f : mixDb;
    const float vgaUnclamped = budgetDb - ownedLnaDb - ownedMixDb - dvgaActualDb;
    float vgaDb = vgaUnclamped < 0.0f ? 0.0f : (vgaUnclamped > capV ? capV : vgaUnclamped);
    const float residualDb = vgaUnclamped - vgaDb;
    if (!dagcOwnsDvga && std::fabs(residualDb) > 1.0e-4f) {
        // VGA is at a rail (usually 0 dB when hardware-owned stages exceed the target):
        // let the DVGA absorb the residual, including negative attenuation.
        dvgaCode = rtlSdrDvgaNearestCode(dvgaActualDb + residualDb);
        dvgaActualDb = rtlSdrDvgaGainDb(dvgaCode);
        const float vgaAgain = budgetDb - ownedLnaDb - ownedMixDb - dvgaActualDb;
        vgaDb = vgaAgain < 0.0f ? 0.0f : (vgaAgain > capV ? capV : vgaAgain);
    }

    RtlSdrGainStep step;
    step.lna = lnaFixed ? fixedLnaIdx : bestL;
    step.mix = mixFixed ? fixedMixIdx : bestM;
    step.vgaWord = r82xxGainDbToIfAgcRaw(vgaDb);
    step.dvga = dvgaCode;
    const float actualVgaDb = r82xxIfAgcRawToGainDb(step.vgaWord);
    step.lnaTenths = (int) std::lround(lnaDb * 10.0f);
    step.mixTenths = (int) std::lround(mixDb * 10.0f);
    step.vgaTenths = (int) std::lround(actualVgaDb * 10.0f);
    step.dvgaTenths = (int) std::lround(dvgaActualDb * 10.0f);
    step.frontEndTenths = step.lnaTenths + step.mixTenths;
    step.totalTenths = step.frontEndTenths + step.vgaTenths + step.dvgaTenths;
    return step;
}

// Allocate only the stages SAGC actually owns while hardware AGC owns (locks) LNA and/or MIX.
// Locked stages keep their live hardware indices; the remaining stages follow the selected
// distribution plan from the remaining budget, with VGA as remainder and DVGA residual trim.
// Without locks this is identical to rtlSdrGainStepForDb().
static inline RtlSdrGainStep rtlSdrGainStepForDbLocked(float targetDb, int dist,
                                                       bool lnaFixed, int fixedLnaIdx,
                                                       bool mixFixed, int fixedMixIdx,
                                                       int preferLna = -1, int preferMix = -1)
{
    return rtlSdrGainStepForDb(targetDb, dist, preferLna, preferMix,
                               lnaFixed, fixedLnaIdx, mixFixed, fixedMixIdx);
}

static inline RtlSdrGainStep rtlSdrGainStepForPercentTenths(int percentTenths, int dist = RTL_SDR_GAIN_DIST_EQUAL_PERCENT)
{
    percentTenths = percentTenths < 0 ? 0 : (percentTenths > 1000 ? 1000 : percentTenths);
    return rtlSdrGainStepForDb((float) percentTenths * kRtlSdrAgcStepDb / 10.0f, dist);
}

static inline RtlSdrGainStep rtlSdrGainStepForPercentMilli(int percentMilli, int preferLna = -1, int preferMix = -1)
{
    percentMilli = percentMilli < 0 ? 0 : (percentMilli > 100000 ? 100000 : percentMilli);
    return rtlSdrGainStepForDb((float) percentMilli * kRtlSdrAgcStepDb / 1000.0f,
                               RTL_SDR_GAIN_DIST_EQUAL_PERCENT, preferLna, preferMix);
}

static inline float rtlSdrAgcLadderGainDb(float percent)
{
    percent = percent < 0.0f ? 0.0f : (percent > 100.0f ? 100.0f : percent);
    return percent * kRtlSdrAgcStepDb;
}

static inline RtlSdrGainStep rtlSdrAgcLadderEntry(int pos, int dist = RTL_SDR_GAIN_DIST_EQUAL_PERCENT,
                                                  bool dagcOwnsDvga = false)
{
    const int maxPos = dagcOwnsDvga ? kRtlSdrAnalogLadderSize : kRtlSdrAgcLadderSize;
    pos = pos < 0 ? 0 : (pos >= maxPos ? maxPos - 1 : pos);
    return rtlSdrGainStepForDb((float) pos * kRtlSdrAgcLadderStepDb, dist,
                               -1, -1, false, 0, false, 0, dagcOwnsDvga);
}

// WebAPI gain keeps the legacy stock scale: 0..496 maps linearly to the old 99.60 dB
// three-stage ladder, and the extended linear ladder continues at the same slope up to
// 586 (117.59 dB with the DVGA fourth stage).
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

static inline int rtlSdrAgcLadderFrontEndTenths(int pos, int dist = RTL_SDR_GAIN_DIST_EQUAL_PERCENT)
{
    return rtlSdrAgcLadderEntry(pos, dist).frontEndTenths;
}

static inline int rtlSdrAgcLadderTotalTenths(int pos, int dist = RTL_SDR_GAIN_DIST_EQUAL_PERCENT)
{
    return rtlSdrAgcLadderEntry(pos, dist).totalTenths;
}

static inline int rtlSdrAgcLadderPosForGain(int gainTenths)
{
    int pos = (int) std::lround((float) gainTenths * 9960.0f / 496.0f);
    return pos < 0 ? 0 : (pos >= kRtlSdrAgcLadderSize ? kRtlSdrAgcLadderSize - 1 : pos);
}

static inline int rtlSdrAgcLadderPosForStages(int lna, int mix, int vgaWord,
                                              int dvgaCode = kRtlSdrDvgaUnityCode)
{
    lna = lna < 0 ? 0 : (lna > kRtlSdrGainMaxLnaIndex ? kRtlSdrGainMaxLnaIndex : lna);
    mix = mix < 0 ? 0 : (mix > kRtlSdrGainMaxMixIndex ? kRtlSdrGainMaxMixIndex : mix);
    vgaWord = vgaWord < kRtlSdrVgaRawMin ? kRtlSdrVgaRawMin
            : (vgaWord > kRtlSdrVgaRawMax ? kRtlSdrVgaRawMax : vgaWord);
    const float totalDb = rtlsdrLnaGainDb(lna) + rtlsdrMixGainDb(mix)
                        + r82xxIfAgcRawToGainDb(vgaWord) + rtlSdrDvgaGainDb(dvgaCode);
    int pos = (int) std::lround(totalDb / kRtlSdrAgcLadderStepDb);
    return pos < 0 ? 0 : (pos >= kRtlSdrAgcLadderSize ? kRtlSdrAgcLadderSize - 1 : pos);
}

// Composite stock/WebAPI gain -> four-stage ladder step (including the DVGA code).
static inline void rtlSdrGainToStages(int gainTenths, int *lnaIdx, int *mixIdx, int *vgaWord,
                                      int dist = RTL_SDR_GAIN_DIST_EQUAL_PERCENT,
                                      int *dvgaCode = nullptr, bool dagcOwnsDvga = false)
{
    int pos = rtlSdrAgcLadderPosForGain(gainTenths);
    if (dagcOwnsDvga) {
        // DAGC owns the DVGA, so the analog stages top out at 99.6 dB.
        pos = rtlSdrAgcLadderPosForGain(gainTenths < 496 ? gainTenths : 496);
    }
    const RtlSdrGainStep step = rtlSdrAgcLadderEntry(pos, dist, dagcOwnsDvga);
    if (lnaIdx) *lnaIdx = step.lna;
    if (mixIdx) *mixIdx = step.mix;
    if (vgaWord) *vgaWord = step.vgaWord;
    if (dvgaCode) *dvgaCode = step.dvga;
}

#endif // INCLUDE_RTLSDRGAINMAP_H
