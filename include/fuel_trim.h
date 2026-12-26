#pragma once

#include <stddef.h>
#include <stdint.h>

namespace fuel {

enum FuelMode : uint8_t {
    FUEL_LPG = 0, // Gaz (LPG - STAG 300-6 QMAX PLUS)
    FUEL_PB  = 1  // Benzyna (PB - wzorzec)
};

enum MixtureState : uint8_t {
    MIX_NO_DATA     = 0,
    MIX_OPEN_LOOP   = 1,
    MIX_RICH_STRONG = 2, // Strongly rich (Total <= -warnThreshold or WOT O2 rich)
    MIX_RICH_SLIGHT = 3, // Slightly rich (-warnThreshold < Total < -okThreshold)
    MIX_STOICH      = 4, // Stoichiometric / OK (-okThreshold <= Total <= +okThreshold)
    MIX_LEAN_SLIGHT = 5, // Slightly lean (+okThreshold < Total < +warnThreshold)
    MIX_LEAN_STRONG = 6  // Strongly lean (Total >= +warnThreshold or WOT O2 lean!)
};

struct TelemetryData {
    bool ecuConnected;
    bool demoMode;
    bool extendedId;
    uint32_t activeBaudKbps;
    uint32_t primaryEcuId;

    // Active fuel tag set by driver (LPG vs PB) for STAG comparison logging
    FuelMode fuelMode;

    // Bank 1 fuel trims (cyl 1-3-5 on 3.6 ERB Pentastar)
    float stft1;
    float ltft1;
    bool hasStft1;
    bool hasLtft1;

    // Bank 2 fuel trims (cyl 2-4-6 on 3.6 ERB Pentastar)
    float stft2;
    float ltft2;
    bool hasStft2;
    bool hasLtft2;

    // Upstream narrowband O2 sensors (3.6 ERB: 0x14 B1S1, 0x18 B2S1, 0.0-1.275V)
    float o2B1S1V;
    bool hasO2B1S1;
    float o2B2S1V;
    bool hasO2B2S1;

    // Fuel system status (PID 0x03 byte A = Bank 1, byte B = Bank 2)
    uint8_t fuelStatus1;
    uint8_t fuelStatus2;
    bool hasFuelStatus;

    // Optional wideband Lambda / AFR (0x24 / 0x34) & commanded (0x44)
    float lambda;
    bool hasWidebandLambda;
    float cmdLambda;
    bool hasCmdLambda;

    // Engine & vehicle parameters (MAP is primary load axis for 3.6 ERB + STAG 3D map)
    float rpm;
    bool hasRpm;
    float mapKpa;
    bool hasMap;
    float loadPct;
    bool hasLoad;
    float speedKmh;
    bool hasSpeed;
    float mafGs;
    bool hasMaf;
    float throttlePct;
    bool hasThrottle;
    float coolantC;
    bool hasCoolant;
    float iatC;
    bool hasIat;

    // Diagnostics & timing
    uint32_t lastUpdateMs;
    uint32_t txFrames;
    uint32_t rxFrames;
    uint32_t canErrors;

    float totalTrim1() const { return (hasStft1 ? stft1 : 0.0f) + (hasLtft1 ? ltft1 : 0.0f); }
    float totalTrim2() const { return (hasStft2 ? stft2 : 0.0f) + (hasLtft2 ? ltft2 : 0.0f); }
    float bankDiff() const   { return (hasBank1() && hasBank2()) ? (totalTrim1() - totalTrim2()) : 0.0f; }
    bool hasBank1() const    { return hasStft1 || hasLtft1; }
    bool hasBank2() const    { return hasStft2 || hasLtft2; }
    float mapBar() const     { return mapKpa * 0.01f; }
    float afrPetrol() const  { return lambda * 14.7f; }
};

struct MixtureAssessment {
    MixtureState state;
    float effectiveTrimPct; // Worst bank total trim (%) used for diagnosis
    float bankDiffPct;      // Total1 - Total2 (%)
    bool bankImbalance;     // True when |Total1 - Total2| >= 5.0%
    uint8_t activeBank;     // 1 or 2
    bool usingO2OpenLoop;   // True if classified from O2 voltage / lambda in Open Loop
    const char* code;       // ASCII CSV token
    const char* labelPl;    // Display banner text
    const char* detailPl;   // Short Polish explanation (STAG tuning hint)
};

MixtureAssessment classifyMixture(const TelemetryData& d, float okThreshPct, float warnThreshPct);

const char* fuelModeName(FuelMode mode);

// ============================================================================
// Live Rolling History Ring Buffer (Bank 1 + Bank 2 for LCD & Web UI chart)
// ============================================================================

struct HistoryPoint {
    uint32_t ms;
    int16_t stft1_x10;
    int16_t ltft1_x10;
    int16_t total1_x10;
    int16_t total2_x10;
    uint16_t rpm;
    uint8_t mapKpa;
    uint8_t state;      // MixtureState
    uint8_t fuelMode;   // FuelMode
};

HistoryPoint makeHistoryPoint(uint32_t ms, const TelemetryData& d, const MixtureAssessment& m);

constexpr size_t HISTORY_CAPACITY = 160;

class HistoryRing {
public:
    HistoryRing() : head_(0), count_(0) {}
    void clear() { head_ = 0; count_ = 0; }
    void push(const HistoryPoint& pt);
    size_t count() const { return count_; }
    HistoryPoint at(size_t index) const;

private:
    HistoryPoint buf_[HISTORY_CAPACITY];
    size_t head_;
    size_t count_;
};

// ============================================================================
// STAG 300-6 QMAX PLUS 3D Map Statistics: 6 RPM x 6 MAP (bar) for Bank 1 & 2
// ============================================================================

constexpr size_t HEATMAP_RPM_BINS = 6; // <1000, 1000-1800, 1800-2600, 2600-3500, 3500-4500, >4500
constexpr size_t HEATMAP_MAP_BINS = 6; // <0.30, 0.30-0.45, 0.45-0.60, 0.60-0.75, 0.75-0.90, >0.90 bar

struct HeatmapCell {
    float sumBank1;
    float sumBank2;
    uint32_t samplesB1;
    uint32_t samplesB2;
    float avgB1() const { return (samplesB1 > 0) ? (sumBank1 / static_cast<float>(samplesB1)) : 0.0f; }
    float avgB2() const { return (samplesB2 > 0) ? (sumBank2 / static_cast<float>(samplesB2)) : 0.0f; }
};

class SessionStats {
public:
    SessionStats();
    void reset();
    void addSample(const TelemetryData& d, const MixtureAssessment& m);

    uint32_t totalSamples;
    uint32_t richSamples;
    uint32_t okSamples;
    uint32_t leanSamples;
    uint32_t openLoopSamples;

    float minTotal;
    float maxTotal;
    double sumTotalB1;
    double sumTotalB2;
    double sumStftB1;
    double sumLtftB1;
    double sumStftB2;
    double sumLtftB2;
    uint32_t trimSamplesB1;
    uint32_t trimSamplesB2;

    // Separate live heatmaps for LPG and PB so driver can compare right after a test drive!
    HeatmapCell lpgMap[HEATMAP_RPM_BINS][HEATMAP_MAP_BINS];
    HeatmapCell pbMap[HEATMAP_RPM_BINS][HEATMAP_MAP_BINS];

    float avgTotalB1() const { return trimSamplesB1 ? static_cast<float>(sumTotalB1 / trimSamplesB1) : 0.0f; }
    float avgTotalB2() const { return trimSamplesB2 ? static_cast<float>(sumTotalB2 / trimSamplesB2) : 0.0f; }
    float avgStftB1() const  { return trimSamplesB1 ? static_cast<float>(sumStftB1 / trimSamplesB1) : 0.0f; }
    float avgLtftB1() const  { return trimSamplesB1 ? static_cast<float>(sumLtftB1 / trimSamplesB1) : 0.0f; }
    float avgStftB2() const  { return trimSamplesB2 ? static_cast<float>(sumStftB2 / trimSamplesB2) : 0.0f; }
    float avgLtftB2() const  { return trimSamplesB2 ? static_cast<float>(sumLtftB2 / trimSamplesB2) : 0.0f; }

    static int rpmToBin(float rpm);
    static int mapKpaToBin(float mapKpa);
};

// ============================================================================
// CSV Formatting & Security Helpers
// ============================================================================

const char* csvHeader();

size_t formatCsvRow(char* out, size_t outSize,
                    const TelemetryData& d,
                    const MixtureAssessment& m,
                    uint32_t elapsedMs,
                    const char* isoTime);

bool sanitizeLogFilename(const char* rawName, char* outName, size_t outSize);
bool constantTimeEquals(const char* a, const char* b);
bool extractCookieValue(const char* cookieHeader, const char* name, char* out, size_t outSize);

} // namespace fuel
