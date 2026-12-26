#include "fuel_trim.h"
#include "obd_protocol.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static bool approx(float a, float b, float eps = 0.05f) {
    return fabsf(a - b) <= eps;
}

static void testObdFrameBuildAndParse() {
    // 11-bit direct PCM request (Dodge Journey 3.6 ERB: 0x7E0 -> 0x7E8)
    obd::CanFrame reqPcm = obd::buildPcmMode01Request(obd::PID_STFT_B1);
    assert(reqPcm.id == 0x7E0UL);
    assert(!reqPcm.extended);
    assert(reqPcm.dlc == 8);
    assert(reqPcm.data[0] == 0x02 && reqPcm.data[1] == 0x01 && reqPcm.data[2] == 0x06);

    // 11-bit functional request & 29-bit request
    obd::CanFrame req11 = obd::buildMode01Request(obd::PID_MAP, false);
    assert(req11.id == 0x7DFUL && !req11.extended);
    obd::CanFrame req29 = obd::buildMode01Request(obd::PID_MAP, true);
    assert(req29.id == 0x18DB33F1UL && req29.extended);

    // STFT B1 = +10.16% (A = 141) from PCM 0x7E8
    obd::CanFrame rx{};
    rx.id = 0x7E8UL; rx.extended = false; rx.dlc = 8;
    rx.data[0] = 0x03; rx.data[1] = 0x41; rx.data[2] = obd::PID_STFT_B1; rx.data[3] = 141;
    obd::DecodedPid dec{};
    assert(obd::parseMode01Response(rx, obd::PID_STFT_B1, dec));
    assert(dec.valid && dec.ecuId == 0x7E8UL);
    assert(approx(dec.value, 10.156f, 0.02f));

    // LTFT B2 = -10.16% (A = 115)
    rx.data[2] = obd::PID_LTFT_B2; rx.data[3] = 115;
    assert(obd::parseMode01Response(rx, obd::PID_LTFT_B2, dec));
    assert(approx(dec.value, -10.156f, 0.02f));

    // Neutral trim A = 128 -> 0.0%
    rx.data[2] = obd::PID_STFT_B2; rx.data[3] = 128;
    assert(obd::parseMode01Response(rx, obd::PID_STFT_B2, dec));
    assert(approx(dec.value, 0.0f, 0.001f));

    // RPM = 2500 -> raw = 10000 = 0x2710
    rx.data[0] = 0x04; rx.data[1] = 0x41; rx.data[2] = obd::PID_RPM;
    rx.data[3] = 0x27; rx.data[4] = 0x10;
    assert(obd::parseMode01Response(rx, obd::PID_RPM, dec));
    assert(approx(dec.value, 2500.0f, 0.1f));

    // MAP = 62 kPa (0.62 bar)
    rx.data[0] = 0x03; rx.data[2] = obd::PID_MAP; rx.data[3] = 62;
    assert(obd::parseMode01Response(rx, obd::PID_MAP, dec));
    assert(approx(dec.value, 62.0f, 0.01f));

    // Narrowband O2 B1S1 (PID 0x14): A=172 -> 0.86V, B=128 -> 0%
    rx.data[0] = 0x04; rx.data[2] = obd::PID_O2_B1S1; rx.data[3] = 172; rx.data[4] = 128;
    assert(obd::parseMode01Response(rx, obd::PID_O2_B1S1, dec));
    assert(approx(dec.value, 0.86f, 0.005f));

    // Narrowband O2 B2S1 (PID 0x18): A=90 -> 0.45V
    rx.data[0] = 0x04; rx.data[2] = obd::PID_O2_B2S1; rx.data[3] = 90; rx.data[4] = 0xFF;
    assert(obd::parseMode01Response(rx, obd::PID_O2_B2S1, dec));
    assert(approx(dec.value, 0.45f, 0.005f));

    // Fuel system status (PID 0x03): Bank1 = Closed(2), Bank2 = Closed(2)
    rx.data[0] = 0x04; rx.data[2] = obd::PID_FUEL_SYS_STATUS; rx.data[3] = 2; rx.data[4] = 2;
    assert(obd::parseMode01Response(rx, obd::PID_FUEL_SYS_STATUS, dec));
    assert(dec.value == 2.0f && dec.auxValue == 2.0f);

    // Coolant 90C -> A = 130
    rx.data[0] = 0x03; rx.data[2] = obd::PID_COOLANT_TEMP; rx.data[3] = 130;
    assert(obd::parseMode01Response(rx, obd::PID_COOLANT_TEMP, dec));
    assert(approx(dec.value, 90.0f, 0.01f));

    // 29-bit valid ECU response
    obd::CanFrame rx29{};
    rx29.id = 0x18DAF110UL; rx29.extended = true; rx29.dlc = 8;
    rx29.data[0] = 0x03; rx29.data[1] = 0x41; rx29.data[2] = obd::PID_SPEED; rx29.data[3] = 110;
    assert(obd::parseMode01Response(rx29, obd::PID_SPEED, dec));
    assert(approx(dec.value, 110.0f, 0.01f));

    // Reject non-OBD CAN ID & negative response (0x7F) & wrong PID & multi-frame PCI
    rx.id = 0x123UL;
    assert(!obd::parseMode01Response(rx, obd::PID_COOLANT_TEMP, dec));
    rx.id = 0x7E8UL; rx.data[1] = 0x7F;
    assert(!obd::parseMode01Response(rx, obd::PID_COOLANT_TEMP, dec));
    rx.data[1] = 0x41; rx.data[0] = 0x10; // First Frame PCI, not Single Frame
    assert(!obd::parseMode01Response(rx, obd::PID_COOLANT_TEMP, dec));
}

static void testSupportedPidBitmask() {
    // Bitmask with PID 0x03, 0x06, 0x07, 0x08, 0x09, 0x0B, 0x0C, 0x14, 0x18, 0x20 enabled
    uint32_t m00 = (1UL << (32 - 0x03)) |
                   (1UL << (32 - 0x06)) |
                   (1UL << (32 - 0x07)) |
                   (1UL << (32 - 0x08)) |
                   (1UL << (32 - 0x09)) |
                   (1UL << (32 - 0x0B)) |
                   (1UL << (32 - 0x0C)) |
                   (1UL << (32 - 0x14)) |
                   (1UL << (32 - 0x18)) |
                   (1UL << (32 - 0x20));
    uint32_t m20 = (1UL << (32 - 0x04)); // 0x24
    uint32_t m40 = 0;

    assert(obd::isPidSupported(m00, m20, m40, obd::PID_STFT_B1));
    assert(obd::isPidSupported(m00, m20, m40, obd::PID_LTFT_B2));
    assert(obd::isPidSupported(m00, m20, m40, obd::PID_O2_B1S1));
    assert(obd::isPidSupported(m00, m20, m40, obd::PID_O2_B2S1));
    assert(!obd::isPidSupported(m00, m20, m40, obd::PID_MAF));
    assert(obd::isPidSupported(m00, m20, m40, obd::PID_O2_WR_B1S1_V));
    assert(!obd::isPidSupported(m00, m20, m40, obd::PID_CMD_EQUIV_RATIO));
}

static void testFuelTrimClassification36Erb() {
    fuel::TelemetryData d{};
    d.ecuConnected  = true;
    d.hasStft1      = true; d.hasLtft1 = true;
    d.hasStft2      = true; d.hasLtft2 = true;
    d.hasFuelStatus = true;
    d.fuelStatus1   = obd::FUEL_SYS_CLOSED_LOOP;
    d.fuelStatus2   = obd::FUEL_SYS_CLOSED_LOOP;

    // 1) Stoichiometric OK on both banks
    d.stft1 = 1.5f; d.ltft1 = 0.5f;
    d.stft2 = -1.0f; d.ltft2 = 2.0f;
    auto m = fuel::classifyMixture(d, 5.0f, 10.0f);
    assert(m.state == fuel::MIX_STOICH);
    assert(!m.bankImbalance);

    // 2) Strongly LEAN on Bank 2 (+14% -> UBOGO!) even while Bank 1 is +3% -> picks worst bank & flags imbalance!
    d.stft1 = 2.0f; d.ltft1 = 1.0f;   // Total1 = +3%
    d.stft2 = 8.0f; d.ltft2 = 6.0f;   // Total2 = +14%
    m = fuel::classifyMixture(d, 5.0f, 10.0f);
    assert(m.state == fuel::MIX_LEAN_STRONG);
    assert(m.activeBank == 2);
    assert(approx(m.effectiveTrimPct, 14.0f));
    assert(m.bankImbalance);
    assert(approx(m.bankDiffPct, -11.0f));

    // 3) Strongly RICH (-12% -> BOGATO!)
    d.stft1 = -7.0f; d.ltft1 = -5.0f;
    d.stft2 = -6.0f; d.ltft2 = -5.0f;
    m = fuel::classifyMixture(d, 5.0f, 10.0f);
    assert(m.state == fuel::MIX_RICH_STRONG);
    assert(!m.bankImbalance);

    // 4) Open Loop WOT (MAP 95 kPa) with healthy rich narrowband O2 (0.86V / 0.84V)
    d.fuelStatus1 = obd::FUEL_SYS_OPEN_LOOP_LOAD;
    d.fuelStatus2 = obd::FUEL_SYS_OPEN_LOOP_LOAD;
    d.hasMap      = true; d.mapKpa = 95.0f;
    d.hasO2B1S1   = true; d.o2B1S1V = 0.86f;
    d.hasO2B2S1   = true; d.o2B2S1V = 0.84f;
    m = fuel::classifyMixture(d, 5.0f, 10.0f);
    assert(m.state == fuel::MIX_RICH_SLIGHT);
    assert(m.usingO2OpenLoop);

    // 5) Open Loop WOT (MAP 95 kPa) with DANGEROUS LEAN O2 on Bank 2 (0.42V) -> RED LEAN ALERT!
    d.o2B2S1V = 0.42f;
    m = fuel::classifyMixture(d, 5.0f, 10.0f);
    assert(m.state == fuel::MIX_LEAN_STRONG);
    assert(m.usingO2OpenLoop);

    // 6) DFCO coasting (Open Loop Load, MAP = 22 kPa, Throttle = 10%, O2 = 0.05V) -> must be OPEN_LOOP, NOT lean alarm!
    d.mapKpa = 22.0f;
    d.hasThrottle = true; d.throttlePct = 10.0f;
    d.o2B1S1V = 0.05f; d.o2B2S1V = 0.04f;
    m = fuel::classifyMixture(d, 5.0f, 10.0f);
    assert(m.state == fuel::MIX_OPEN_LOOP);
}

static void testHeatmapAndCsvAndSecurity() {
    fuel::SessionStats stats;
    fuel::TelemetryData d{};
    d.ecuConnected  = true;
    d.fuelMode      = fuel::FUEL_LPG;
    d.hasStft1      = true; d.hasLtft1 = true;
    d.hasStft2      = true; d.hasLtft2 = true;
    d.hasRpm        = true; d.rpm = 2200.0f; // bin 2 (1800-2600)
    d.hasMap        = true; d.mapKpa = 65.0f; // bin 3 (0.60-0.75 bar)
    d.hasFuelStatus = true; d.fuelStatus1 = obd::FUEL_SYS_CLOSED_LOOP;
    d.stft1 = 6.0f; d.ltft1 = 4.0f; // +10%
    d.stft2 = 8.0f; d.ltft2 = 4.0f; // +12%

    auto m = fuel::classifyMixture(d, 5.0f, 10.0f);
    stats.addSample(d, m);
    assert(stats.lpgMap[2][3].samplesB1 == 1);
    assert(approx(stats.lpgMap[2][3].avgB1(), 10.0f));
    assert(approx(stats.lpgMap[2][3].avgB2(), 12.0f));
    assert(stats.pbMap[2][3].samplesB1 == 0);

    // CSV formatting
    char row[320];
    size_t n = fuel::formatCsvRow(row, sizeof(row), d, m, 1500, "2026-12-26T18:30:00Z");
    assert(n > 30);
    assert(strstr(row, "1500,2026-12-26T18:30:00Z,LPG,2200,65,0.65,") != nullptr);
    assert(strstr(row, "6.00,4.00,10.00,8.00,4.00,12.00,-2.00") != nullptr);
    assert(strstr(row, "B_UBOGO") != nullptr);

    // Filename sanitization (prevent path traversal)
    char clean[65];
    assert(fuel::sanitizeLogFilename("jazda_20261226_183000.csv", clean, sizeof(clean)));
    assert(strcmp(clean, "jazda_20261226_183000.csv") == 0);
    assert(!fuel::sanitizeLogFilename("../secret.csv", clean, sizeof(clean)));
    assert(!fuel::sanitizeLogFilename("/etc/passwd.csv", clean, sizeof(clean)));
    assert(!fuel::sanitizeLogFilename("foo/bar.csv", clean, sizeof(clean)));
    assert(!fuel::sanitizeLogFilename("jazda.txt", clean, sizeof(clean)));
    assert(!fuel::sanitizeLogFilename(".hidden.csv", clean, sizeof(clean)));

    // Constant-time compare & Cookie parser
    assert(fuel::constantTimeEquals("abc123", "abc123"));
    assert(!fuel::constantTimeEquals("abc123", "abc124"));
    assert(!fuel::constantTimeEquals("abc", "abcd"));

    char tok[48];
    assert(fuel::extractCookieValue("theme=dark; ft_sid=deadbeef0123; lang=pl", "ft_sid", tok, sizeof(tok)));
    assert(strcmp(tok, "deadbeef0123") == 0);
    assert(!fuel::extractCookieValue("theme=dark; other=1", "ft_sid", tok, sizeof(tok)));
}

int main() {
    testObdFrameBuildAndParse();
    testSupportedPidBitmask();
    testFuelTrimClassification36Erb();
    testHeatmapAndCsvAndSecurity();
    printf("ALL CORE TESTS PASSED!\n");
    return 0;
}
