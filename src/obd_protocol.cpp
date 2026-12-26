#include "obd_protocol.h"

namespace obd {

CanFrame buildMode01Request(uint8_t pid, bool extended29) {
    CanFrame f{};
    f.id       = extended29 ? CAN_REQ_ID_29BIT : CAN_REQ_ID_11BIT;
    f.extended = extended29;
    f.dlc      = 8;
    f.data[0]  = 0x02; // ISO-TP Single Frame, 2 payload bytes
    f.data[1]  = 0x01; // Mode 01: Show current data
    f.data[2]  = pid;
    f.data[3]  = 0x55; // Standard ISO 15765-4 padding
    f.data[4]  = 0x55;
    f.data[5]  = 0x55;
    f.data[6]  = 0x55;
    f.data[7]  = 0x55;
    return f;
}

CanFrame buildPcmMode01Request(uint8_t pid) {
    CanFrame f = buildMode01Request(pid, false);
    f.id = CAN_REQ_PCM_11BIT; // Direct request to PCM (0x7E0 -> 0x7E8)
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

    // ISO-TP Single Frame check: high nibble must be 0x0
    uint8_t pciType = frame.data[0] & 0xF0;
    uint8_t sfLen   = frame.data[0] & 0x0F;
    if (pciType != 0x00 || sfLen < 3 || sfLen > 7) {
        return false;
    }
    if (frame.dlc < static_cast<uint8_t>(sfLen + 1)) {
        return false;
    }

    // Mode 01 positive response = 0x41, followed by PID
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
            out.value = decodeO2Voltage(a);
            // Byte B = 0xFF means sensor is not used in trim calculation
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
