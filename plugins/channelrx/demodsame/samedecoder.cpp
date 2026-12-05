///////////////////////////////////////////////////////////////////////////////////
// SAME (Specific Area Message Encoding) decoder                                   //
//                                                                                 //
// Bit extraction follows multimon-ng's demod_eas.c (GPL), itself based on the     //
// AFSK demodulator by Thomas Sailer: a sliding correlator, a bounded decision     //
// integrator and a DPLL that keeps bit transitions at phase zero. The resulting   //
// one-decision-per-bit stream is UART framed here.                                //
///////////////////////////////////////////////////////////////////////////////////

#include "samedecoder.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {
    const double MARK_FREQ = 2083.3;
    const double SPACE_FREQ = 1562.5;
    const double BIT_RATE = 520.83;
    const int SUBSAMP = 2;
    const int INTEGRATOR_MAXVAL = 10;
    const unsigned int DLL_MAX_INC = 8192;
    const std::size_t MAX_TEXT = 512;
}

SAMEDecoder::SAMEDecoder(int sampleRate) :
    m_sampleRate(0),
    m_corrLen(92),
    m_subsamp(SUBSAMP),
    m_subsampCount(0),
    m_sphase(0),
    m_sphaseInc(0),
    m_integrator(0),
    m_shreg(0),
    m_inByte(false),
    m_bitCount(0),
    m_byte(0),
    m_ringPos(0),
    m_hasMessage(false),
    m_validMinutes(0),
    m_messageCount(0),
    m_samplesProcessed(0),
    m_candidateAt(0),
    m_lastReportedAt(0)
{
    setSampleRate(sampleRate);
}

void SAMEDecoder::setSampleRate(int sampleRate)
{
    if (sampleRate <= 0) {
        return;
    }

    m_sampleRate = sampleRate;
    m_corrLen = (int) (sampleRate / BIT_RATE);

    if (m_corrLen < 8) {
        m_corrLen = 8;
    }

    m_sphaseInc = (unsigned int) (0x10000u * BIT_RATE * SUBSAMP / sampleRate);

    m_markI.assign(m_corrLen, 0.0f);
    m_markQ.assign(m_corrLen, 0.0f);
    m_spaceI.assign(m_corrLen, 0.0f);
    m_spaceQ.assign(m_corrLen, 0.0f);

    double fm = 0.0;
    double fs = 0.0;

    for (int i = 0; i < m_corrLen; i++) {
        m_markI[i] = (float) std::cos(fm);
        m_markQ[i] = (float) std::sin(fm);
        m_spaceI[i] = (float) std::cos(fs);
        m_spaceQ[i] = (float) std::sin(fs);
        fm += 2.0 * M_PI * MARK_FREQ / sampleRate;
        fs += 2.0 * M_PI * SPACE_FREQ / sampleRate;
    }

    reset();
}

void SAMEDecoder::reset()
{
    m_subsampCount = 0;
    m_sphase = 0;
    m_integrator = 0;
    m_shreg = 0;
    m_inByte = false;
    m_bitCount = 0;
    m_byte = 0;
    m_text.clear();
    m_ring.assign(m_corrLen, 0.0f);
    m_ringPos = 0;
    m_hasMessage = false;
    m_candidates.clear();
#ifdef DEBUG_SAME
    m_debugBits = 0;
#endif
}

void SAMEDecoder::process(const float *samples, int count)
{
    for (int i = 0; i < count; i++) {
        m_ring[m_ringPos] = samples[i];
        m_ringPos = (m_ringPos + 1) % m_corrLen;
        ++m_samplesProcessed;

        if (++m_subsampCount >= m_subsamp) {
            m_subsampCount = 0;
            correlatorStep();
        }
    }
}

void SAMEDecoder::correlatorStep()
{
    double mi = 0.0, mq = 0.0, si = 0.0, sq = 0.0;

    for (int k = 0; k < m_corrLen; k++) {
        const float v = m_ring[(m_ringPos + k) % m_corrLen];
        mi += v * m_markI[k];
        mq += v * m_markQ[k];
        si += v * m_spaceI[k];
        sq += v * m_spaceQ[k];
    }

    const double f = mi * mi + mq * mq - si * si - sq * sq;

    m_shreg <<= 1;
    m_shreg |= (f > 0.0) ? 1u : 0u;

    if (f > 0.0 && m_integrator < INTEGRATOR_MAXVAL) {
        m_integrator++;
    } else if (f < 0.0 && m_integrator > -INTEGRATOR_MAXVAL) {
        m_integrator--;
    }

    // Keep bit transitions near phase zero.
    if ((m_shreg ^ (m_shreg >> 1)) & 1u) {
        if (m_sphase < (0x8000u - m_sphaseInc / 8)) {
            if (m_sphase > m_sphaseInc / 2) {
                m_sphase -= std::min((unsigned int) ((int) m_sphase * 0.5), DLL_MAX_INC);
            }
        } else {
            if (m_sphase < (0x10000u - m_sphaseInc / 2)) {
                m_sphase += std::min((unsigned int) ((int) (0x10000u - m_sphase) * 0.5), DLL_MAX_INC);
            }
        }
    }

    m_sphase += m_sphaseInc;

    if (m_sphase >= 0x10000u) {
        m_sphase = 1;

        const int bit = m_integrator >= 0 ? 1 : 0;

#ifdef DEBUG_SAME
        std::fputc(bit ? '1' : '0', stderr);
        if (++m_debugBits % 8 == 0) std::fputc(' ', stderr);
#endif

        onBit(bit);
    }
}

void SAMEDecoder::onBit(int bit)
{
    if (!m_inByte) {
        if (bit == 0) {
            m_inByte = true;
            m_bitCount = 0;
            m_byte = 0;
        }

        return;
    }

    if (m_bitCount < 8) {
        if (bit) {
            m_byte |= (unsigned char) (1u << m_bitCount);
        }

        m_bitCount++;
        return;
    }

    if (bit) {
        onByte(m_byte);
    }

    m_inByte = false;
    m_bitCount = 0;
    m_byte = 0;
}

void SAMEDecoder::onByte(unsigned char c)
{
    // CR, LF and the 0xAB preamble are not part of the header text.
    if (c < 0x20 || c > 0x7e) {
        return;
    }

    m_text.push_back((char) c);

    if (m_text.size() > MAX_TEXT) {
        m_text.erase(0, m_text.size() - MAX_TEXT);
    }

    // End of message: nothing to decode, drop whatever was accumulated.
    if (m_text.size() >= 4 && m_text.compare(m_text.size() - 4, 4, "NNNN") == 0) {
        m_text.clear();
        return;
    }

    const std::size_t start = m_text.find("ZCZC-");

    if (start == std::string::npos) {
        // Keep only what could be the beginning of a header prefix.
        if (m_text.size() > 5) {
            m_text.erase(0, m_text.size() - 5);
        }

        return;
    }

    if (start > 0) {
        m_text.erase(0, start);
    }

    // A complete header is
    //   ZCZC-ORG-EEE-PSSCCC+TTTT-JJJHHMM-LLLLLLLL-
    // The prefix "ZCZC-" already carries the first dash, so the closing dash is
    // the fifth one after it. Report at that dash instead of waiting for the
    // EOM: the EOM only comes after all three copies of the header, and
    // concatenating three headers into one string defeats the 2-of-3 check.
    std::size_t headerEnd = 0;
    int dashes = 0;

    for (std::size_t i = 5; i < m_text.size(); ++i)
    {
        if (m_text[i] == '-' && ++dashes == 5) {
            headerEnd = i + 1;
            break;
        }
    }

    if (headerEnd == 0) {
        return;
    }

    const std::string header = m_text.substr(0, headerEnd);
    m_text.erase(0, headerEnd);
    finalizeMessage(header);
}

void SAMEDecoder::finalizeMessage(const std::string& message)
{
    std::string fields[7];
    int fieldCount = 0;
    std::size_t start = 0;

    while (fieldCount < 7 && start <= message.size())
    {
        const std::size_t dash = message.find('-', start);

        if (dash == std::string::npos) {
            fields[fieldCount++] = message.substr(start);
            break;
        }

        fields[fieldCount++] = message.substr(start, dash - start);
        start = dash + 1;
    }

    if (fieldCount < 6 || fields[1].size() != 3 || fields[2].size() != 3) {
        return;
    }

    // Two identical headers out of the last three are required before the
    // message is reported. A repeat of a message already reported is ignored
    // for ten minutes, so the copies within one alert are not reported twice
    // while an unchanged header (the weekly test) still is, a week later.
    const unsigned long long window = (unsigned long long) m_sampleRate * 60;

    if (m_samplesProcessed - m_candidateAt > window) {
        m_candidates.clear();
    }

    if (message == m_lastReported &&
        (m_samplesProcessed - m_lastReportedAt) < (unsigned long long) m_sampleRate * 600)
    {
        return;
    }

    m_candidates.push_back(message);
    m_candidateAt = m_samplesProcessed;

    if (m_candidates.size() > 3) {
        m_candidates.erase(m_candidates.begin());
    }

    int matches = 0;

    for (const auto& candidate : m_candidates)
    {
        if (candidate == message) {
            ++matches;
        }
    }

    if (matches < 2) {
        return;
    }

    m_originator = fields[1];
    m_eventCode = fields[2];

    const std::string& areaTime = fields[3];
    const std::size_t plus = areaTime.find('+');

    if (plus != std::string::npos) {
        m_areas = areaTime.substr(0, plus);
        m_validMinutes = std::atoi(areaTime.c_str() + plus + 1);
    } else {
        m_areas = areaTime;
        m_validMinutes = 0;
    }

    m_lastMessage = message;
    m_lastReported = message;
    m_lastReportedAt = m_samplesProcessed;
    m_hasMessage = true;
    m_messageCount++;
    m_candidates.clear();
}

std::string SAMEDecoder::takeMessage()
{
    m_hasMessage = false;
    return m_lastMessage;
}
