#pragma once

#include <stddef.h>
#include <stdint.h>

namespace obd {

// Standard SAE J1979 Mode 01 PIDs (tailored for V6 3.6 ERB Pentastar + STAG 300-6 QMAX PLUS)
enum Pid : uint8_t {
    PID_SUPPORTED_00     = 0x00, // Supported PIDs [01-20]
    PID_FUEL_SYS_STATUS  = 0x03, // Fuel system status Bank 1 (A) & Bank 2 (B)
    PID_ENGINE_LOAD      = 0x04, // Calculated engine load (%)
    PID_COOLANT_TEMP     = 0x05, // Engine coolant temp (C)
    PID_STFT_B1          = 0x06, // Short term fuel trim - Bank 1 (cyl 1-3-5) (%)
    PID_LTFT_B1          = 0x07, // Long term fuel trim  - Bank 1 (cyl 1-3-5) (%)
    PID_STFT_B2          = 0x08, // Short term fuel trim - Bank 2 (cyl 2-4-6) (%)
    PID_LTFT_B2          = 0x09, // Long term fuel trim  - Bank 2 (cyl 2-4-6) (%)
    PID_MAP              = 0x0B, // Intake manifold absolute pressure (kPa) - key for STAG 3D map
    PID_RPM              = 0x0C, // Engine RPM
    PID_SPEED            = 0x0D, // Vehicle speed (km/h)
    PID_IAT              = 0x0F, // Intake air temp (C)
    PID_MAF              = 0x10, // MAF air flow rate (g/s) (if equipped)
    PID_THROTTLE         = 0x11, // Throttle position (%)
    PID_O2_B1S1          = 0x14, // Upstream narrowband O2 Bank 1 Sensor 1 (V + STFT)
    PID_O2_B2S1          = 0x18, // Upstream narrowband O2 Bank 2 Sensor 1 (V + STFT)
    PID_SUPPORTED_20     = 0x20, // Supported PIDs [21-40]
    PID_O2_WR_B1S1_V     = 0x24, // Wideband O2 Bank 1 Sensor 1 (Lambda + V)
    PID_O2_WR_B1S1_I     = 0x34, // Wideband O2 Bank 1 Sensor 1 (Lambda + mA)
    PID_SUPPORTED_40     = 0x40, // Supported PIDs [41-60]
    PID_CMD_EQUIV_RATIO  = 0x44  // Commanded air-fuel equivalence ratio (Lambda)
};

// Fuel System Status codes (PID 0x03 byte A / B)
enum FuelSysStatus : uint8_t {
    FUEL_SYS_MOTOR_OFF          = 0,
    FUEL_SYS_OPEN_LOOP_COLD     = 1,
    FUEL_SYS_CLOSED_LOOP        = 2,
    FUEL_SYS_OPEN_LOOP_LOAD     = 4, // WOT load enrichment or DFCO fuel cut
    FUEL_SYS_OPEN_LOOP_FAULT    = 8,
    FUEL_SYS_CLOSED_LOOP_FAULT  = 16
};

// ISO 15765-4 CAN IDs (Dodge Journey 3.6 ERB uses 500 kbps 11-bit: 0x7DF/0x7E0 -> 0x7E8)
constexpr uint32_t CAN_REQ_ID_11BIT    = 0x7DFUL;
constexpr uint32_t CAN_REQ_PCM_11BIT   = 0x7E0UL;
constexpr uint32_t CAN_RESP_11BIT_MIN  = 0x7E8UL;
constexpr uint32_t CAN_RESP_11BIT_MAX  = 0x7EFUL;
constexpr uint32_t CAN_REQ_ID_29BIT    = 0x18DB33F1UL;
constexpr uint32_t CAN_RESP_29BIT_MASK = 0xFFFFFF00UL;
constexpr uint32_t CAN_RESP_29BIT_BASE = 0x18DAF100UL;

struct CanFrame {
    uint32_t id;
    bool extended;
    uint8_t dlc;
    uint8_t data[8];
};

struct DecodedPid {
    uint8_t pid;
    uint32_t ecuId;
    float value;      // Primary decoded float value (or O2 voltage / lambda)
    float auxValue;   // Secondary value (e.g. fuel sys 2, O2 STFT, wideband V/mA)
    uint32_t rawMask; // Used for PID_SUPPORTED_00 / 20 / 40
    bool valid;
};

// Build an ISO 15765-4 Mode 01 request frame for the given PID
CanFrame buildMode01Request(uint8_t pid, bool extended29);

// Build a direct physical request to 11-bit PCM (0x7E0)
CanFrame buildPcmMode01Request(uint8_t pid);

// Check whether a CAN ID is a valid OBD-II ECU response ID
bool isObdResponseId(uint32_t id, bool extended);

// Expected payload data byte count for a supported Mode 01 PID (0 if unknown)
uint8_t expectedDataBytes(uint8_t pid);

// Decode a Mode 01 single-frame response
bool parseMode01Response(const CanFrame& frame, uint8_t expectedPid, DecodedPid& out);

// Check if a PID is marked supported in the 32-bit bitmasks from PID 0x00 / 0x20 / 0x40
bool isPidSupported(uint32_t mask00, uint32_t mask20, uint32_t mask40, uint8_t pid);

// Pure conversion helpers (SAE J1979)
float decodeFuelTrimPct(uint8_t a);
float decodeRpm(uint8_t a, uint8_t b);
float decodePercent255(uint8_t a);
float decodeTempC(uint8_t a);
float decodeMafGs(uint8_t a, uint8_t b);
float decodeO2Voltage(uint8_t a);
float decodeWidebandLambda(uint8_t a, uint8_t b);
float decodeCommandedLambda(uint8_t a, uint8_t b);

// Human-readable Polish/short labels for PID 0x03 Fuel System Status
const char* fuelSystemStatusShort(uint8_t status);
const char* fuelSystemStatusDescPl(uint8_t status);
bool isClosedLoopStatus(uint8_t status);
bool isOpenLoopStatus(uint8_t status);

} // namespace obd
