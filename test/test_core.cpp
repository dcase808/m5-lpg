#include "auto_log.h"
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
    obd::CanFrame reqPcm = obd::buildPcmMode01Request(obd::PID_STFT_B1);
    assert(reqPcm.id == 0x7E0UL && !reqPcm.extended && reqPcm.dlc == 8);
    assert(reqPcm.data[0] == 0x02 && reqPcm.data[1] == 0x01 && reqPcm.data[2] == 0x06);

    obd::CanFrame req11 = obd::buildMode01Request(obd::PID_MAP, false);
    assert(req11.id == 0x7DFUL && !req11.extended);
    obd::CanFrame req29 = obd::buildMode01Request(obd::PID_MAP, true);
    assert(req29.id == 0x18DB33F1UL && req29.extended);

    obd::CanFrame rx{};
    rx.id = 0x7E8UL; rx.extended = false; rx.dlc = 8;
    rx.data[0] = 0x03; rx.data[1] = 0x41; rx.data[2] = obd::PID_STFT_B1; rx.data[3] = 141;
    obd::DecodedPid dec{};
    assert(obd::parseMode01Response(rx, obd::PID_STFT_B1, dec));
    assert(dec.valid && dec.ecuId == 0x7E8UL && approx(dec.value, 10.156f, 0.02f));

    rx.data[2] = obd::PID_LTFT_B2; rx.data[3] = 115;
    assert(obd::parseMode01Response(rx, obd::PID_LTFT_B2, dec));
    assert(approx(dec.value, -10.156f, 0.02f));

    // Timing advance (PID 0x0E): A = 160 -> (160/2) - 64 = +16.0 deg
    rx.data[0] = 0x03; rx.data[2] = obd::PID_TIMING_ADV; rx.data[3] = 160;
    assert(obd::parseMode01Response(rx, obd::PID_TIMING_ADV, dec));
    assert(approx(dec.value, 16.0f, 0.01f));

    // Control module voltage (PID 0x42): 14250 mV = 0x37AA -> 14.25 V
    rx.data[0] = 0x04; rx.data[2] = obd::PID_CTRL_VOLT; rx.data[3] = 0x37; rx.data[4] = 0xAA;
    assert(obd::parseMode01Response(rx, obd::PID_CTRL_VOLT, dec));
    assert(approx(dec.value, 14.25f, 0.005f));

    // Narrowband O2 B1S1 (0x14) & B2S1 (0x18)
    rx.data[0] = 0x04; rx.data[2] = obd::PID_O2_B1S1; rx.data[3] = 172; rx.data[4] = 128;
    assert(obd::parseMode01Response(rx, obd::PID_O2_B1S1, dec));
    assert(approx(dec.value, 0.86f, 0.005f));

    rx.data[0] = 0x04; rx.data[2] = obd::PID_O2_B2S1; rx.data[3] = 90; rx.data[4] = 0xFF;
    assert(obd::parseMode01Response(rx, obd::PID_O2_B2S1, dec));
    assert(approx(dec.value, 0.45f, 0.005f));

    // Reject non-OBD CAN ID & negative response (0x7F)
    rx.id = 0x123UL;
    assert(!obd::parseMode01Response(rx, obd::PID_O2_B2S1, dec));
    rx.id = 0x7E8UL; rx.data[1] = 0x7F;
    assert(!obd::parseMode01Response(rx, obd::PID_O2_B2S1, dec));
}

static void testIsoTpAndDtcDecoding() {
    // Flow control builder for 11-bit and 29-bit
    obd::CanFrame fc11 = obd::buildFlowControl(0x7E8UL, false);
    assert(fc11.id == 0x7E0UL && !fc11.extended && fc11.data[0] == 0x30);
    obd::CanFrame fc29 = obd::buildFlowControl(0x18DAF110UL, true);
    assert(fc29.id == 0x18DA10F1UL && fc29.extended && fc29.data[0] == 0x30);

    // Single-frame Mode 03 response with 2 DTCs: P0171 (01 71) and P0174 (01 74)
    obd::IsoTpReassembler iso;
    iso.reset(0x7E8UL);
    obd::CanFrame sf{};
    sf.id = 0x7E8UL; sf.extended = false; sf.dlc = 8;
    sf.data[0] = 0x06; sf.data[1] = 0x43; sf.data[2] = 0x02;
    sf.data[3] = 0x01; sf.data[4] = 0x71;
    sf.data[5] = 0x01; sf.data[6] = 0x74;
    assert(iso.feed(sf) == obd::ISOTP_COMPLETE);
    obd::DtcCode codes[8];
    size_t n = obd::parseDtcPayload(iso.payload(), iso.length(), 0x43, codes, 8);
    assert(n == 2);
    assert(strcmp(codes[0].code, "P0171") == 0);
    assert(strcmp(codes[1].code, "P0174") == 0);
    assert(strstr(obd::dtcDescriptionPl("P0174"), "Bank 2") != nullptr);

    // Multi-frame Mode 03 response with 4 DTCs (total len = 2 + 8 = 10 bytes):
    // FF: [10 0A 43 04 01 71 01 74]  (6 payload bytes)
    // CF1:[21 03 04 C1 00 55 55 55]  (4 remaining bytes: P0304 + U0100)
    iso.reset(0x7E8UL);
    obd::CanFrame ff{};
    ff.id = 0x7E8UL; ff.extended = false; ff.dlc = 8;
    ff.data[0] = 0x10; ff.data[1] = 0x0A;
    ff.data[2] = 0x43; ff.data[3] = 0x04;
    ff.data[4] = 0x01; ff.data[5] = 0x71;
    ff.data[6] = 0x01; ff.data[7] = 0x74;
    assert(iso.feed(ff) == obd::ISOTP_NEED_FC);

    obd::CanFrame cf{};
    cf.id = 0x7E8UL; cf.extended = false; cf.dlc = 8;
    cf.data[0] = 0x21;
    cf.data[1] = 0x03; cf.data[2] = 0x04; // P0304
    cf.data[3] = 0xC1; cf.data[4] = 0x00; // U0100 (bits 11 -> U, 00 -> 0, 1, 0, 0)
    assert(iso.feed(cf) == obd::ISOTP_COMPLETE);

    n = obd::parseDtcPayload(iso.payload(), iso.length(), 0x43, codes, 8);
    assert(n == 4);
    assert(strcmp(codes[0].code, "P0171") == 0);
    assert(strcmp(codes[1].code, "P0174") == 0);
    assert(strcmp(codes[2].code, "P0304") == 0);
    assert(strcmp(codes[3].code, "U0100") == 0);
}

static void testStrictOpenLoopDfcoColdTransientFilters() {
    fuel::SessionStats st;
    fuel::TelemetryData d{};
    d.ecuConnected  = true;
    d.fuelMode      = fuel::FUEL_LPG;
    d.hasStft1      = true; d.hasLtft1 = true;
    d.hasStft2      = true; d.hasLtft2 = true;
    d.hasFuelStatus = true;
    d.fuelStatus1   = obd::FUEL_SYS_CLOSED_LOOP;
    d.fuelStatus2   = obd::FUEL_SYS_CLOSED_LOOP;
    d.hasRpm        = true; d.rpm = 2200.0f;
    d.hasMap        = true; d.mapKpa = 55.0f;
    d.hasThrottle   = true; d.throttlePct = 30.0f;
    d.hasCoolant    = true; d.coolantC = 90.0f;
    d.stft1 = 4.0f; d.ltft1 = 2.0f; // +6%
    d.stft2 = 6.0f; d.ltft2 = 3.0f; // +9%

    auto m = fuel::classifyMixture(d, 5.0f, 10.0f);

    // 1) Clean steady warm Closed Loop sample -> ACCEPTED
    assert(st.addSample(1000, d, m, true, 80) == fuel::FILT_ACCEPTED);
    assert(st.acceptedMapSamples == 1);

    // 2) Cold engine (ECT 68C < 80C) -> REJECTED as COLD
    d.coolantC = 68.0f;
    assert(st.addSample(1500, d, m, true, 80) == fuel::FILT_COLD);
    assert(st.rejCold == 1);
    d.coolantC = 90.0f;

    // 3) Transient spike (+15 kPa in 500 ms = 30 kPa/s > 8 kPa/s) -> REJECTED as TRANSIENT
    d.mapKpa = 70.0f;
    assert(st.addSample(2000, d, m, true, 80) == fuel::FILT_TRANSIENT);
    assert(st.rejTransient == 1);
    // Settled at 70 kPa 500 ms later -> ACCEPTED
    assert(st.addSample(2500, d, m, true, 80) == fuel::FILT_ACCEPTED);
    assert(st.acceptedMapSamples == 2);

    // 4) Open Loop WOT (gas floored, STFT zeroed) -> STRICTLY REJECTED even if stagFilter=false!
    d.fuelStatus1 = obd::FUEL_SYS_OPEN_LOOP_LOAD;
    d.fuelStatus2 = obd::FUEL_SYS_OPEN_LOOP_LOAD;
    d.stft1 = 0.0f; d.stft2 = 0.0f;
    d.mapKpa = 95.0f; d.throttlePct = 92.0f;
    m = fuel::classifyMixture(d, 5.0f, 10.0f);
    assert(st.addSample(3000, d, m, false, 80) == fuel::FILT_OPEN_LOOP);
    assert(st.rejOpenLoop == 1);

    // 5) Right after returning to Closed Loop (+500 ms and +1400 ms) -> REJECTED by 1.5s settle window!
    d.fuelStatus1 = obd::FUEL_SYS_CLOSED_LOOP;
    d.fuelStatus2 = obd::FUEL_SYS_CLOSED_LOOP;
    d.mapKpa = 55.0f; d.throttlePct = 30.0f;
    d.stft1 = 4.0f; d.stft2 = 6.0f;
    m = fuel::classifyMixture(d, 5.0f, 10.0f);
    assert(st.addSample(3500, d, m, true, 80) == fuel::FILT_OL_SETTLE);
    assert(st.addSample(4400, d, m, true, 80) == fuel::FILT_OL_SETTLE);
    assert(st.rejOpenLoop == 3);

    // At +1600 ms after OL (steady MAP/throttle from 4400ms) -> ACCEPTED!
    assert(st.addSample(4600, d, m, true, 80) == fuel::FILT_ACCEPTED);
    assert(st.acceptedMapSamples == 3);

    // 6) Bank 2 Open Loop while Bank 1 Closed Loop -> REJECTED!
    d.fuelStatus2 = obd::FUEL_SYS_OPEN_LOOP_LOAD;
    assert(st.addSample(5000, d, m, true, 80) == fuel::FILT_OPEN_LOOP);
    d.fuelStatus2 = obd::FUEL_SYS_CLOSED_LOOP;

    // 7) WOT zero-STFT failsafe (even if PID 0x03 still says CLOSED!) -> REJECTED!
    d.throttlePct = 88.0f; d.stft1 = 0.0f; d.stft2 = 0.0f;
    assert(st.addSample(7000, d, m, true, 80) == fuel::FILT_OPEN_LOOP);
    d.throttlePct = 30.0f; d.stft1 = 4.0f; d.stft2 = 6.0f;

    // 8) Engine braking / DFCO (hamowanie silnikiem: RPM 1900, MAP 22 kPa) -> REJECTED!
    d.rpm = 1900.0f; d.mapKpa = 22.0f;
    assert(st.addSample(9000, d, m, true, 80) == fuel::FILT_DFCO);
    assert(st.rejDfco == 1);

    // Post-DFCO settle window (+600 ms) -> REJECTED
    d.rpm = 720.0f; d.mapKpa = 34.0f; // Idle!
    assert(st.addSample(9600, d, m, true, 80) == fuel::FILT_OL_SETTLE);
    // Warm steady idle (+1600 ms after DFCO) -> ACCEPTED!
    assert(st.addSample(10600, d, m, true, 80) == fuel::FILT_ACCEPTED);
    assert(st.acceptedMapSamples == 4);

    // Verify dual-bank PB map accumulation works alongside LPG map
    d.fuelMode = fuel::FUEL_PB;
    d.rpm = 2200.0f; d.mapKpa = 55.0f; // nearest grid point: 2000 RPM / 0.6 bar
    d.stft1 = 0.5f; d.ltft1 = 0.5f;    // PB B1 = +1.0%
    d.stft2 = 1.0f; d.ltft2 = 1.5f;    // PB B2 = +2.5%
    // Wait >2.5s so jump from idle MAP doesn't trigger transient check
    assert(st.addSample(14000, d, m, true, 80) == fuel::FILT_ACCEPTED);
    assert(st.pbMap[3][5].samplesB1 == 1 && approx(st.pbMap[3][5].avgB1(), 1.0f));
    assert(st.pbMap[3][5].samplesB2 == 1 && approx(st.pbMap[3][5].avgB2(), 2.5f));
}

static void testCsvAndFilename() {
    fuel::TelemetryData d{};
    d.ecuConnected = true;
    d.fuelMode     = fuel::FUEL_LPG;
    d.hasRpm       = true; d.rpm = 2400.0f;
    d.hasMap       = true; d.mapKpa = 62.0f;
    d.hasStft1     = true; d.stft1 = 5.0f;
    d.hasLtft1     = true; d.ltft1 = 3.0f;
    d.hasTiming    = true; d.timingDeg = 24.5f;
    d.hasCtrlVolt  = true; d.ctrlVoltV = 14.22f;
    d.hasFuelStatus = true; d.fuelStatus1 = obd::FUEL_SYS_CLOSED_LOOP;

    auto m = fuel::classifyMixture(d, 5.0f, 10.0f);
    char row[320];
    size_t n = fuel::formatCsvRow(row, sizeof(row), d, m, 2500, "2026-12-26T19:35:00Z");
    assert(n > 40);
    assert(strstr(row, ",24.5,14.22\n") != nullptr);

    char clean[65];
    assert(fuel::sanitizeLogFilename("jazda_20261226_193500.csv", clean, sizeof(clean)));
    assert(!fuel::sanitizeLogFilename("../evil.csv", clean, sizeof(clean)));
    assert(!fuel::sanitizeLogFilename("jazda.txt", clean, sizeof(clean)));
}

static void testMapGrid() {
    using S = fuel::SessionStats;
    assert(S::rpmToBin(450) == 0 && S::rpmToBin(700) == 0 && S::rpmToBin(750) == 1);
    assert(S::rpmToBin(2130) == 3 && S::rpmToBin(6000) == 11 && S::rpmToBin(7000) == 11);
    assert(S::mapKpaToBin(5) == 0 && S::mapKpaToBin(34) == 2 && S::mapKpaToBin(35) == 3);
    assert(S::mapKpaToBin(43) == 3 && S::mapKpaToBin(100) == 9 && S::mapKpaToBin(110) == 9);
}

static void testAutoLog() {
    using A = AutoLogControl;
    A a;
    // Ignition only: never starts
    assert(a.update(0, true, false, false) == A::NONE);
    assert(a.update(100, true, true, false) == A::START);
    // Manual stop with the engine running must hold, however long the drive is
    a.userStopped();
    for (uint32_t t = 200; t < 600000; t += 200) assert(a.update(t, true, true, false) == A::NONE);
    // Short stall does not release the hold, a real engine-off does
    assert(a.update(600000, true, false, false) == A::NONE);
    assert(a.update(610000, true, false, false) == A::NONE);
    assert(a.update(610200, true, true, false) == A::NONE);
    assert(a.update(620000, true, false, false) == A::NONE);
    assert(a.update(635001, true, false, false) == A::NONE);
    assert(a.update(636000, true, true, false) == A::START);
    // Auto stop 15 s after engine off
    assert(a.update(640000, true, false, true) == A::NONE);
    assert(a.update(655000, true, false, true) == A::NONE);
    assert(a.update(655001, true, false, true) == A::STOP);
    // Manual start with engine off gets its own 15 s
    a.userStarted();
    assert(a.update(700000, true, false, true) == A::NONE);
    // Storage failure: retry only after a pause
    a.storageFailed(710000);
    assert(a.update(710001, true, true, false) == A::NONE);
    assert(a.update(720000, true, true, false) == A::START);
    // Disabled auto-log does nothing
    A off;
    assert(off.update(0, false, true, false) == A::NONE);
}

static void testLogHelpers() {
    assert(fuel::elapsedSince(5000, 5012) == 0); // Session opened later in the same loop pass
    assert(fuel::elapsedSince(5012, 5000) == 12);
    assert(fuel::elapsedSince(5, 0xFFFFFFFBUL) == 10); // millis() rollover

    assert(fuel::sequentialLogNumber("jazda_0007.csv", "jazda_") == 7);
    assert(fuel::sequentialLogNumber("jazda_20261226_193500.csv", "jazda_") == 0);
    assert(fuel::sequentialLogNumber("jazda_20261227.csv", "jazda_") == 0);
    assert(fuel::sequentialLogNumber("demo_0003.csv", "jazda_") == 0);

    fuel::TelemetryData d{};
    d.ecuConnected = true;
    d.hasStft1     = true;
    assert(!fuel::isEngineRunning(d)); // No RPM reading yet
    d.hasRpm = true;
    assert(!fuel::isEngineRunning(d));
    d.rpm = 700.0f;
    assert(fuel::isEngineRunning(d));
}

static void testServiceReply() {
    const uint8_t none[]    = {0x43, 0x00};
    const uint8_t refused[] = {0x7F, 0x03, 0x11};
    const uint8_t pending[] = {0x7F, 0x03, 0x78};
    const uint8_t rpm[]     = {0x41, 0x0C, 0x10, 0x00};
    const uint8_t cleared[] = {0x44};
    assert(obd::classifyServiceReply(none, 2, 0x03) == obd::SVC_POSITIVE);
    assert(obd::classifyServiceReply(none, 1, 0x03) == obd::SVC_UNRELATED);
    assert(obd::classifyServiceReply(refused, 3, 0x03) == obd::SVC_REFUSED);
    assert(obd::classifyServiceReply(refused, 3, 0x07) == obd::SVC_UNRELATED);
    assert(obd::classifyServiceReply(pending, 3, 0x03) == obd::SVC_PENDING);
    assert(obd::classifyServiceReply(rpm, 4, 0x03) == obd::SVC_UNRELATED);
    assert(obd::classifyServiceReply(cleared, 1, 0x04) == obd::SVC_POSITIVE);
}

int main() {
    testMapGrid();
    testAutoLog();
    testLogHelpers();
    testServiceReply();
    testObdFrameBuildAndParse();
    testIsoTpAndDtcDecoding();
    testStrictOpenLoopDfcoColdTransientFilters();
    testCsvAndFilename();
    printf("ALL V1.1 CORE TESTS PASSED!\n");
    return 0;
}
