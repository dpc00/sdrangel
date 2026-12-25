<h1>RTLSDR input plugin</h1>

<h2>Introduction</h2>

This input sample source plugin gets its samples from a [RTLSDR device](http://www.rtl-sdr.com/).

Measured device findings, register/control facts, frequency-response data and raw records live in [CHARACTERISATION.md](CHARACTERISATION.md) and [doc/data/](doc/data/README.md).

<h2>Build</h2>

The plugin will be built only if the [RTLSDR host library](https://github.com/f4exb/librtlsdr) is installed in your system. If you build it from source and install it in a custom location say: `/opt/install/librtlsdr` you will have to add `-DRTLSDR_DIR=/opt/install/librtlsdr` to the cmake command line.

If you want to benefit from the direct sampling you will have to compile and install this library else the RTLSDR library is also provided by many Linux distributions. The SDRangel binary releases are compiled with the direct sampling option.

<h2>Interface</h2>

The top and bottom bars of the device window are described [here](../../../sdrgui/device/readme.md)

![RTLSDR input plugin GUI](../../../doc/img/RTLSDR_plugin.png)

<h3>1: Common stream parameters</h3>

![Remote source input stream GUI](../../../doc/img/RemoteInput_plugin_01.png)

<h4>1.1: Frequency</h4>

This is the center frequency of reception in kHz.

<h4>1.2: Start/Stop</h4>

Device start / stop button.

  - Blue triangle icon: device is ready and can be started
  - Green square icon: device is running and can be stopped
  - Magenta (or pink) square icon: an error occurred. In the case the device was accidentally disconnected you may click on the icon, plug back in and start again.

<h4>1.4: Device or Baseband sample rate</h4>

In device sample rate input mode (7) this is the baseband I/Q sample rate in kS/s. This is the device sample rate (8) divided by the decimation factor (9).

In baseband sample rate input mode (7) this is the device I/Q sample rate in kS/s. This is the baseband sample rate (8) multiplied by the decimation factor (9)

<h3>2: Local Oscillator correction</h3>

This is the correction to be applied to the local oscillator in ppm.

<h3>3: Auto correction options</h3>

These buttons control the local DSP auto correction options:

  - **DC**: auto remove DC component
  - **IQ**: auto make I/Q balance. The DC correction must be enabled for this to be effective.

<h3>3a: Antenna bias tee</h3>

Activates or de-activates the antenna bias tee. Works with v3 dongles only it will be simply ignored by others. It actually activates or de-activates GPIO pin 0 that commands bias tee on v3 dongles.

<h3>4: Decimated bandpass center frequency position relative to the RTL-SDR center frequency</h3>

  - **Cen**: the decimation operation takes place around the RTL-SDR center frequency Fs
  - **Inf**: the decimation operation takes place around Fs - Fc.
  - **Sup**: the decimation operation takes place around Fs + Fc.

With SR as the sample rate before decimation Fc is calculated as:

  - if decimation n is 4 or lower:  Fc = SR/2^(log2(n)-1). The device center frequency is on the side of the baseband. You need a RF filter bandwidth at least twice the baseband.
  - if decimation n is 8 or higher: Fc = SR/n. The device center frequency is half the baseband away from the side of the baseband. You need a RF filter bandwidth at least 3 times the baseband.

<h3>5: Transverter mode open dialog</h3>

This button opens a dialog to set the transverter mode frequency translation options. The details about this dialog can be found [here](../../../sdrgui/gui/transverterdialog.md)

For a Nooelec Ham It Up Plus v2 upconverter, frequency-dependent Mode 1-4 calibration curves and import notes are available in [`calibration/README.md`](calibration/README.md). They are applied through the main spectrum calibration dialog; see also `CHARACTERISATION.md` section 22.

<h3>6: Toggle low/high sample rate range</h3>

When button is on the sample rate can vary from 230 kS/s to 300 kS/s
When button is off the sample rate can vary from 950 kS/s to 2400 kS/s

<h3>7: Device sample rate / Baseband sample rate input toggle</h3>

Use this toggle button to switch the sample rate input next (8) between device sample rate and baseband sample rate input. The button shows the current mode:

  - **SR**: device sample rate input mode. The baseband sample rate (1.4) is the device sample rate (8) divided by the decimation factor (9).
  - **BB**: baseband sample rate input mode. The device sample rate (1.4) is the baseband sample rate (8) multiplied by the decimation factor (9).

<h3>8: Sample rate</h3>

This is the device sample rate or baseband sample rate in samples per second (S/s). The control (7) is used to switch between the two input modes.

The limits are adjusted automatically. In baseband input mode the limits are driven by the decimation factor (9). You may need to increase this decimation factor to be able to reach lower values.

Use the wheels to adjust the sample rate. Left click on a digit sets the cursor position at this digit. Right click on a digit sets all digits on the right to zero. This effectively floors value at the digit position. Wheels are moved with the mousewheel while pointing at the wheel or by selecting the wheel with the left mouse click and using the keyboard arrows. Pressing shift simultaneously moves digit by 5 and pressing control moves it by 2.

<h3>9: Decimation factor</h3>

The I/Q stream from the RTLSDR ADC is downsampled by a power of two before being sent to the passband. Possible values are increasing powers of two: 1 (no decimation), 2, 4, 8, 16, 32, 64.

<h3>10: Direct sampling mode</h3>

Use this checkbox to activate the special RTLSDR direct sampling. This can be used to tune to HF frequencies.

<h3>11: Offset tuning</h3>

This controls the offset tuning. Some RF frontends like the obsolete E4000 implement this feature and it can seriously reduce the central DC peak without digital correction. This does not work for the R820T and R820T2 that are very popular on which it will produce no effect. However these RF frontends exhibit a central DC peak much smaller than on the E4000 and can be easily corrected digitally via control (3).

<h3>12: RF bandwidth</h3>

This controls the tuner filter bandwidth and can be varied from 350 kHz to 8 MHz. In practice depending on the value this appears to be larger and the filter center is slightly offset above the center frequency. This can still be very useful to eliminate or attenuate large signals outside the device to host I/Q stream passband.

<h3>13: RF gain</h3>

On R820T/R828D tuners the slider is a **linear-dB reference gain control**: position 0.00..99.60 dB covers the 0..99.6 dB reference span in 0.01 dB steps (slider integer range 0..9960). The total gain is split across LNA index 0..15, MIX index 0..14 and the VGA pin word 0..50 dB according to the selected **Gain distribution** plan (Wide view). The default **Auto** plan uses **equal percentage** for manual gain and all non-ADS-B SAGC profiles (each stage at the same percentage of its own maximum, with the VGA pin word linearized through the inverse reference spline to absorb the fine remainder), and **LNA > MIX > VGA** for the ADS-B clip-guard profile (weak-pulse sensitivity). Open the Gain distribution dropdown to select any other plan explicitly. Each compact stage row has the stage label, a 24x24 rotary knob (same `QDial` style and right-click value popup as the NFM demodulator controls), optional AGC checkbox (LNA/MIX) and readback: index, reference gain in dB and percent of that stage's maximum gain. The knobs replace the old horizontal stage sliders; use the main Gain slider (or WebAPI stage fields) for combined trim. The slider readout is the summed nominal reference gain of the live stages in dB. The R820T LNA/MIX tables are nominal single-point measurements, not calibrated per device or frequency: measured on our R820T at 1090 MHz, LNA index 8→9 changed the real signal level by about 1.1 dB while the reference table says 3.1 dB. Treat the dB readouts as a nominal reference, not exact RF gain. The WebAPI `gain` field keeps the stock 0..496 (0.0..49.6 dB, 0.1 dB) scale and maps it linearly to the 0.00..99.60 dB slider range; the GUI slider itself steps in 0.01 dB through the explicit LNA/MIX/VGA settings.

In register terms the slider sets the LNA and mixer gain indices (manual mode) and drives the RTL2832U IF_AGC_MAN 14-bit word with the R820T VAGC pin selected (R0C[4]=1). When SAGC is on, the main Gain slider is locked for RMS-target profiles and remains an override/reseed for profile 5; SAGC uses the same selected gain-distribution plan. Under **Auto**, non-ADS-B profiles use equal percentage (which keeps front-end headroom at lower total gains and lets peak/clip backoff reduce all stages together), while ADS-B keeps LNA-first, where the front end runs at maximum and fine AGC/clip-guard backoffs act in the continuous VGA pin word. When the hardware LNA AGC or MIX AGC checkbox is enabled, that stage is left to the tuner's hardware AGC and SAGC still drives only the stages it owns. The slider position is derived from the live LNA/MIX indices read back from the chip and the VGA word, so it reflects stages settled by an AGC as well as manual settings. SAGC also re-reads the chip LNA/MIX mode bits and manual indices periodically and immediately after any hardware-AGC mode switch, so stale low manual stages cannot persist when a hardware AGC hands a stage back.

<h3>14: DAGC and hardware AGC</h3>

The **DAGC** checkbox in the Gain row controls the RTL2832U digital AGC (page 0 0x19 bit 5 via `rtlsdr_set_agc_mode()`), a post-ADC digital gain stage with up to +18 dB boost. It does not drive or alter the VGA input. The separate **LNA AGC** (R05[4]=0) and **MIX AGC** (R07[4]=1) checkboxes in Wide view control the tuner's two hardware AGC loops; they are independent of DAGC and SAGC. Their internal update rate is set by the R820T **AGC clock** (R16[2] plus R26[5:4], Wide view, write-only): 1 kHz, 250 Hz or 60 Hz (the librtlsdr default). The clock affects only the tuner's built-in LNA/MIX AGC loops, not SAGC or DAGC. When LNA AGC has been off for a time its internal loop state can decay; switching it on then starts at low gain and takes time to catch up, which can cause a temporary signal dropout. SAGC may compensate through the VGA pin if it is active; matching the manual LNA operating point or using a faster AGC clock can reduce the handover gap.

<h2>Wide view</h2>

A small **W** toggle at the end of the replay row shows or hides the Wide controls in the same window. Normal view shows the standard controls with DAGC in the Gain row; Wide adds, below the stock controls:

- Level readout of the device samples (peak, RMS in dBFS, clip percentage): live and 10 s worst-window values in the table; the report also exposes the 500 ms window values used by the AGC and gain probe.
- **RF filter bypass**: R26[7:6] RFMUX checkbox. It follows the original R820T driver band table when tuning: tracking filter in circuit below 310 MHz (RFMUX 00, polymux 02), bypassed at 310–587 MHz (RFMUX 01, polymux 01) and at 588 MHz and above (RFMUX 01, polymux 00). The switch is automatically set to that effective state so it is visible; toggling it overrides the current setting (checked = bypass, unchecked = filter in path) and writes only bit 6 so the driver's band/polymux and PLL clock bits are preserved. The plugin does not overwrite the driver's tracking-filter choice during a retune; the driver applies the table to the LO frequency and handles RTL-SDR Blog V4 HF bypass itself. At 1090 MHz the filter in circuit costs about 8 dB average and 17 dB on pulse peaks, so the band default bypass must stay on there.
- **SAGC** (software AGC) checkbox and readout: the loop measures sample RMS and clipping and maps its floating-point total gain in dB onto the selected **Gain distribution** plan (Auto: equal percentage for normal profiles, LNA-first for ADS-B). The **ADS-B clip guard** profile reacts only to block clipping or near-full-scale peaks (see SAGC profile). Stages whose hardware AGC checkbox is on are left to that AGC. The SAGC output is a **floating-point reference gain in dB**, not a 14-bit word: the loop keeps that float in dB, maps it onto the chosen plan, and writes the RTL2832U IF_AGC_MAN value (page 1 0x0C/0x0D) that drives the R820T VAGC pin. The output is always computed and shown in dB (two decimals); switching SAGC on seeds from the current exact stages (no gain jump), switching it off freezes the last applied LNA/MIX/VGA values as the manual setting. Selecting SAGC turns DAGC off first.
- **SW AGC target**: adjustable RMS target in dBFS (-60.0..0.0, default -10.0 dBFS) in 0.1 dB steps. The slider moves coarsely and the adjacent spin box accepts exact tenths (for example -11.7 dBFS to match the measured DAGC setpoint). The WebAPI `swAgcTarget` field remains whole dB and updates the tenths value to that whole dB.
- **SAGC profile**: loop-constants dropdown. FM broadcast (60 ms average, 400 ms attack, 550 ms release), NFM (80/350/650 ms), AM broadcast (1 s average, 600 ms attack, 1100 ms release), Ham SSB (100 ms average, 300 ms attack, 700 ms release), DAGC match (50 ms average, 400 ms attack, 500 ms release), ADS-B clip guard, and **Custom...**. The **Editor...** button opens the custom SAGC profile dialog: select the RMS target loop or the peak/clip guard loop and edit its averaging, attack/release, deadband, max step, clip backoff/threshold, guard peak/target, holdoff, peak release, rise rate and rise gain; it includes built-in presets to copy, load/save to a text file, and Apply selects the Custom profile. The profile is stored as the WebAPI `swAgcCustom` parameter string. Deadband is 0.05 dB (0.1 dB for AM) so tenths-of-a-dB target changes move the loop; changes are capped at 0.8 dB per 20 ms control step (clip backoff 0.7 dB), because the queued register write and asynchronous sample path lags by about 100-150 ms. The measured DAGC setpoint is about -11.7 dBFS, so set the target to -11.7 dBFS for closest match. **ADS-B clip guard** ignores the RMS target (pulse RMS is low even for strong aircraft) and regulates peak headroom: it starts at the current gain (no gain jump); when any sample in the 20 ms SAGC step clips or a step peak reaches -1 dBFS (clipped sample count aggregated over all blocks in the step, not just the last block) it drops the VGA word by the reference equivalent of 2 dB and holds off ~0.16 s for the register write to settle, still reacting to clipping during that holdoff. Otherwise it crawls upward at 20 dB per 15 s (~1.33 dB/s) while the recent peak is below -6.5 dBFS, with a slow ~0.2 dB/s peak release so the backed-off headroom is held through short gaps and it does not climb straight back into clipping. Because the VGA step is continuous and no LNA/MIX stage crosses during backoff, the commanded backoff is not cancelled by an inaccurate front-end table. The **main Gain slider remains enabled while profile 5 is active** and acts as a controlled SAGC gain override/reseed: moving it jumps the SAGC gain to that ladder position, writes only stages not owned by a hardware AGC (so hardware AGC stages stay in control), clears the clip-guard peak tracker, and lets the loop track from the new gain. The WebAPI `gain` field uses the same path. Tested restart behavior: turning SAGC off/on alone, re-selecting the profile, or Stop/Start keeps/resets the gain (SAGC off/on keeps the current stages; Stop/Start starts low, word 0). Turning SAGC off, setting a manual VGA/gain value, and turning SAGC on again also works.
- **Gain distribution**: dropdown selecting how SAGC / manual total gain is split across LNA, MIX and VGA: Auto (ADS-B LNA-first; otherwise equal percentage), Equal percentage, Equal dB share, Equal step index, Front-end cap 75/50/25 %, and all six stage-priority orders: LNA > MIX > VGA (max sensitivity), LNA > VGA > MIX, MIX > LNA > VGA, MIX > VGA > LNA, VGA > LNA > MIX, VGA > MIX > LNA (max front-end headroom). The plan changes only the LNA/MIX/VGA split; total target gain, SAGC target and loop profile are unchanged. Hardware AGC stages still override any stage they own. WebAPI key: `gainDistribution` (0..12). With SAGC on the main Gain slider is locked for RMS-target profiles and remains an override/reseed for ADS-B clip guard. Keep the VGA word in its sloped range (off the -8192/+8191 plateaus) for RMS-target profiles; a pegged VGA word is not a damage condition. Full stage/rail explanation is in [CHARACTERISATION.md §12](CHARACTERISATION.md#12-gain-distribution-advice-main-gain-slider-vga-and-sagc).
- **R82xx/RTL2832U fields**: compact one-line LNA/MIX/VGA rows with rotary knobs (replacing the old horizontal stage sliders), LNA/MIX AGC checkboxes and readbacks, actual IF filter bandwidth (decoded from R0A/R0B after the driver quantises the RF bandwidth request), IF FIR profile (RTL2832U 32-tap page 1 0x1C..0x2F: Default DAB/FM, Wide flat 2.4 MS/s or Custom, with the sum of the 16 half-taps read back from the chip: 2119 default, 2048 wide flat). The **Editor...** button opens the IF FIR editor: edit the 16 signed half-taps within the chip limits (outer taps 0..7: -128..127, inner taps 8..15: -2048..2047), see the live magnitude response in dB re 4096 with -3 dB/-40 dB cutoff readouts, design a normalized 32-tap windowed-sinc low-pass (Blackman/Hamming/Hann/Rectangular) or normalize the current taps to DC sum 2048, load/save a 16-value CSV/text file, read the current chip taps, and write the result as the persisted Custom profile. The chip mirrors the 16 half-taps into 32 taps at 28.8 MHz. LNA/MIX detector thresholds, the internal AGC clock selector (R26[5:4] with R16[2]: 1 kHz, 250 Hz or 60 Hz, write-only), and a Nominal gain row that sums the live LNA + MIX + active VGA stage gains in dB from the nominal reference tables (pin-word curve in VGA pin mode, code table in VGA code mode; prefixed with `~` when a hardware AGC owns a stage whose gain has not been measured). Actual RF gain can differ from this nominal sum by several dB. When LNA AGC or MIX AGC is on, a small **T** button appears on the Nominal gain line: clicking it runs the AGC gain test which briefly switches the stage(s) to manual and back and computes the AGC gain so the nominal readout includes it without `~`; the deduced dB and range percentage are also shown on the AGC stage row. With SAGC on it measures the VAGC word difference while SAGC holds the level; with SAGC off (and DAGC off) it temporarily uses the VAGC pin to hold the output at a fixed reference RMS level, re-levels to that same level for each AGC phase, and measures the reference VGA word difference, so the starting gain-slider position does not bias the result. Every phase waits for fresh 500 ms windows before being accepted; with SAGC on it averages four windows because the loop normally dithers the VAGC word on a noisy station. The LNA/MIX/VGA rows show index, reference dB and percentage of each stage's control range. Each control writes only its own register bits, verifies the write by readback (rolling back to the previous value on failure) and shows the value read back from the chip. Detector thresholds are kept within 4 bits and ordered high > low so the chip AGC loops have hysteresis.

The window width is resizable so the sliders get room; height fits the visible controls and does not change while dragging the width.

<h2>Build dependency</h2>

The register controls and SAGC use raw R820T/R828D and RTL2832U register access exported by librtlsdr: `rtlsdr_r82xx_read_block`, `rtlsdr_r82xx_write_reg_forced`, `rtlsdr_r82xx_write_reg` (masked writes for R16/R25/R26 and the field helpers), `rtlsdr_rtl2832_read_reg` and `rtlsdr_rtl2832_write_reg`. These symbols are resolved at runtime, so the plugin still builds and runs against a stock librtlsdr. With stock librtlsdr the stock Gain slider and legacy AGC controls fall back to the standard `rtlsdr_set_tuner_gain` / `rtlsdr_set_tuner_gain_mode` API; the added register controls and SAGC are disabled in Wide view with a notice that raw register access is unavailable. Full functionality needs a librtlsdr that provides the exports (rtlsdrblog/rtl-sdr-blog PR #93). Raw register access is also only used for the R820T/R828D tuners; other tuner types continue to use the stock tuner gain API even when the exports are present.
