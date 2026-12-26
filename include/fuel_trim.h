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

enum SampleFilterResult : uint8_t {
    FILT_ACCEPTED   = 0,
    FILT_NO_DATA    = 1,
    FILT_OPEN_LOOP  = 2, // Open Loop (PID 0x03 or WOT zero-STFT failsafe)
    FILT_OL_SETTLE  = 3, // Within 1.5s settling window after exiting Open Loop / DFCO
    FILT_DFCO       = 4, // Engine braking / coasting fuel cut (RPM>1100 & MAP<=26 kPa)
    FILT_COLD       = 5, // Coolant below minCoolantC (default 80 C)
    FILT_TRANSIENT  = 6  // Fast MAP (>8 kPa/s) or Throttle (>10 %/s) change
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

    // Extra 3.6 ERB / LPG diagnostics (PID 0x0E & PID 0x42)
    float timingDeg;
    bool hasTiming;
    float ctrlVoltV;
    bool hasCtrlVolt;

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

// Helper checks exposed for direct unit testing & consistency
bool isEngineBrakingDfco(const TelemetryData& d);
bool isStrictClosedLoop(const TelemetryData& d);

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
// STAG 300-6 QMAX PLUS 3D Map Statistics: 12 RPM x 10 MAP (bar) for Bank 1 & 2
// ============================================================================

// Same grid points as the STAG map (every 2nd MAP column); a sample goes to the nearest point.
constexpr size_t HEATMAP_RPM_BINS = 12; // 500, 1000 ... 6000 RPM
constexpr size_t HEATMAP_MAP_BINS = 10; // 0.1, 0.2 ... 1.0 bar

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
    static constexpr uint32_t OL_SETTLE_MS         = 1500UL;
    static constexpr float MAX_MAP_RATE_KPA_S      = 8.0f;
    static constexpr float MAX_THROTTLE_RATE_PCT_S = 10.0f;

    SessionStats();
    void reset();
    SampleFilterResult addSample(uint32_t nowMs,
                                 const TelemetryData& d,
                                 const MixtureAssessment& m,
                                 bool stagFilterEnabled = true,
                                 uint8_t minCoolantC = 80);

    uint32_t totalSamples;
    uint32_t richSamples;
    uint32_t okSamples;
    uint32_t leanSamples;
    uint32_t openLoopSamples;

    // STAG 3D map filter diagnostics
    uint32_t acceptedMapSamples;
    uint32_t rejOpenLoop;  // Open Loop + WOT zero-STFT + 1.5s post-OL/DFCO settle
    uint32_t rejDfco;      // Engine braking (hamowanie silnikiem)
    uint32_t rejCold;      // Coolant < minCoolantC
    uint32_t rejTransient; // Rapid MAP or Throttle rate of change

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

    // Separate live heatmaps for LPG and PB (each cell stores BOTH Bank 1 & Bank 2!)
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

private:
    bool hasNonClosed_;
    uint32_t lastNonClosedMs_;
    bool hasPrev_;
    uint32_t prevMs_;
    bool prevHasMap_;
    float prevMapKpa_;
    bool prevHasThr_;
    float prevThrPct_;
};

// ============================================================================
// CSV Formatting & Filename Safety Helpers
// ============================================================================

const char* csvHeader();

size_t formatCsvRow(char* out, size_t outSize,
                    const TelemetryData& d,
                    const MixtureAssessment& m,
                    uint32_t elapsedMs,
                    const char* isoTime);

bool sanitizeLogFilename(const char* rawName, char* outName, size_t outSize);

// Number of a sequential log name ("jazda_0007.csv" -> 7); 0 for anything else, incl. dated names.
uint32_t sequentialLogNumber(const char* baseName, const char* prefix);

// Time since startMs, clamped to 0 when startMs was taken slightly after nowMs in the same loop pass.
inline uint32_t elapsedSince(uint32_t nowMs, uint32_t startMs) {
    uint32_t dt = nowMs - startMs;
    return (dt > 0x7FFFFFFFUL) ? 0 : dt;
}

// Engine confirmed running from a real RPM reading (ignition-on alone does not count).
inline bool isEngineRunning(const TelemetryData& d) {
    return (d.ecuConnected || d.demoMode) && d.hasRpm && d.rpm > 200.0f;
}

} // namespace fuel
