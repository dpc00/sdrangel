#ifndef RTLSDRFIELDS_H
#define RTLSDRFIELDS_H

#include <QMap>
#include <QString>
#include <QStringList>
#include <QtGlobal>

// RTL2832U analog and digital AGC fields, from the RTL2832U datasheet Rev 1.4 (8.1 Automatic
// Gain Control, Table 2 AAGC Register Table; 9.7 Digital Automatic Gain Control). One entry is
// one control: demodulator page, register, bit position, width, signedness and datasheet range
// and default. Every one of these is readable back from the chip.
struct Rtl2832AgcField
{
    const char *key;
    const char *label;
    const char *tip;
    quint8 page;
    quint16 reg;
    quint8 shift;
    quint8 width;
    bool isSigned;
    int minVal;
    int maxVal;
    int defVal;
    bool apiOnly;   //!< true: settable through the API/settings string but no GUI row
};

static const Rtl2832AgcField kRtl2832AgcFields[] =
{
    // page 0, 0x0E: polarity of the AGC sigma-delta outputs
    {"polar_rf_agc", "RF AGC invert", "RTL2832U page 0 0x0E[1]: invert the AGC_RF sigma-delta pin (0 normal, 1 inverted).", 0, 0x0E, 1, 1, false, 0, 1, 0, true},
    {"polar_if_agc", "IF AGC invert", "RTL2832U page 0 0x0E[0]: invert the AGC_IF sigma-delta pin (0 normal, 1 inverted).", 0, 0x0E, 0, 1, false, 0, 1, 0, true},
    // page 1, 0x04: loop enables, hold, loop_gain2<3:0>
    {"loop_gain2_lo", "Loop gain 2 (lo)", "RTL2832U page 1 0x04[4:1]: AAGC lock loop gain bits 3:0 (loop_gain2<3:0>, recommended total 20).", 1, 0x04, 1, 4, false, 0, 15, 0, true},
    {"aagc_hold", "AGC hold", "RTL2832U page 1 0x04[5]: hold the AAGC value (opens the AGC loop).", 1, 0x04, 5, 1, false, 0, 1, 0, true},
    {"en_rf_agc", "RF AGC loop", "RTL2832U page 1 0x04[6]: enable the RF AGC loop (1 enabled, 0 disabled).", 1, 0x04, 6, 1, false, 0, 1, 1, true},
    {"en_if_agc", "IF AGC loop", "RTL2832U page 1 0x04[7]: enable the IF AGC loop (1 enabled, 0 disabled). Its IF_AGC pin is the tuner VAGC input.", 1, 0x04, 7, 1, false, 0, 1, 1, true},
    // page 1, 0x05: loop_gain2<4>
    {"loop_gain2_hi", "Loop gain 2 (bit4)", "RTL2832U page 1 0x05[7]: AAGC lock loop gain bit 4 (loop_gain2<4>).", 1, 0x05, 7, 1, false, 0, 1, 1, true},
    // page 1, 0xC7: loop_gain1 (unlock gain)
    {"loop_gain1", "Loop gain 1", "RTL2832U page 1 0xC7[5:1]: AAGC loop gain used while unlocked.", 1, 0xC7, 1, 5, false, 0, 31, 12, true},
    // page 1, 0xC8: loop_gain3 (interference gain)
    {"loop_gain3", "Loop gain 3", "RTL2832U page 1 0xC8[4:0]: AAGC loop gain used with existing interference.", 1, 0xC8, 0, 5, false, 0, 31, 26, true},
    // take-over points
    {"vtop1", "Take-over 1", "RTL2832U page 1 0x06[5:0]: take-over point 1, where the RF VGA starts to give up gain. 0 = RF gain always max, 63 = RF gain never delayed.", 1, 0x06, 0, 6, false, 0, 63, 16, true},
    {"vtop2", "Take-over 2", "RTL2832U page 1 0xC9[5:0]: take-over point 2.", 1, 0xC9, 0, 6, false, 0, 63, 48, true},
    {"vtop3", "Take-over 3", "RTL2832U page 1 0xCA[5:0]: take-over point 3.", 1, 0xCA, 0, 6, false, 0, 63, 40, true},
    // degrade ratios
    {"krf1", "RF degrade 1", "RTL2832U page 1 0xCB[7:0]: RF/IF AGC gain degrade ratio 1 (u(8,4f)).", 1, 0xCB, 0, 8, false, 0, 255, 2, true},
    {"krf2", "RF degrade 2", "RTL2832U page 1 0x07[7:0]: RF/IF AGC gain degrade ratio 2 (u(8,4f)).", 1, 0x07, 0, 8, false, 0, 255, 15, true},
    {"krf3", "RF degrade 3", "RTL2832U page 1 0xCD[7:0]: RF/IF AGC gain degrade ratio 3 (u(8,4f)).", 1, 0xCD, 0, 8, false, 0, 255, 32, true},
    {"krf4", "RF degrade 4", "RTL2832U page 1 0xCE[7:0]: RF/IF AGC gain degrade ratio 4 (u(8,4f)).", 1, 0xCE, 0, 8, false, 0, 255, 48, true},
    // output limits, signed 8-bit two's complement
    {"if_agc_min", "IF AGC min", "RTL2832U page 1 0x08[7:0]: minimum IF AGC output voltage, signed (-128..127; -128 = 0%, 127 = 100%).", 1, 0x08, 0, 8, true, -128, 127, -128, true},
    {"if_agc_max", "IF AGC max", "RTL2832U page 1 0x09[7:0]: maximum IF AGC output voltage, signed (-128..127).", 1, 0x09, 0, 8, true, -128, 127, 127, true},
    {"rf_agc_min", "RF AGC min", "RTL2832U page 1 0x0A[7:0]: minimum RF AGC output voltage, signed (-128..127).", 1, 0x0A, 0, 8, true, -128, 127, -128, true},
    {"rf_agc_max", "RF AGC max", "RTL2832U page 1 0x0B[7:0]: maximum RF AGC output voltage, signed (-128..127).", 1, 0x0B, 0, 8, true, -128, 127, 127, true},
    // Digital AGC enable
    {"en_dagc", "Digital AGC", "RTL2832U page 1 0x11[0]: digital AGC enable (en_dagc, datasheet default 1). Bench: sweeping 0/1 produced no observable change in dagc_val readback or SDR RMS/peak in the initial 94.7 MHz setup; the Gain-row DAGC box drives p0 0x19[5].", 1, 0x11, 0, 1, false, 0, 1, 1, true},
    // Page 0 0x17 and 0x18: the actual DAGC gain/target controls documented by the
    // old-dab/Realtek register notes. Bench (2027-01-01): with DAGC on, p0 0x17 moves the
    // regulated output level (0x10 -> -12.5 dBFS, 0x13 -> -11.7 dBFS, 0x20 -> -9.3 dBFS,
    // 0x40 -> -6.2 dBFS, 0x80 -> -3.1 dBFS at 94.7 MHz FM); with DAGC off, p0 0x18 is the
    // static ADC gain (2->4->8 changes RMS by ~6 dB per doubling), default 0x10.
    {"dagc_gain_on", "DAGC target (on)", "RTL2832U page 0 0x17[7:0]: DAGC target/ADC gain while DAGC is enabled (Realtek dagc_target). Plugin default is 0x13 (19), matching the old -11.7 dBFS point and SAGC FM; lower it toward 0x04 for clip-free pulsed ADS-B.", 0, 0x17, 0, 8, false, 0, 255, 0x13, true},
    {"dagc_gain_off", "DVGA gain (DAGC off)", "RTL2832U page 0 0x18[6:0]: manual DVGA gain code while DAGC is off (Realtek dagc_gain_set; linear voltage gain = code / 16: 16 = 0 dB, 127 = +17.99 dB, 1 = -24.08 dB, default 0x10). Driven by the four-stage gain ladder and SAGC; also manually settable.", 0, 0x18, 0, 7, false, 0, 127, 0x10, true},
    {"dagc_speed", "DAGC speed", "RTL2832U page 0 0x19[4:3]: DAGC loop gain/speed: 0 = 2^-10 (slowest, default), 1 = 2^-9, 2 = 2^-8, 3 = 2^-7 (fastest).", 0, 0x19, 3, 2, false, 0, 3, 0, true},
    // Undocumented DAGC target (Linux rtl2832 DVBT_DAGC_TRG_VAL, default 0x39): bench-verified
    // RW and strongly moves dagc_val readback. Stage while DAGC is off; apply by enabling DAGC.
    {"dagc_trg_val", "DVBT_DAGC_TRG_VAL", "RTL2832U page 1 0x12[7:0]: undocumented DVBT_DAGC_TRG_VAL (default 0x39, 0x5a in some tuner setups). Bench-verified RW; sweeping 0..255 moves dagc_val readback (0->0, 64->~25..29, 128->~45..52, 255->~231..247). Stage while DAGC is off before enabling it.", 1, 0x12, 0, 8, false, 0, 255, 0x39, true},
    // Undocumented 9-bit DVBT_AGC_TARG_VAL_0/8_1 (page 1 0x02[0] + 0x03[7:0], Realtek init sets
    // 0x02=0, 0x03=0x40 for R820T). Bench notes: writing 0x02/0x03 while streaming stopped sample
    // delivery for values >= 0x40 and wedged USB; test only with stopped streaming and power-cycle recovery.
    {"agc_targ_val_0", "DVBT_AGC_TARG_VAL_0", "RTL2832U page 1 0x02[0]: DVBT_AGC_TARG_VAL_0 (Realtek RTL2832 driver sets 0 with 0x03=0x40 for R820T). Undocumented; writing page 1 0x02/0x03 while streaming wedged USB on bench hardware - use stopped streaming only.", 1, 0x02, 0, 1, false, 0, 1, 0, true},
    {"agc_targ_val_8_1", "DVBT_AGC_TARG_VAL_8_1", "RTL2832U page 1 0x03[7:0]: DVBT_AGC_TARG_VAL_8_1 (bits 8:1 of the undocumented 9-bit DVBT_AGC_TARG_VAL; Realtek RTL2832 R820T init 0x40). Writing page 1 0x02/0x03 while streaming wedged USB on bench hardware - use stopped streaming only.", 1, 0x03, 0, 8, false, 0, 255, 0x40, true},
    // The datasheet AAGC fields above are apiOnly: the RTL2832U's own AGC loops are disabled and
    // bypassed in this driver stack (SDR mode), so the registers do nothing useful here. They are
    // kept settable through the API/settings string for experiments, but no GUI row presents an
    // inert control. Exploration levers: setting these through the API lets the demodulator
    // register pages be poked without another build. They too have no GUI rows (apiOnly) and are
    // read back into /device/report so experiments can be observed programmatically.
    {"p0_19", "P0 0x19", "RTL2832U page 0 0x19: bit0 stream enable (clear = no samples), bit1 must be 0, bit2 content gate (clear = broken content), bit5 = DAGC control (rtlsdr_set_agc_mode): bench shows closed-loop digital AGC regulating steady FM to ~-11.7 dBFS, not a fixed +18 dB boost, and saturating/clipping pulsed ADS-B.", 0, 0x19, 0, 8, false, 0, 255, 5, true},
    {"p0_08", "P0 0x08", "RTL2832U page 0 0x08: ADC enables (bit6 AD_EN_reg1, bit7 AD_EN_reg); R820T IF-mode value is 0x4d.", 0, 0x08, 0, 8, false, 0, 255, 77, true},
    {"p1_b1", "P1 0xB1", "RTL2832U page 1 0xB1: bit0 en_bbin (zero-IF enable); R820T low-IF uses 0x1a (bit0 clear).", 1, 0xB1, 0, 8, false, 0, 255, 26, true},
    {"if_agc_man", "IF AGC manual", "RTL2832U page 1 0x0C bit 6: DVBT_IF_AGC_MAN - 1 = IF AGC pin driven by the manual 14-bit value instead of the loop.", 1, 0x0C, 6, 1, false, 0, 1, 0, true},
    {"if_agc_man_hi", "IF AGC manual hi", "IF_AGC_MAN_VAL bits 13:8 (page 1 0x0C bits 5:0).", 1, 0x0C, 0, 6, false, 0, 63, 0, true},
    {"if_agc_man_lo", "IF AGC manual lo", "IF_AGC_MAN_VAL bits 7:0 (page 1 0x0D).", 1, 0x0D, 0, 8, false, 0, 255, 0, true},
    {"rf_agc_man", "RF AGC manual", "RTL2832U page 1 0x0E bit 6: DVBT_RF_AGC_MAN.", 1, 0x0E, 6, 1, false, 0, 1, 0, true},
    {"rf_agc_man_hi", "RF AGC manual hi", "RF_AGC_MAN_VAL bits 13:8 (page 1 0x0E bits 5:0).", 1, 0x0E, 0, 6, false, 0, 63, 0, true},
    {"rf_agc_man_lo", "RF AGC manual lo", "RF_AGC_MAN_VAL bits 7:0 (page 1 0x0F).", 1, 0x0F, 0, 8, false, 0, 255, 0, true},
};

static const int kRtl2832AgcFieldCount = (int) (sizeof(kRtl2832AgcFields) / sizeof(kRtl2832AgcFields[0]));

inline QMap<QString, int> parseFieldString(const QString &s)
{
    QMap<QString, int> out;
    const QStringList parts = s.split(QLatin1Char(';'));
    for (int i = 0; i < parts.size(); i++) {
        const QString p = parts.at(i).trimmed();
        const int eq = p.indexOf(QLatin1Char('='));
        if (eq <= 0) continue;
        bool ok = false;
        const int v = p.mid(eq + 1).trimmed().toInt(&ok);
        if (ok) out.insert(p.left(eq).trimmed(), v);
    }
    return out;
}

inline QString fieldStringSet(const QString &s, const QString &key, int value)
{
    QMap<QString, int> m = parseFieldString(s);
    m.insert(key, value);
    QStringList parts;
    for (QMap<QString, int>::const_iterator it = m.constBegin(); it != m.constEnd(); ++it) {
        parts << QStringLiteral("%1=%2").arg(it.key()).arg(it.value());
    }
    return parts.join(QLatin1Char(';'));
}

inline QString fieldStringRemove(const QString &s, const QString &key)
{
    QMap<QString, int> m = parseFieldString(s);
    m.remove(key);
    QStringList parts;
    for (QMap<QString, int>::const_iterator it = m.constBegin(); it != m.constEnd(); ++it) {
        parts << QStringLiteral("%1=%2").arg(it.key()).arg(it.value());
    }
    return parts.join(QLatin1Char(';'));
}

#endif // RTLSDRFIELDS_H
