#include "obd_protocol.h"

#include <string.h>

namespace obd {

CanFrame buildMode01Request(uint8_t pid, bool extended29) {
    CanFrame f{};
    f.id       = extended29 ? CAN_REQ_ID_29BIT : CAN_REQ_ID_11BIT;
    f.extended = extended29;
    f.dlc      = 8;
    f.data[0]  = 0x02; // ISO-TP Single Frame, 2 payload bytes
    f.data[1]  = 0x01; // Mode 01: Show current data
    f.data[2]  = pid;
    f.data[3]  = 0x55;
    f.data[4]  = 0x55;
    f.data[5]  = 0x55;
    f.data[6]  = 0x55;
    f.data[7]  = 0x55;
    return f;
}

CanFrame buildPcmMode01Request(uint8_t pid) {
    CanFrame f = buildMode01Request(pid, false);
    f.id = CAN_REQ_PCM_11BIT;
    return f;
}

CanFrame buildServiceRequest(uint8_t mode, bool extended29, bool directPcm11) {
    CanFrame f{};
    if (extended29) {
        f.id = CAN_REQ_ID_29BIT;
    } else {
        f.id = directPcm11 ? CAN_REQ_PCM_11BIT : CAN_REQ_ID_11BIT;
    }
    f.extended = extended29;
    f.dlc      = 8;
    f.data[0]  = 0x01; // ISO-TP Single Frame, 1 payload byte (service ID only)
    f.data[1]  = mode;
    f.data[2]  = 0x55;
    f.data[3]  = 0x55;
    f.data[4]  = 0x55;
    f.data[5]  = 0x55;
    f.data[6]  = 0x55;
    f.data[7]  = 0x55;
    return f;
}

CanFrame buildFlowControl(uint32_t ecuRespId, bool extended29) {
    CanFrame f{};
    f.extended = extended29;
    if (!extended29) {
        // 11-bit physical request ID is respId - 8 (e.g. 0x7E8 -> 0x7E0)
        f.id = (ecuRespId >= CAN_RESP_11BIT_MIN && ecuRespId <= CAN_RESP_11BIT_MAX)
                   ? (ecuRespId - 8UL)
                   : CAN_REQ_PCM_11BIT;
    } else {
        // 29-bit physical request: 0x18DA <ECU_SRC> F1
        uint32_t ecuAddr = ecuRespId & 0xFFUL;
        f.id = 0x18DA00F1UL | (ecuAddr << 8);
    }
    f.dlc     = 8;
    f.data[0] = 0x30; // Flow Control: CTS (Continue To Send)
    f.data[1] = 0x00; // Block Size = 0 (send all remaining CFs)
    f.data[2] = 0x0A; // STmin = 10 ms
    f.data[3] = 0x55;
    f.data[4] = 0x55;
    f.data[5] = 0x55;
    f.data[6] = 0x55;
    f.data[7] = 0x55;
    return f;
}

bool isObdResponseId(uint32_t id, bool extended) {
    if (!extended) {
        return (id >= CAN_RESP_11BIT_MIN && id <= CAN_RESP_11BIT_MAX);
    }
    return ((id & CAN_RESP_29BIT_MASK) == CAN_RESP_29BIT_BASE);
}

uint8_t expectedDataBytes(uint8_t pid) {
    switch (pid) {
        case PID_SUPPORTED_00:
        case PID_SUPPORTED_20:
        case PID_SUPPORTED_40:
        case PID_O2_WR_B1S1_V:
        case PID_O2_WR_B1S1_I:
            return 4;
        case PID_FUEL_SYS_STATUS:
        case PID_RPM:
        case PID_MAF:
        case PID_O2_B1S1:
        case PID_O2_B2S1:
        case PID_CTRL_VOLT:
        case PID_CMD_EQUIV_RATIO:
            return 2;
        case PID_ENGINE_LOAD:
        case PID_COOLANT_TEMP:
        case PID_STFT_B1:
        case PID_LTFT_B1:
        case PID_STFT_B2:
        case PID_LTFT_B2:
        case PID_MAP:
        case PID_SPEED:
        case PID_TIMING_ADV:
        case PID_IAT:
        case PID_THROTTLE:
            return 1;
        default:
            return 0;
    }
}

float decodeFuelTrimPct(uint8_t a) {
    return (static_cast<float>(a) * 100.0f / 128.0f) - 100.0f;
}

float decodeRpm(uint8_t a, uint8_t b) {
    return static_cast<float>((static_cast<uint16_t>(a) << 8) | b) * 0.25f;
}

float decodePercent255(uint8_t a) {
    return static_cast<float>(a) * 100.0f / 255.0f;
}

float decodeTempC(uint8_t a) {
    return static_cast<float>(a) - 40.0f;
}

float decodeTimingAdvDeg(uint8_t a) {
    return (static_cast<float>(a) * 0.5f) - 64.0f;
}

float decodeCtrlVoltageV(uint8_t a, uint8_t b) {
    return static_cast<float>((static_cast<uint16_t>(a) << 8) | b) * 0.001f;
}

float decodeMafGs(uint8_t a, uint8_t b) {
    return static_cast<float>((static_cast<uint16_t>(a) << 8) | b) * 0.01f;
}

float decodeO2Voltage(uint8_t a) {
    return static_cast<float>(a) / 200.0f;
}

float decodeWidebandLambda(uint8_t a, uint8_t b) {
    return (2.0f / 65535.0f) * static_cast<float>((static_cast<uint16_t>(a) << 8) | b);
}

float decodeCommandedLambda(uint8_t a, uint8_t b) {
    return (2.0f / 65536.0f) * static_cast<float>((static_cast<uint16_t>(a) << 8) | b);
}

bool parseMode01Response(const CanFrame& frame, uint8_t expectedPid, DecodedPid& out) {
    out = DecodedPid{};
    if (!isObdResponseId(frame.id, frame.extended)) {
        return false;
    }
    if (frame.dlc < 4 || frame.dlc > 8) {
        return false;
    }

    uint8_t pciType = frame.data[0] & 0xF0;
    uint8_t sfLen   = frame.data[0] & 0x0F;
    if (pciType != 0x00 || sfLen < 3 || sfLen > 7) {
        return false;
    }
    if (frame.dlc < static_cast<uint8_t>(sfLen + 1)) {
        return false;
    }

    if (frame.data[1] != 0x41 || frame.data[2] != expectedPid) {
        return false;
    }

    uint8_t needBytes = expectedDataBytes(expectedPid);
    if (needBytes == 0 || sfLen < static_cast<uint8_t>(2 + needBytes)) {
        return false;
    }

    const uint8_t a = frame.data[3];
    const uint8_t b = (needBytes >= 2) ? frame.data[4] : 0;
    const uint8_t c = (needBytes >= 3) ? frame.data[5] : 0;
    const uint8_t d = (needBytes >= 4) ? frame.data[6] : 0;

    out.pid   = expectedPid;
    out.ecuId = frame.id;
    out.valid = true;

    switch (expectedPid) {
        case PID_SUPPORTED_00:
        case PID_SUPPORTED_20:
        case PID_SUPPORTED_40:
            out.rawMask = (static_cast<uint32_t>(a) << 24) |
                          (static_cast<uint32_t>(b) << 16) |
                          (static_cast<uint32_t>(c) << 8)  |
                          static_cast<uint32_t>(d);
            out.value = static_cast<float>(out.rawMask);
            break;

        case PID_FUEL_SYS_STATUS:
            out.value    = static_cast<float>(a);
            out.auxValue = static_cast<float>(b);
            break;

        case PID_ENGINE_LOAD:
        case PID_THROTTLE:
            out.value = decodePercent255(a);
            break;

        case PID_COOLANT_TEMP:
        case PID_IAT:
            out.value = decodeTempC(a);
            break;

        case PID_TIMING_ADV:
            out.value = decodeTimingAdvDeg(a);
            break;

        case PID_CTRL_VOLT:
            out.value = decodeCtrlVoltageV(a, b);
            break;

        case PID_STFT_B1:
        case PID_LTFT_B1:
        case PID_STFT_B2:
        case PID_LTFT_B2:
            out.value = decodeFuelTrimPct(a);
            break;

        case PID_MAP:
        case PID_SPEED:
            out.value = static_cast<float>(a);
            break;

        case PID_RPM:
            out.value = decodeRpm(a, b);
            break;

        case PID_MAF:
            out.value = decodeMafGs(a, b);
            break;

        case PID_O2_B1S1:
        case PID_O2_B2S1:
            out.value    = decodeO2Voltage(a);
            out.auxValue = (b == 0xFF) ? 0.0f : decodeFuelTrimPct(b);
            break;

        case PID_O2_WR_B1S1_V:
            out.value    = decodeWidebandLambda(a, b);
            out.auxValue = (8.0f / 65535.0f) * static_cast<float>((static_cast<uint16_t>(c) << 8) | d);
            break;

        case PID_O2_WR_B1S1_I:
            out.value    = decodeWidebandLambda(a, b);
            out.auxValue = (static_cast<float>((static_cast<uint16_t>(c) << 8) | d) / 256.0f) - 128.0f;
            break;

        case PID_CMD_EQUIV_RATIO:
            out.value = decodeCommandedLambda(a, b);
            break;

        default:
            out.valid = false;
            return false;
    }

    return true;
}

bool isPidSupported(uint32_t mask00, uint32_t mask20, uint32_t mask40, uint8_t pid) {
    if (pid == 0x00) return true;
    if (pid >= 0x01 && pid <= 0x20) {
        uint8_t shift = static_cast<uint8_t>(32 - pid);
        return ((mask00 >> shift) & 1UL) != 0;
    }
    if (pid >= 0x21 && pid <= 0x40) {
        if ((mask00 & 1UL) == 0) return false;
        uint8_t shift = static_cast<uint8_t>(32 - (pid - 0x20));
        return ((mask20 >> shift) & 1UL) != 0;
    }
    if (pid >= 0x41 && pid <= 0x60) {
        if ((mask20 & 1UL) == 0) return false;
        uint8_t shift = static_cast<uint8_t>(32 - (pid - 0x40));
        return ((mask40 >> shift) & 1UL) != 0;
    }
    return false;
}

// ============================================================================
// ISO 15765-2 Multi-Frame Reassembler & DTC Parser
// ============================================================================

IsoTpReassembler::IsoTpReassembler() {
    reset(0);
}

void IsoTpReassembler::reset(uint32_t filterEcuId) {
    expectedLen_ = 0;
    receivedLen_ = 0;
    nextSeq_     = 1;
    filterEcuId_ = filterEcuId;
    ecuId_       = 0;
    active_      = false;
    complete_    = false;
}

IsoTpResult IsoTpReassembler::feed(const CanFrame& frame) {
    if (!isObdResponseId(frame.id, frame.extended) || frame.dlc < 2 || frame.dlc > 8) {
        return ISOTP_IGNORED;
    }
    if (filterEcuId_ != 0 && frame.id != filterEcuId_) {
        return ISOTP_IGNORED;
    }

    uint8_t pciType = frame.data[0] & 0xF0;

    if (pciType == 0x00) {
        // Single Frame
        uint8_t sfLen = frame.data[0] & 0x0F;
        if (sfLen == 0 || sfLen > 7 || frame.dlc < static_cast<uint8_t>(sfLen + 1)) {
            return ISOTP_IGNORED;
        }
        memcpy(buf_, &frame.data[1], sfLen);
        expectedLen_ = sfLen;
        receivedLen_ = sfLen;
        ecuId_       = frame.id;
        active_      = false;
        complete_    = true;
        return ISOTP_COMPLETE;
    }

    if (pciType == 0x10) {
        // First Frame
        uint16_t totalLen = (static_cast<uint16_t>(frame.data[0] & 0x0F) << 8) | frame.data[1];
        if (totalLen < 7 || totalLen > MAX_PAYLOAD || frame.dlc < 8) {
            return ISOTP_ERROR;
        }
        memcpy(buf_, &frame.data[2], 6);
        expectedLen_ = totalLen;
        receivedLen_ = 6;
        nextSeq_     = 1;
        ecuId_       = frame.id;
        active_      = true;
        complete_    = false;
        return ISOTP_NEED_FC;
    }

    if (pciType == 0x20 && active_) {
        // Consecutive Frame
        if (frame.id != ecuId_) {
            return ISOTP_IGNORED;
        }
        uint8_t seq = frame.data[0] & 0x0F;
        if (seq != nextSeq_) {
            active_ = false;
            return ISOTP_ERROR;
        }
        nextSeq_ = static_cast<uint8_t>((nextSeq_ + 1) & 0x0F);

        uint16_t remain = expectedLen_ - receivedLen_;
        uint16_t avail  = static_cast<uint16_t>(frame.dlc - 1);
        uint16_t copyN  = (remain < avail) ? remain : avail;
        if (receivedLen_ + copyN > MAX_PAYLOAD) {
            active_ = false;
            return ISOTP_ERROR;
        }
        memcpy(&buf_[receivedLen_], &frame.data[1], copyN);
        receivedLen_ = static_cast<uint16_t>(receivedLen_ + copyN);
        if (receivedLen_ >= expectedLen_) {
            active_   = false;
            complete_ = true;
            return ISOTP_COMPLETE;
        }
        return ISOTP_IN_PROGRESS;
    }

    return ISOTP_IGNORED;
}

bool decodeDtcBytes(uint8_t b0, uint8_t b1, char out[6]) {
    if (b0 == 0 && b1 == 0) {
        out[0] = '\0';
        return false;
    }
    static constexpr char PREFIX[4] = {'P', 'C', 'B', 'U'};
    static constexpr char HEX[17]   = "0123456789ABCDEF";
    out[0] = PREFIX[(b0 >> 6) & 0x03];
    out[1] = static_cast<char>('0' + ((b0 >> 4) & 0x03));
    out[2] = HEX[b0 & 0x0F];
    out[3] = HEX[(b1 >> 4) & 0x0F];
    out[4] = HEX[b1 & 0x0F];
    out[5] = '\0';
    return true;
}

size_t parseDtcPayload(const uint8_t* payload, size_t len, uint8_t expectedRespSvc,
                       DtcCode* outCodes, size_t maxCodes) {
    if (!payload || !outCodes || maxCodes == 0 || len < 2) return 0;
    if (payload[0] != expectedRespSvc) return 0;

    // ISO 15765-4 CAN format: [0x43/0x47, numDtcs, hi1, lo1, hi2, lo2, ...]
    uint8_t declared = payload[1];
    size_t maxPairs  = (len - 2) / 2;
    size_t pairs     = (declared < maxPairs) ? declared : maxPairs;

    size_t found = 0;
    for (size_t i = 0; i < pairs && found < maxCodes; ++i) {
        uint8_t hi = payload[2 + i * 2];
        uint8_t lo = payload[3 + i * 2];
        char code[6];
        if (decodeDtcBytes(hi, lo, code)) {
            memcpy(outCodes[found].code, code, 6);
            ++found;
        }
    }
    return found;
}

ServiceReply classifyServiceReply(const uint8_t* payload, size_t len, uint8_t service) {
    if (!payload || len == 0) return SVC_UNRELATED;
    if (payload[0] == static_cast<uint8_t>(service + 0x40)) {
        // DTC lists must at least carry the count byte
        bool isDtcList = (service == 0x03 || service == 0x07);
        return (isDtcList && len < 2) ? SVC_UNRELATED : SVC_POSITIVE;
    }
    if (payload[0] == 0x7F && len >= 3 && payload[1] == service) {
        return (payload[2] == 0x78) ? SVC_PENDING : SVC_REFUSED;
    }
    return SVC_UNRELATED;
}

const char* dtcDescriptionPl(const char* code) {
    if (!code) return "Nieznany kod bledu";
    struct Entry { const char* c; const char* d; };
    static constexpr Entry TABLE[] = {
        {"P0171", "Za uboga mieszanka - Bank 1 (cyl. 1-3-5)"},
        {"P0172", "Za bogata mieszanka - Bank 1 (cyl. 1-3-5)"},
        {"P0174", "Za uboga mieszanka - Bank 2 (cyl. 2-4-6)"},
        {"P0175", "Za bogata mieszanka - Bank 2 (cyl. 2-4-6)"},
        {"P0300", "Wielokrotne / losowe wypadanie zaplonu"},
        {"P0301", "Wypadanie zaplonu - cylinder 1 (Bank 1)"},
        {"P0302", "Wypadanie zaplonu - cylinder 2 (Bank 2)"},
        {"P0303", "Wypadanie zaplonu - cylinder 3 (Bank 1)"},
        {"P0304", "Wypadanie zaplonu - cylinder 4 (Bank 2)"},
        {"P0305", "Wypadanie zaplonu - cylinder 5 (Bank 1)"},
        {"P0306", "Wypadanie zaplonu - cylinder 6 (Bank 2)"},
        {"P0131", "Sonda O2 B1S1 - niskie napiecie"},
        {"P0132", "Sonda O2 B1S1 - wysokie napiecie"},
        {"P0133", "Sonda O2 B1S1 - wolna reakcja"},
        {"P0135", "Grzalka sondy O2 B1S1 - blad obwodu"},
        {"P0151", "Sonda O2 B2S1 - niskie napiecie"},
        {"P0152", "Sonda O2 B2S1 - wysokie napiecie"},
        {"P0153", "Sonda O2 B2S1 - wolna reakcja"},
        {"P0155", "Grzalka sondy O2 B2S1 - blad obwodu"},
        {"P0420", "Niska wydajnosc katalizatora - Bank 1"},
        {"P0430", "Niska wydajnosc katalizatora - Bank 2"},
        {"P0106", "Czujnik MAP - zakres / wydajnosc"},
        {"P0107", "Czujnik MAP - za niskie napiecie"},
        {"P0108", "Czujnik MAP - za wysokie napiecie"},
        {"P0113", "Czujnik temp. dolotu IAT - za wysokie napiecie"},
        {"P0118", "Czujnik temp. plynu ECT - za wysokie napiecie"},
        {"P0128", "Termostat - temp. plynu ponizej roboczej (3.6 ERB)"},
        {"P0201", "Wtryskiwacz cyl. 1 (Bank 1) - usterka obwodu"},
        {"P0202", "Wtryskiwacz cyl. 2 (Bank 2) - usterka obwodu"},
        {"P0203", "Wtryskiwacz cyl. 3 (Bank 1) - usterka obwodu"},
        {"P0204", "Wtryskiwacz cyl. 4 (Bank 2) - usterka obwodu"},
        {"P0205", "Wtryskiwacz cyl. 5 (Bank 1) - usterka obwodu"},
        {"P0206", "Wtryskiwacz cyl. 6 (Bank 2) - usterka obwodu"},
        {"P0562", "Za niskie napiecie instalacji / akumulatora"},
        {"P2096", "Za uboga mieszanka za katalizatorem - Bank 1"},
        {"P2097", "Za bogata mieszanka za katalizatorem - Bank 1"},
        {"P2098", "Za uboga mieszanka za katalizatorem - Bank 2"},
        {"P2099", "Za bogata mieszanka za katalizatorem - Bank 2"},
    };
    for (const auto& e : TABLE) {
        if (strcmp(code, e.c) == 0) return e.d;
    }
    return "Standardowy kod OBD-II (sprawdz w dokumentacji)";
}

const char* fuelSystemStatusShort(uint8_t status) {
    switch (status) {
        case FUEL_SYS_MOTOR_OFF:         return "OFF";
        case FUEL_SYS_OPEN_LOOP_COLD:    return "OL-ZIMNY";
        case FUEL_SYS_CLOSED_LOOP:       return "CLOSED";
        case FUEL_SYS_OPEN_LOOP_LOAD:    return "OL-OBC";
        case FUEL_SYS_OPEN_LOOP_FAULT:   return "OL-BLAD";
        case FUEL_SYS_CLOSED_LOOP_FAULT: return "CL-BLAD";
        default:                         return "NIEZN";
    }
}

const char* fuelSystemStatusDescPl(uint8_t status) {
    switch (status) {
        case FUEL_SYS_MOTOR_OFF:         return "Silnik wylaczony";
        case FUEL_SYS_OPEN_LOOP_COLD:    return "Petla otwarta (zimny silnik)";
        case FUEL_SYS_CLOSED_LOOP:       return "Petla zamknieta (sondy O2 aktywne)";
        case FUEL_SYS_OPEN_LOOP_LOAD:    return "Petla otwarta (obciazenie / odciecie)";
        case FUEL_SYS_OPEN_LOOP_FAULT:   return "Petla otwarta (blad ukladu)";
        case FUEL_SYS_CLOSED_LOOP_FAULT: return "Petla zamknieta (blad sondy O2)";
        default:                         return "Nieznany status ukladu";
    }
}

bool isClosedLoopStatus(uint8_t status) {
    return (status == FUEL_SYS_CLOSED_LOOP || status == FUEL_SYS_CLOSED_LOOP_FAULT);
}

bool isOpenLoopStatus(uint8_t status) {
    return (status == FUEL_SYS_OPEN_LOOP_COLD ||
            status == FUEL_SYS_OPEN_LOOP_LOAD ||
            status == FUEL_SYS_OPEN_LOOP_FAULT);
}

} // namespace obd
