#include "fuel_trim.h"
#include "obd_protocol.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace fuel {

const char* fuelModeName(FuelMode mode) {
    return (mode == FUEL_PB) ? "PB" : "LPG";
}

bool isEngineBrakingDfco(const TelemetryData& d) {
    // Coasting / engine braking in gear: high RPM with deep vacuum (MAP <= 26 kPa / 0.26 bar)
    // Idle on 3.6 ERB is ~650-850 RPM & ~30-36 kPa, so idle is safely preserved.
    if (d.hasRpm && d.rpm > 1100.0f && d.hasMap && d.mapKpa <= 26.0f) {
        return true;
    }
    if (d.hasRpm && d.rpm > 1200.0f && d.hasSpeed && d.speedKmh > 10.0f &&
        d.hasLoad && d.loadPct < 14.0f) {
        return true;
    }
    return false;
}

bool isStrictClosedLoop(const TelemetryData& d) {
    if (d.hasFuelStatus) {
        // Require Closed Loop on Bank 1 AND on Bank 2 (whenever Bank 2 status is reported)
        if (!obd::isClosedLoopStatus(d.fuelStatus1)) {
            return false;
        }
        if (d.fuelStatus2 != 0 && !obd::isClosedLoopStatus(d.fuelStatus2)) {
            return false;
        }
    }
    // WOT zero-STFT failsafe (protects against 1-cycle PID 0x03 lag when flooring throttle)
    if (d.hasThrottle && d.throttlePct >= 82.0f &&
        d.hasStft1 && fabsf(d.stft1) < 0.01f &&
        (!d.hasStft2 || fabsf(d.stft2) < 0.01f)) {
        return false;
    }
    return true;
}

static int16_t clampTrimX10(float pct) {
    float v = pct * 10.0f;
    if (v > 1000.0f) v = 1000.0f;
    if (v < -1000.0f) v = -1000.0f;
    return static_cast<int16_t>(lroundf(v));
}

HistoryPoint makeHistoryPoint(uint32_t ms, const TelemetryData& d, const MixtureAssessment& m) {
    HistoryPoint pt{};
    pt.ms         = ms;
    pt.stft1_x10  = clampTrimX10(d.hasStft1 ? d.stft1 : 0.0f);
    pt.ltft1_x10  = clampTrimX10(d.hasLtft1 ? d.ltft1 : 0.0f);
    pt.total1_x10 = clampTrimX10(d.hasBank1() ? d.totalTrim1() : 0.0f);
    pt.total2_x10 = clampTrimX10(d.hasBank2() ? d.totalTrim2() : (d.hasBank1() ? d.totalTrim1() : 0.0f));
    float rpm     = d.hasRpm ? d.rpm : 0.0f;
    if (rpm < 0.0f) rpm = 0.0f;
    if (rpm > 16000.0f) rpm = 16000.0f;
    pt.rpm        = static_cast<uint16_t>(lroundf(rpm));
    float mk      = d.hasMap ? d.mapKpa : 0.0f;
    if (mk < 0.0f) mk = 0.0f;
    if (mk > 255.0f) mk = 255.0f;
    pt.mapKpa     = static_cast<uint8_t>(lroundf(mk));
    pt.state      = static_cast<uint8_t>(m.state);
    pt.fuelMode   = static_cast<uint8_t>(d.fuelMode);
    return pt;
}

MixtureAssessment classifyMixture(const TelemetryData& d, float okThreshPct, float warnThreshPct) {
    MixtureAssessment out{};
    out.state            = MIX_NO_DATA;
    out.effectiveTrimPct = 0.0f;
    out.bankDiffPct      = 0.0f;
    out.bankImbalance    = false;
    out.activeBank       = 1;
    out.usingO2OpenLoop  = false;
    out.code             = "BRAK";
    out.labelPl          = "BRAK DANYCH";
    out.detailPl         = "Brak polaczenia z ECU (OBD-II)";

    if (!d.ecuConnected && !d.demoMode) {
        return out;
    }

    if (okThreshPct < 1.0f) okThreshPct = 1.0f;
    if (warnThreshPct <= okThreshPct) warnThreshPct = okThreshPct + 3.0f;

    // Pick worst bank (largest absolute total trim) across V6 Bank 1 & Bank 2
    float effTrim = d.totalTrim1();
    uint8_t bank  = 1;
    if (d.hasBank2()) {
        float t2 = d.totalTrim2();
        if (!d.hasBank1() || fabsf(t2) > fabsf(effTrim)) {
            effTrim = t2;
            bank    = 2;
        }
    }
    out.effectiveTrimPct = effTrim;
    out.activeBank       = bank;
    out.bankDiffPct      = d.bankDiff();
    out.bankImbalance    = (d.hasBank1() && d.hasBank2() && fabsf(out.bankDiffPct) >= 5.0f);

    // Check Open Loop condition (cold start, WOT load enrichment, DFCO fuel cut)
    bool openLoop = !isStrictClosedLoop(d);
    if (openLoop) {
        if (d.hasWidebandLambda && d.lambda > 0.50f && d.lambda < 1.90f) {
            out.usingO2OpenLoop = true;
            if (d.lambda < 0.92f) {
                out.state    = MIX_RICH_STRONG;
                out.code     = "B_BOGATO";
                out.labelPl  = "BOGATO (OL)";
                out.detailPl = "Petla otwarta - wzbogacenie (Lambda < 0.92)";
                return out;
            }
            if (d.lambda > 1.08f) {
                out.state    = MIX_LEAN_STRONG;
                out.code     = "B_UBOGO";
                out.labelPl  = "UBOGO (OL!)";
                out.detailPl = "UWAGA! Ubogo pod obciazeniem (Lambda > 1.08)";
                return out;
            }
        }

        // Narrowband upstream O2 check under high load (3.6 ERB WOT protection)
        bool underLoad = (d.hasMap && d.mapKpa >= 75.0f) ||
                         (d.hasLoad && d.loadPct >= 70.0f) ||
                         (d.hasThrottle && d.throttlePct >= 60.0f);
        bool highLoadStatus = (!d.hasFuelStatus || d.fuelStatus1 == obd::FUEL_SYS_OPEN_LOOP_LOAD);

        if (highLoadStatus && underLoad && (d.hasO2B1S1 || d.hasO2B2S1)) {
            float minO2 = 1.5f;
            if (d.hasO2B1S1 && d.o2B1S1V < minO2) minO2 = d.o2B1S1V;
            if (d.hasO2B2S1 && d.o2B2S1V < minO2) minO2 = d.o2B2S1V;

            out.usingO2OpenLoop = true;
            if (minO2 < 0.70f) {
                out.state    = MIX_LEAN_STRONG;
                out.code     = "B_UBOGO";
                out.labelPl  = "UBOGO (BUT!)";
                out.detailPl = "UWAGA! Niskie O2 pod butem (<0.70V) - dodaj gazu w STAG!";
                return out;
            }
            if (minO2 >= 0.78f) {
                out.state    = MIX_RICH_SLIGHT;
                out.code     = "OL_BOGATO_OK";
                out.labelPl  = "BOGATO (BUT OK)";
                out.detailPl = "Petla otwarta pod obciazeniem - bezpiecznie bogato (O2 >= 0.78V)";
                return out;
            }
        }

        out.state    = MIX_OPEN_LOOP;
        out.code     = "OPEN_LOOP";
        out.labelPl  = "OPEN LOOP";
        out.detailPl = d.hasFuelStatus ? obd::fuelSystemStatusDescPl(d.fuelStatus1)
                                       : "Petla otwarta (STFT wyzerowane)";
        return out;
    }

    if (!d.hasBank1() && !d.hasBank2()) {
        return out;
    }

    if (effTrim >= warnThreshPct) {
        out.state    = MIX_LEAN_STRONG;
        out.code     = "B_UBOGO";
        out.labelPl  = "UBOGO!";
        out.detailPl = "ECU mocno dolewa (+%) -> w STAG podnies mnoznik/mape";
    } else if (effTrim > okThreshPct) {
        out.state    = MIX_LEAN_SLIGHT;
        out.code     = "LEKKO_UBOGO";
        out.labelPl  = "LEKKO UBOGO";
        out.detailPl = "ECU dolewa (+%) -> w STAG lekko na plus";
    } else if (effTrim <= -warnThreshPct) {
        out.state    = MIX_RICH_STRONG;
        out.code     = "B_BOGATO";
        out.labelPl  = "BOGATO!";
        out.detailPl = "ECU mocno ujmuje (-%) -> w STAG obniz mnoznik/mape";
    } else if (effTrim < -okThreshPct) {
        out.state    = MIX_RICH_SLIGHT;
        out.code     = "LEKKO_BOGATO";
        out.labelPl  = "LEKKO BOGATO";
        out.detailPl = "ECU ujmuje (-%) -> w STAG lekko na minus";
    } else {
        out.state    = MIX_STOICH;
        out.code     = "OK";
        out.labelPl  = "OK (STECH.)";
        out.detailPl = out.bankImbalance
                           ? "W normie, ale uwaga na roznice miedzy bankami B1/B2!"
                           : "Mieszanka idealna w normie";
    }

    return out;
}

void HistoryRing::push(const HistoryPoint& pt) {
    buf_[head_] = pt;
    head_ = (head_ + 1) % HISTORY_CAPACITY;
    if (count_ < HISTORY_CAPACITY) {
        ++count_;
    }
}

HistoryPoint HistoryRing::at(size_t index) const {
    if (count_ == 0 || index >= count_) {
        return HistoryPoint{};
    }
    size_t start = (count_ == HISTORY_CAPACITY) ? head_ : 0;
    size_t pos   = (start + index) % HISTORY_CAPACITY;
    return buf_[pos];
}

SessionStats::SessionStats() {
    reset();
}

void SessionStats::reset() {
    totalSamples       = 0;
    richSamples        = 0;
    okSamples          = 0;
    leanSamples        = 0;
    openLoopSamples    = 0;
    acceptedMapSamples = 0;
    rejOpenLoop        = 0;
    rejDfco            = 0;
    rejCold            = 0;
    rejTransient       = 0;
    minTotal           = 0.0f;
    maxTotal           = 0.0f;
    sumTotalB1         = 0.0;
    sumTotalB2         = 0.0;
    sumStftB1          = 0.0;
    sumLtftB1          = 0.0;
    sumStftB2          = 0.0;
    sumLtftB2          = 0.0;
    trimSamplesB1      = 0;
    trimSamplesB2      = 0;
    hasNonClosed_      = false;
    lastNonClosedMs_   = 0;
    hasPrev_           = false;
    prevMs_            = 0;
    prevHasMap_        = false;
    prevMapKpa_        = 0.0f;
    prevHasThr_        = false;
    prevThrPct_        = 0.0f;
    memset(lpgMap, 0, sizeof(lpgMap));
    memset(pbMap, 0, sizeof(pbMap));
}

int SessionStats::rpmToBin(float rpm) {
    if (rpm < 1000.0f) return 0;
    if (rpm < 1800.0f) return 1;
    if (rpm < 2600.0f) return 2;
    if (rpm < 3500.0f) return 3;
    if (rpm < 4500.0f) return 4;
    return 5;
}

int SessionStats::mapKpaToBin(float mapKpa) {
    if (mapKpa < 30.0f) return 0; // < 0.30 bar
    if (mapKpa < 45.0f) return 1; // 0.30 - 0.45 bar
    if (mapKpa < 60.0f) return 2; // 0.45 - 0.60 bar
    if (mapKpa < 75.0f) return 3; // 0.60 - 0.75 bar
    if (mapKpa < 90.0f) return 4; // 0.75 - 0.90 bar
    return 5;                     // > 0.90 bar
}

SampleFilterResult SessionStats::addSample(uint32_t nowMs,
                                           const TelemetryData& d,
                                           const MixtureAssessment& m,
                                           bool stagFilterEnabled,
                                           uint8_t minCoolantC) {
    if (m.state == MIX_NO_DATA) {
        return FILT_NO_DATA;
    }

    // Helper to always keep previous MAP/Throttle fresh for accurate rate-of-change detection
    auto updatePrev = [&]() {
        hasPrev_    = true;
        prevMs_     = nowMs;
        prevHasMap_ = d.hasMap;
        prevMapKpa_ = d.mapKpa;
        prevHasThr_ = d.hasThrottle;
        prevThrPct_ = d.throttlePct;
    };

    ++totalSamples;
    switch (m.state) {
        case MIX_RICH_STRONG:
        case MIX_RICH_SLIGHT:
            ++richSamples;
            break;
        case MIX_STOICH:
            ++okSamples;
            break;
        case MIX_LEAN_SLIGHT:
        case MIX_LEAN_STRONG:
            ++leanSamples;
            break;
        case MIX_OPEN_LOOP:
            ++openLoopSamples;
            break;
        default:
            break;
    }

    // 1) STRICT Open Loop rejection (ALWAYS active - STFT is zeroed/frozen in Open Loop!)
    if (!isStrictClosedLoop(d)) {
        hasNonClosed_    = true;
        lastNonClosedMs_ = nowMs;
        ++rejOpenLoop;
        updatePrev();
        return FILT_OPEN_LOOP;
    }

    // 2) Engine braking / DFCO rejection (hamowanie silnikiem)
    if (stagFilterEnabled && isEngineBrakingDfco(d)) {
        hasNonClosed_    = true;
        lastNonClosedMs_ = nowMs;
        ++rejDfco;
        updatePrev();
        return FILT_DFCO;
    }

    // 3) 1.5s settling window after exiting Open Loop or DFCO (prevents stale 0% STFT bleed-in)
    if (hasNonClosed_ && (nowMs - lastNonClosedMs_) < OL_SETTLE_MS) {
        ++rejOpenLoop;
        updatePrev();
        return FILT_OL_SETTLE;
    }

    // 4) Cold engine rejection (coolant < minCoolantC, default 80 C)
    if (stagFilterEnabled && d.hasCoolant && d.coolantC < static_cast<float>(minCoolantC)) {
        ++rejCold;
        updatePrev();
        return FILT_COLD;
    }

    // 5) Transient rejection (rapid MAP or Throttle changes destabilize STFT)
    if (stagFilterEnabled && hasPrev_) {
        uint32_t dtMs = nowMs - prevMs_;
        if (dtMs >= 50UL && dtMs <= 2500UL) {
            float dtSec = static_cast<float>(dtMs) * 0.001f;
            bool fastMap = (d.hasMap && prevHasMap_ &&
                            (fabsf(d.mapKpa - prevMapKpa_) / dtSec) > MAX_MAP_RATE_KPA_S);
            bool fastThr = (d.hasThrottle && prevHasThr_ &&
                            (fabsf(d.throttlePct - prevThrPct_) / dtSec) > MAX_THROTTLE_RATE_PCT_S);
            if (fastMap || fastThr) {
                ++rejTransient;
                updatePrev();
                return FILT_TRANSIENT;
            }
        }
    }

    updatePrev();

    // Sample passed all filters -> accumulate clean Closed Loop stats & STAG 3D map
    if (d.hasBank1()) {
        float t1 = d.totalTrim1();
        if (trimSamplesB1 == 0 && trimSamplesB2 == 0) {
            minTotal = t1;
            maxTotal = t1;
        } else {
            if (t1 < minTotal) minTotal = t1;
            if (t1 > maxTotal) maxTotal = t1;
        }
        sumTotalB1 += t1;
        sumStftB1  += (d.hasStft1 ? d.stft1 : 0.0f);
        sumLtftB1  += (d.hasLtft1 ? d.ltft1 : 0.0f);
        ++trimSamplesB1;
    }

    if (d.hasBank2()) {
        float t2 = d.totalTrim2();
        if (trimSamplesB1 == 0 && trimSamplesB2 == 0) {
            minTotal = t2;
            maxTotal = t2;
        } else {
            if (t2 < minTotal) minTotal = t2;
            if (t2 > maxTotal) maxTotal = t2;
        }
        sumTotalB2 += t2;
        sumStftB2  += (d.hasStft2 ? d.stft2 : 0.0f);
        sumLtftB2  += (d.hasLtft2 ? d.ltft2 : 0.0f);
        ++trimSamplesB2;
    }

    if (d.hasRpm && d.rpm > 400.0f && (d.hasMap || d.hasLoad)) {
        int rb = rpmToBin(d.rpm);
        float mapVal = d.hasMap ? d.mapKpa : d.loadPct;
        int mb = mapKpaToBin(mapVal);
        HeatmapCell& cell = (d.fuelMode == FUEL_PB) ? pbMap[rb][mb] : lpgMap[rb][mb];
        if (d.hasBank1()) {
            cell.sumBank1 += d.totalTrim1();
            cell.samplesB1++;
        }
        if (d.hasBank2()) {
            cell.sumBank2 += d.totalTrim2();
            cell.samplesB2++;
        }
        ++acceptedMapSamples;
    }

    return FILT_ACCEPTED;
}

const char* csvHeader() {
    return "elapsed_ms,iso_time,fuel_mode,rpm,map_kpa,map_bar,load_pct,speed_kmh,throttle_pct,"
           "stft1_pct,ltft1_pct,total1_pct,stft2_pct,ltft2_pct,total2_pct,bank_diff_pct,"
           "o2_b1s1_v,o2_b2s1_v,mixture_state,fuel_status1,fuel_status2,coolant_c,iat_c,lambda,"
           "timing_deg,ctrl_volt_v\n";
}

static void fmtOptFloat(char* dst, size_t sz, bool valid, float val, int decimals) {
    if (!valid || isnan(val) || isinf(val)) {
        dst[0] = '\0';
        return;
    }
    snprintf(dst, sz, "%.*f", decimals, static_cast<double>(val));
}

size_t formatCsvRow(char* out, size_t outSize,
                    const TelemetryData& d,
                    const MixtureAssessment& m,
                    uint32_t elapsedMs,
                    const char* isoTime) {
    if (!out || outSize == 0) return 0;

    char sRpm[16], sMap[16], sMapBar[16], sLoad[16], sSpd[16], sThr[16];
    char sS1[16], sL1[16], sT1[16], sS2[16], sL2[16], sT2[16], sDiff[16];
    char sO2_1[16], sO2_2[16], sEct[16], sIat[16], sLam[16], sTim[16], sVolt[16];

    fmtOptFloat(sRpm, sizeof(sRpm), d.hasRpm, d.rpm, 0);
    fmtOptFloat(sMap, sizeof(sMap), d.hasMap, d.mapKpa, 0);
    fmtOptFloat(sMapBar, sizeof(sMapBar), d.hasMap, d.mapBar(), 2);
    fmtOptFloat(sLoad, sizeof(sLoad), d.hasLoad, d.loadPct, 1);
    fmtOptFloat(sSpd, sizeof(sSpd), d.hasSpeed, d.speedKmh, 0);
    fmtOptFloat(sThr, sizeof(sThr), d.hasThrottle, d.throttlePct, 1);

    fmtOptFloat(sS1, sizeof(sS1), d.hasStft1, d.stft1, 2);
    fmtOptFloat(sL1, sizeof(sL1), d.hasLtft1, d.ltft1, 2);
    fmtOptFloat(sT1, sizeof(sT1), d.hasBank1(), d.totalTrim1(), 2);

    fmtOptFloat(sS2, sizeof(sS2), d.hasStft2, d.stft2, 2);
    fmtOptFloat(sL2, sizeof(sL2), d.hasLtft2, d.ltft2, 2);
    fmtOptFloat(sT2, sizeof(sT2), d.hasBank2(), d.totalTrim2(), 2);
    fmtOptFloat(sDiff, sizeof(sDiff), d.hasBank1() && d.hasBank2(), d.bankDiff(), 2);

    fmtOptFloat(sO2_1, sizeof(sO2_1), d.hasO2B1S1, d.o2B1S1V, 3);
    fmtOptFloat(sO2_2, sizeof(sO2_2), d.hasO2B2S1, d.o2B2S1V, 3);
    fmtOptFloat(sEct, sizeof(sEct), d.hasCoolant, d.coolantC, 0);
    fmtOptFloat(sIat, sizeof(sIat), d.hasIat, d.iatC, 0);
    fmtOptFloat(sLam, sizeof(sLam), d.hasWidebandLambda, d.lambda, 3);
    fmtOptFloat(sTim, sizeof(sTim), d.hasTiming, d.timingDeg, 1);
    fmtOptFloat(sVolt, sizeof(sVolt), d.hasCtrlVolt, d.ctrlVoltV, 2);

    const char* fs1 = d.hasFuelStatus ? obd::fuelSystemStatusShort(d.fuelStatus1) : "";
    const char* fs2 = (d.hasFuelStatus && d.fuelStatus2 != 0) ? obd::fuelSystemStatusShort(d.fuelStatus2) : "";
    const char* ts  = (isoTime && isoTime[0]) ? isoTime : "";

    int n = snprintf(out, outSize,
                     "%lu,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
                     static_cast<unsigned long>(elapsedMs),
                     ts, fuelModeName(d.fuelMode),
                     sRpm, sMap, sMapBar, sLoad, sSpd, sThr,
                     sS1, sL1, sT1, sS2, sL2, sT2, sDiff,
                     sO2_1, sO2_2,
                     m.code ? m.code : "",
                     fs1, fs2, sEct, sIat, sLam, sTim, sVolt);
    if (n < 0) return 0;
    return (static_cast<size_t>(n) >= outSize) ? (outSize - 1) : static_cast<size_t>(n);
}

uint32_t sequentialLogNumber(const char* baseName, const char* prefix) {
    if (!baseName || !prefix) return 0;
    size_t plen = strlen(prefix);
    if (strncmp(baseName, prefix, plen) != 0) return 0;
    uint32_t num  = 0;
    size_t digits = 0;
    const char* p = baseName + plen;
    for (; *p >= '0' && *p <= '9'; ++p, ++digits) {
        if (digits >= 6) return 0; // 8 digits = date, not a sequence number
        num = num * 10 + static_cast<uint32_t>(*p - '0');
    }
    return (digits > 0 && strcmp(p, ".csv") == 0) ? num : 0;
}

bool sanitizeLogFilename(const char* rawName, char* outName, size_t outSize) {
    if (!rawName || !outName || outSize < 6) return false;

    size_t len = strlen(rawName);
    if (len < 5 || len >= outSize || len > 64) return false;
    if (rawName[0] == '.') return false;

    for (size_t i = 0; i < len; ++i) {
        char c = rawName[i];
        bool ok = (c >= 'a' && c <= 'z') ||
                  (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') ||
                  c == '_' || c == '-' || c == '.';
        if (!ok) return false;
        if (c == '.' && i + 1 < len && rawName[i + 1] == '.') {
            return false;
        }
    }

    const char* ext = rawName + (len - 4);
    if (ext[0] != '.' ||
        (ext[1] != 'c' && ext[1] != 'C') ||
        (ext[2] != 's' && ext[2] != 'S') ||
        (ext[3] != 'v' && ext[3] != 'V')) {
        return false;
    }

    memcpy(outName, rawName, len + 1);
    return true;
}

} // namespace fuel
