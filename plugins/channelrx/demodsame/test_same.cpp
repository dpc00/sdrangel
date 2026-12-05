// Standalone regression test for SAMEDecoder.
//
// Build (WinLibs, no Qt needed):
//   g++ -std=c++17 -O2 test_same.cpp samedecoder.cpp -o test_same.exe
// then run test_same.exe; it exits non-zero on failure.
//
// The synthetic burst models the real signal: 16 bytes of 0xAB preamble, then
// each byte as a start bit (0), eight data bits LSB first and a stop bit (1).

#include "samedecoder.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static const int SR = 48000;
static const double BIT_RATE = 520.83;
static const double MARK_FREQ = 2083.3;
static const double SPACE_FREQ = 1562.5;

static double phase = 0.0;

static void tone(std::vector<float>& out, double freq, double seconds, double amp)
{
    const int n = (int) (seconds * SR);
    for (int i = 0; i < n; i++) out.push_back((float) (amp * std::sin(2.0 * M_PI * freq * i / SR)));
}

static void silence(std::vector<float>& out, double seconds)
{
    const int n = (int) (seconds * SR);
    for (int i = 0; i < n; i++) out.push_back(0.0f);
}

static void afskByte(std::vector<float>& out, unsigned char b, double amp)
{
    int bits[10];
    bits[0] = 0;
    for (int i = 0; i < 8; i++) bits[1 + i] = (b >> i) & 1;
    bits[9] = 1;
    const double spb = SR / BIT_RATE;
    for (int k = 0; k < 10; k++) {
        const double f = bits[k] ? MARK_FREQ : SPACE_FREQ;
        const int n = (int) std::lround(spb);
        for (int i = 0; i < n; i++) {
            out.push_back((float) (amp * std::sin(phase)));
            phase += 2.0 * M_PI * f / SR;
            if (phase > 2.0 * M_PI) phase -= 2.0 * M_PI;
        }
    }
}

static void burst(std::vector<float>& out, const std::string& header)
{
    for (int i = 0; i < 16; i++) afskByte(out, 0xAB, 0.5);
    for (char c : header) afskByte(out, (unsigned char) c, 0.5);
    for (char c : std::string("NNNN")) afskByte(out, (unsigned char) c, 0.5);
}

static int failures = 0;

static void check(bool ok, const char *what)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) failures++;
}

int main()
{
    const std::string header = "ZCZC-EAS-RWT-048013+0030-1234567-KLOX/NWS-";

    // One burst is not enough: a single corrupted copy must not be reported.
    {
        std::vector<float> audio;
        tone(audio, 1050.0, 1.0, 0.5);
        burst(audio, header);

        SAMEDecoder decoder(SR);
        decoder.process(audio.data(), (int) audio.size());
        check(!decoder.hasMessage(), "single burst is not reported");
    }

    // Two identical bursts out of the three a station sends are reported once.
    {
        std::vector<float> audio;
        tone(audio, 1050.0, 1.0, 0.5);
        burst(audio, header);
        silence(audio, 0.2);
        burst(audio, header);

        SAMEDecoder decoder(SR);
        decoder.process(audio.data(), (int) audio.size());
        check(decoder.hasMessage(), "two identical bursts are reported");
        check(decoder.messageCount() == 1, "message is reported only once");
        check(decoder.originator() == "EAS", "originator parsed");
        check(decoder.eventCode() == "RWT", "event parsed");
        check(decoder.areas() == "048013", "area parsed");
        check(decoder.validMinutes() == 30, "valid minutes parsed");
        check(decoder.lastMessage() == header, "whole header preserved");
    }

    // A third identical copy is a duplicate, not a second message.
    {
        std::vector<float> audio;
        tone(audio, 1050.0, 1.0, 0.5);
        for (int i = 0; i < 3; i++) { burst(audio, header); silence(audio, 0.2); }

        SAMEDecoder decoder(SR);
        decoder.process(audio.data(), (int) audio.size());
        check(decoder.messageCount() == 1, "three copies still report one message");
    }

    // A corrupted copy between two good ones must not change the reported text.
    {
        const std::string corrupted = "ZCZC-EAS-RWT-048019+0030-1234567-KLOX/NWS-";
        std::vector<float> audio;
        tone(audio, 1050.0, 1.0, 0.5);
        burst(audio, header);
        silence(audio, 0.2);
        burst(audio, corrupted);
        silence(audio, 0.2);
        burst(audio, header);

        SAMEDecoder decoder(SR);
        decoder.process(audio.data(), (int) audio.size());
        check(decoder.hasMessage() && decoder.areas() == "048013", "2-of-3 rejects a corrupt copy");
    }

    std::printf("%s\n", failures ? "FAILED" : "OK");
    return failures ? 1 : 0;
}
