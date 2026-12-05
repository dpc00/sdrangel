///////////////////////////////////////////////////////////////////////////////////
// SAME (Specific Area Message Encoding) decoder                                   //
//                                                                                 //
// Decodes NOAA weather radio alert bursts from demodulated narrowband FM audio:   //
// a 1050 Hz attention tone, then AFSK at 520.83 baud (mark 2083.3 Hz, space       //
// 1562.5 Hz). Bit extraction follows multimon-ng's demod_eas.c: a sliding         //
// correlator over one bit period, a bounded decision integrator and a DPLL that   //
// keeps bit transitions at phase zero. The bit stream is then UART framed         //
// (start 0, 8 data bits LSB first, stop 1), which re-synchronises on every byte.   //
///////////////////////////////////////////////////////////////////////////////////

#ifndef INCLUDE_CHANNELRX_DEMODSAME_SAMEDECODER_H_
#define INCLUDE_CHANNELRX_DEMODSAME_SAMEDECODER_H_

#include <string>
#include <vector>

class SAMEDecoder
{
public:
    explicit SAMEDecoder(int sampleRate = 48000);

    void setSampleRate(int sampleRate);
    void process(const float *samples, int count);
    void reset();

    bool hasMessage() const { return m_hasMessage; }
    std::string takeMessage();
    const std::string& lastMessage() const { return m_lastMessage; }
    const std::string& eventCode() const { return m_eventCode; }
    const std::string& areas() const { return m_areas; }
    int validMinutes() const { return m_validMinutes; }
    const std::string& originator() const { return m_originator; }
    int messageCount() const { return m_messageCount; }

private:
    void correlatorStep();
    void onBit(int bit);
    void onByte(unsigned char c);
    void finalizeMessage(const std::string& message);

    int m_sampleRate;
    int m_corrLen;
    int m_subsamp;
    int m_subsampCount;

    unsigned int m_sphase;
    unsigned int m_sphaseInc;
    int m_integrator;
    unsigned int m_shreg;

    bool m_inByte;
    int m_bitCount;
    unsigned char m_byte;
    std::string m_text;

    std::vector<float> m_ring;
    int m_ringPos;
    std::vector<float> m_markI;
    std::vector<float> m_markQ;
    std::vector<float> m_spaceI;
    std::vector<float> m_spaceQ;

    bool m_hasMessage;
    std::string m_lastMessage;
    std::string m_eventCode;
    std::string m_areas;
    int m_validMinutes;
    std::string m_originator;
    int m_messageCount;

    // A SAME header is sent three times in a row and every receiver is expected
    // to require two identical copies before acting on it (multimon-ng does the
    // same). A single corrupted copy would otherwise report a wrong event, area
    // or duration, which is worse than reporting nothing.
    std::vector<std::string> m_candidates;
    std::string m_lastReported;

    // Sample clock used to expire the 2-of-3 window and the duplicate filter,
    // so an unchanged weekly test is reported again a week later.
    unsigned long long m_samplesProcessed;
    unsigned long long m_candidateAt;
    unsigned long long m_lastReportedAt;
#ifdef DEBUG_SAME
    int m_debugBits = 0;
#endif
};

#endif // INCLUDE_CHANNELRX_DEMODSAME_SAMEDECODER_H_
