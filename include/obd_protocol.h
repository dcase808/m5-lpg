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
    PID_TIMING_ADV       = 0x0E, // Timing advance (deg before TDC)
    PID_IAT              = 0x0F, // Intake air temp (C)
    PID_MAF              = 0x10, // MAF air flow rate (g/s) (if equipped)
    PID_THROTTLE         = 0x11, // Throttle position (%)
    PID_O2_B1S1          = 0x14, // Upstream narrowband O2 Bank 1 Sensor 1 (V + STFT)
    PID_O2_B2S1          = 0x18, // Upstream narrowband O2 Bank 2 Sensor 1 (V + STFT)
    PID_SUPPORTED_20     = 0x20, // Supported PIDs [21-40]
    PID_O2_WR_B1S1_V     = 0x24, // Wideband O2 Bank 1 Sensor 1 (Lambda + V)
    PID_O2_WR_B1S1_I     = 0x34, // Wideband O2 Bank 1 Sensor 1 (Lambda + mA)
    PID_SUPPORTED_40     = 0x40, // Supported PIDs [41-60]
    PID_CTRL_VOLT        = 0x42, // Control module voltage (V)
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
    float value;      // Primary decoded float value
    float auxValue;   // Secondary value (e.g. fuel sys 2, O2 STFT, wideband V/mA)
    uint32_t rawMask; // Used for PID_SUPPORTED_00 / 20 / 40
    bool valid;
};

// ============================================================================
// Mode 01 Request Builders & Response Parser
// ============================================================================

CanFrame buildMode01Request(uint8_t pid, bool extended29);
CanFrame buildPcmMode01Request(uint8_t pid);

// Mode 03 (Stored DTC), Mode 07 (Pending DTC), Mode 04 (Clear DTC)
CanFrame buildServiceRequest(uint8_t mode, bool extended29, bool directPcm11 = false);

// ISO 15765-2 Flow Control frame (CTS) addressed to the responding ECU
CanFrame buildFlowControl(uint32_t ecuRespId, bool extended29);

bool isObdResponseId(uint32_t id, bool extended);
uint8_t expectedDataBytes(uint8_t pid);
bool parseMode01Response(const CanFrame& frame, uint8_t expectedPid, DecodedPid& out);
bool isPidSupported(uint32_t mask00, uint32_t mask20, uint32_t mask40, uint8_t pid);

// ============================================================================
// ISO 15765-2 Single/Multi-Frame Reassembler & DTC Decoding (Mode 03 / 07 / 04)
// ============================================================================

enum IsoTpResult : uint8_t {
    ISOTP_IGNORED    = 0, // Unrelated frame
    ISOTP_NEED_FC    = 1, // First Frame received -> caller should send Flow Control
    ISOTP_IN_PROGRESS = 2, // Consecutive Frame accepted, waiting for more
    ISOTP_COMPLETE   = 3, // Full payload available in payload()/length()
    ISOTP_ERROR      = 4  // Sequence error or buffer overflow
};

class IsoTpReassembler {
public:
    static constexpr size_t MAX_PAYLOAD = 128;

    IsoTpReassembler();
    void reset(uint32_t filterEcuId = 0);
    IsoTpResult feed(const CanFrame& frame);

    const uint8_t* payload() const { return buf_; }
    size_t length() const { return receivedLen_; }
    uint32_t ecuId() const { return ecuId_; }
    bool isComplete() const { return complete_; }

private:
    uint8_t buf_[MAX_PAYLOAD];
    uint16_t expectedLen_;
    uint16_t receivedLen_;
    uint8_t nextSeq_;
    uint32_t filterEcuId_;
    uint32_t ecuId_;
    bool active_;
    bool complete_;
};

struct DtcCode {
    char code[6]; // e.g. "P0171"
};

constexpr size_t MAX_DTCS = 16;

// Decode a single 2-byte OBD-II DTC (returns false for 0x0000 padding)
bool decodeDtcBytes(uint8_t b0, uint8_t b1, char out[6]);

// Parse ISO 15765-4 Mode 03 (respSvc=0x43) or Mode 07 (respSvc=0x47) payload into DtcCode array
size_t parseDtcPayload(const uint8_t* payload, size_t len, uint8_t expectedRespSvc,
                       DtcCode* outCodes, size_t maxCodes);

// Meaning of a complete ISO-TP payload received while waiting for the reply to `service`
enum ServiceReply : uint8_t {
    SVC_UNRELATED = 0, // Reply to something else (e.g. late Mode 01 frame) -> keep waiting
    SVC_POSITIVE  = 1,
    SVC_PENDING   = 2, // 7F xx 78: ECU needs more time -> keep waiting
    SVC_REFUSED   = 3  // 7F xx NRC
};
ServiceReply classifyServiceReply(const uint8_t* payload, size_t len, uint8_t service);

// Built-in Polish description for common Dodge 3.6 ERB / LPG OBD-II DTCs
const char* dtcDescriptionPl(const char* code);

// ============================================================================
// Pure Conversion Helpers (SAE J1979)
// ============================================================================

float decodeFuelTrimPct(uint8_t a);
float decodeRpm(uint8_t a, uint8_t b);
float decodePercent255(uint8_t a);
float decodeTempC(uint8_t a);
float decodeTimingAdvDeg(uint8_t a);
float decodeCtrlVoltageV(uint8_t a, uint8_t b);
float decodeMafGs(uint8_t a, uint8_t b);
float decodeO2Voltage(uint8_t a);
float decodeWidebandLambda(uint8_t a, uint8_t b);
float decodeCommandedLambda(uint8_t a, uint8_t b);

const char* fuelSystemStatusShort(uint8_t status);
const char* fuelSystemStatusDescPl(uint8_t status);
bool isClosedLoopStatus(uint8_t status);
bool isOpenLoopStatus(uint8_t status);

} // namespace obd
