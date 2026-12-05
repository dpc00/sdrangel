<h1>SAME decoder plugin</h1>

<h2>Introduction</h2>

This plugin decodes NOAA Weather Radio (NWR) Specific Area Message Encoding (SAME)
headers from a narrowband FM signal. It produces the audio as well, but its main
output is the decoded header: event code, area code and valid time.

SAME is the 520.83 baud AFSK protocol NWR stations use before an alert:
mark 2083.3 Hz, space 1562.5 Hz, one start bit, eight data bits LSB first and one
stop bit per byte. A header looks like

    ZCZC-WXR-RWT-048013+0030-1234567-KLOX/NWS-

and is transmitted three times in a row after a 1050 Hz attention tone, followed
by the end-of-message marker `NNNN`. The decoder requires two identical copies of
a header (out of the last three) before reporting it, so a corrupted copy cannot
produce a wrong event, area or duration.

The channel does not use the 1050 Hz tone: decoding starts as soon as a valid
header is seen.

<h2>Interface</h2>

The top and bottom bars of the channel window are described
[here](../../../sdrgui/channel/readme.md)

The first row of the panel reports the last decoded message, starting as
"No SAME message". Decoded messages are also written to the application log.

The RF, audio and squelch controls are the ones of the NFM demodulator this
channel is derived from:

  - **Volume**: audio volume as a percentage, 0 to 100% (100% is unity gain and
    there is no gain above unity). The decoder is not affected by the volume or
    by the audio mute: muting the audio keeps the decoding running.
  - **RF bandwidth**: bandwidth of the filter applied before the discriminator.
    NWR uses 25 kHz channel spacing, so 12.5 kHz is the usual setting.
  - **AF bandwidth**: audio bandwidth after demodulation. NWR audio is
    300-3000 Hz.
  - **FM deviation**: expected FM peak deviation. NWR uses +/-5 kHz.
  - **Squelch**: power (default) or delta squelch. The default threshold is
    fully open (-100 dB) because NWR signals are often weak.
  - **CTCSS/DCS**: sub-audible tone squelch. Not used by NWR; keep it off. When
    either is enabled it gates the audio output only, never the decoder.

<h2>Limitations</h2>

A new channel type needs generated swagger classes (`SWGSAMEDemodSettings` and
`SWGSAMEDemodReport`) before it can expose settings and a report through the Web
API. Those are produced by the project's swagger code generator, so at present
this channel has no Web API adapter: settings are changed in the channel panel
and the decode is visible in the panel and in the log.

<h2>References</h2>

  - NOAA NWR SAME protocol: https://www.weather.gov/nwr/same
  - multimon-ng `demod_eas.c`, whose bit extraction this decoder follows.
