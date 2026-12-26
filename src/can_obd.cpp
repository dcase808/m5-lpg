#include "can_obd.h"

#include <Arduino.h>
#include <driver/twai.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Speeds tried in AUTO mode
static constexpr uint32_t LISTEN_BAUDS[2]  = {500, 250};
static constexpr uint32_t LISTEN_MS        = 300;
static constexpr uint32_t BAUD_FORGET_MS   = 30000; // Silent bus this long -> detect speed again
static constexpr uint32_t DTC_REPLY_MS     = 450;
static constexpr uint32_t DTC_PENDING_MS   = 5000;  // After "response pending" (7F xx 78)

CanObd::CanObd()
    : pendingDtcCmd_(DTC_CMD_NONE),
      state_(ST_STOPPED),
      driverInstalled_(false),
      demoMode_(false),
      demoDtcCleared_(false),
      fuelMode_(fuel::FUEL_LPG),
      useDirectPcm11_(false),
      txPin_(PIN_CAN_TX_DEFAULT),
      rxPin_(PIN_CAN_RX_DEFAULT),
      currentBaudKbps_(500),
      currentExtended_(false),
      probeCount_(0),
      probeIdx_(0),
      probeAttempts_(0),
      listenOnly_(false),
      listenIdx_(0),
      noisyBauds_(0),
      confirmedBaudKbps_(0),
      lastFrameMs_(0),
      dtcTimeoutMs_(DTC_REPLY_MS),
      mask00_(0),
      mask20_(0),
      mask40_(0),
      fastCount_(0),
      medCount_(0),
      slowCount_(0),
      tier_(0),
      tierIdx_(0),
      cycleCount_(0),
      activePid_(0),
      stateTsMs_(0),
      lastValidRxMs_(0),
      lastHealthMs_(0),
      demoStartMs_(0),
      lastDemoTickMs_(0),
      consecutiveTimeouts_(0) {
    setDefaultSettings(settings_);
    memset(&data_, 0, sizeof(data_));
    data_.fuelMode = fuelMode_;
    setStatus("Inicjalizacja CAN...");
    resetDtc();
}

void CanObd::resetDtc() {
    memset(&dtc_, 0, sizeof(dtc_));
    pendingDtcCmd_ = DTC_CMD_NONE;
    setDtcMessage("Kliknij Odczytaj aby zeskanowac ECU");
}

// Ends a queued / running DTC command, so it cannot fire later after a reconnect
void CanObd::failDtc(const char* text) {
    if (!dtc_.busy) return;
    pendingDtcCmd_ = DTC_CMD_NONE;
    dtc_.busy      = false;
    setDtcMessage(text);
}

// Forget measured values (keeps counters) so stale readings are never logged after a reconnect
void CanObd::clearLiveData() {
    uint32_t tx = data_.txFrames, rx = data_.rxFrames, err = data_.canErrors;
    memset(&data_, 0, sizeof(data_));
    data_.txFrames       = tx;
    data_.rxFrames       = rx;
    data_.canErrors      = err;
    data_.fuelMode       = fuelMode_;
    data_.activeBaudKbps = currentBaudKbps_;
    useDirectPcm11_      = false;
}

void CanObd::setStatus(const char* text) {
    strncpy(statusText_, text, sizeof(statusText_) - 1);
    statusText_[sizeof(statusText_) - 1] = '\0';
}

void CanObd::setDtcMessage(const char* text) {
    strncpy(dtc_.message, text, sizeof(dtc_.message) - 1);
    dtc_.message[sizeof(dtc_.message) - 1] = '\0';
}

void CanObd::setFuelMode(fuel::FuelMode mode) {
    fuelMode_      = mode;
    data_.fuelMode = mode;
}

bool CanObd::requestDtcScan() {
    if (demoMode_) {
        dtc_.busy         = false;
        dtc_.hasResult    = true;
        dtc_.storedOk     = true;
        dtc_.pendingOk    = true;
        dtc_.storedCount  = 0;
        dtc_.pendingCount = 0;
        if (!demoDtcCleared_) {
            strncpy(dtc_.stored[0].code, "P0174", 6);
            dtc_.storedCount = 1;
            strncpy(dtc_.pending[0].code, "P0304", 6);
            dtc_.pendingCount = 1;
            setDtcMessage("DEMO: znaleziono 1 zapisany, 1 oczekujacy");
        } else {
            setDtcMessage("DEMO: brak bledow DTC (skasowane)");
        }
        return true;
    }

    if (!data_.ecuConnected) {
        dtc_.busy = false;
        setDtcMessage("Brak polaczenia z ECU (wlacz zaplon)");
        return false;
    }

    pendingDtcCmd_ = DTC_CMD_SCAN;
    dtc_.busy      = true;
    setDtcMessage("Odczytywanie bledow (Mode 03 / 07)...");
    return true;
}

bool CanObd::requestDtcClear() {
    if (demoMode_) {
        demoDtcCleared_   = true;
        dtc_.busy         = false;
        dtc_.hasResult    = true;
        dtc_.storedCount  = 0;
        dtc_.pendingCount = 0;
        dtc_.storedOk     = true;
        dtc_.pendingOk    = true;
        setDtcMessage("DEMO: bledy DTC skasowane (Mode 04)");
        return true;
    }

    if (!data_.ecuConnected) {
        dtc_.busy = false;
        setDtcMessage("Brak polaczenia z ECU (wlacz zaplon)");
        return false;
    }

    pendingDtcCmd_ = DTC_CMD_CLEAR;
    dtc_.busy      = true;
    setDtcMessage("Kasowanie bledow DTC (Mode 04)...");
    return true;
}

bool CanObd::begin(const AppSettings& settings) {
    return reconfigure(settings);
}

bool CanObd::reconfigure(const AppSettings& settings) {
    settings_ = settings;
    txPin_    = settings_.swapCanPins ? PIN_CAN_RX_DEFAULT : PIN_CAN_TX_DEFAULT;
    rxPin_    = settings_.swapCanPins ? PIN_CAN_TX_DEFAULT : PIN_CAN_RX_DEFAULT;

    stopTwai();

    bool keepDemo = demoMode_;
    memset(&data_, 0, sizeof(data_));
    data_.demoMode  = keepDemo;
    data_.fuelMode  = fuelMode_;
    useDirectPcm11_ = false;
    failDtc("Przerwano (zmiana ustawien CAN)");

    mask00_ = 0;
    mask20_ = 0;
    mask40_ = 0;
    consecutiveTimeouts_ = 0;
    buildProbeList();
    confirmedBaudKbps_ = 0;
    noisyBauds_        = 0;

    if (demoMode_) {
        setStatus("Tryb DEMO (3.6 ERB V6)");
        return true;
    }

    if (probeCount_ == 0) {
        setStatus("Brak profilu CAN");
        state_ = ST_STOPPED;
        return false;
    }

    startProbing(millis());
    if (!driverInstalled_) {
        setStatus("Blad sterownika TWAI");
        state_ = ST_STOPPED;
        return false;
    }
    return true;
}

void CanObd::stop() {
    stopTwai();
    state_             = ST_STOPPED;
    data_.ecuConnected = false;
    setStatus("CAN zatrzymany");
}

void CanObd::setDemoMode(bool enabled) {
    if (demoMode_ == enabled) return;
    demoMode_ = enabled;

    if (demoMode_) {
        stopTwai();
        memset(&data_, 0, sizeof(data_));
        demoDtcCleared_      = false;
        resetDtc();
        data_.demoMode       = true;
        data_.ecuConnected   = true;
        data_.fuelMode       = fuelMode_;
        data_.activeBaudKbps = 500;
        data_.primaryEcuId   = 0x7E8;
        demoStartMs_         = millis();
        lastDemoTickMs_      = 0;
        setStatus("Tryb DEMO (3.6 ERB V6)");
    } else {
        resetDtc(); // Demo codes must not look like real ones
        reconfigure(settings_);
    }
}

void CanObd::buildProbeList() {
    probeCount_ = 0;
    uint32_t bauds[2];
    uint8_t baudCnt = 0;
    switch (settings_.canBaudMode) {
        case CAN_BAUD_500K: bauds[baudCnt++] = 500; break;
        case CAN_BAUD_250K: bauds[baudCnt++] = 250; break;
        case CAN_BAUD_125K: bauds[baudCnt++] = 125; break;
        case CAN_BAUD_AUTO:
        default:
            bauds[baudCnt++] = 500;
            bauds[baudCnt++] = 250;
            break;
    }

    bool extOpts[2];
    uint8_t extCnt = 0;
    switch (settings_.canIdMode) {
        case CAN_ID_11BIT: extOpts[extCnt++] = false; break;
        case CAN_ID_29BIT: extOpts[extCnt++] = true; break;
        case CAN_ID_AUTO:
        default:
            extOpts[extCnt++] = false;
            extOpts[extCnt++] = true;
            break;
    }

    for (uint8_t b = 0; b < baudCnt && probeCount_ < 4; ++b) {
        for (uint8_t e = 0; e < extCnt && probeCount_ < 4; ++e) {
            probes_[probeCount_++] = {bauds[b], extOpts[e]};
        }
    }
}

bool CanObd::startTwai(uint32_t baudKbps, bool listenOnly) {
    stopTwai();

    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(
        static_cast<gpio_num_t>(txPin_),
        static_cast<gpio_num_t>(rxPin_),
        listenOnly ? TWAI_MODE_LISTEN_ONLY : TWAI_MODE_NORMAL
    );
    g_config.rx_queue_len = 32;
    g_config.tx_queue_len = 12;

    twai_timing_config_t t_config;
    if (baudKbps == 250) {
        t_config = TWAI_TIMING_CONFIG_250KBITS();
    } else if (baudKbps == 125) {
        t_config = TWAI_TIMING_CONFIG_125KBITS();
    } else {
        t_config = TWAI_TIMING_CONFIG_500KBITS();
        baudKbps = 500;
    }

    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
        driverInstalled_ = false;
        return false;
    }
    if (twai_start() != ESP_OK) {
        twai_driver_uninstall();
        driverInstalled_ = false;
        return false;
    }

    driverInstalled_     = true;
    listenOnly_          = listenOnly;
    currentBaudKbps_     = baudKbps;
    data_.activeBaudKbps = baudKbps;
    return true;
}

void CanObd::stopTwai() {
    if (!driverInstalled_) return;
    twai_stop();
    twai_driver_uninstall();
    driverInstalled_ = false;
}

bool CanObd::sendFrame(const obd::CanFrame& frame) {
    if (!driverInstalled_ || listenOnly_) return false;

    twai_message_t msg{};
    msg.identifier       = frame.id;
    msg.extd             = frame.extended ? 1 : 0;
    msg.rtr              = 0;
    msg.data_length_code = frame.dlc;
    memcpy(msg.data, frame.data, 8);

    esp_err_t err = twai_transmit(&msg, pdMS_TO_TICKS(15));
    if (err == ESP_OK) {
        data_.txFrames++;
        return true;
    }
    data_.canErrors++;
    return false;
}

bool CanObd::readFrame(obd::CanFrame& out) {
    if (!driverInstalled_) return false;

    twai_message_t msg{};
    if (twai_receive(&msg, 0) != ESP_OK) {
        return false;
    }
    // Any frame with a valid CRC proves the bus speed
    confirmedBaudKbps_ = currentBaudKbps_;
    lastFrameMs_       = millis();
    if (msg.rtr) {
        return false;
    }
    out.id       = msg.identifier;
    out.extended = (msg.extd != 0);
    out.dlc      = msg.data_length_code;
    if (out.dlc > 8) out.dlc = 8;
    memcpy(out.data, msg.data, out.dlc);
    data_.rxFrames++;
    return true;
}

void CanObd::checkBusHealth(uint32_t nowMs) {
    if (!driverInstalled_ || nowMs - lastHealthMs_ < 500) return;
    lastHealthMs_ = nowMs;

    twai_status_info_t info{};
    if (twai_get_status_info(&info) != ESP_OK) return;

    if (info.state == TWAI_STATE_BUS_OFF) {
        data_.canErrors++;
        clearLiveData();
        failDtc("Przerwano: blad magistrali CAN");
        setStatus("CAN Bus-Off - restart...");
        twai_initiate_recovery();
        state_     = ST_RECOVERY;
        stateTsMs_ = nowMs;
    } else if (state_ == ST_RECOVERY && info.state == TWAI_STATE_STOPPED) {
        stopTwai();
        startProbing(nowMs);
    }
}

// Transmitting at the wrong speed on a live bus causes error frames for the whole car.
// AUTO therefore listens first, and only transmits at a speed that is not contradicted.
void CanObd::startProbing(uint32_t nowMs) {
    if (confirmedBaudKbps_ != 0 && nowMs - lastFrameMs_ > BAUD_FORGET_MS &&
        nowMs - lastFrameMs_ < 0x80000000UL) {
        confirmedBaudKbps_ = 0;
    }
    if (settings_.canBaudMode == CAN_BAUD_AUTO && confirmedBaudKbps_ == 0) {
        noisyBauds_ = 0;
        beginListen(0, nowMs);
        return;
    }
    selectProbe(nextProbe(0), nowMs);
}

void CanObd::beginListen(uint8_t idx, uint32_t nowMs) {
    listenIdx_ = idx;
    startTwai(LISTEN_BAUDS[idx], true);
    char msg[48];
    snprintf(msg, sizeof(msg), "Nasluch CAN (%luk)", static_cast<unsigned long>(LISTEN_BAUDS[idx]));
    setStatus(msg);
    state_     = ST_LISTEN;
    stateTsMs_ = nowMs;
}

uint8_t CanObd::nextProbe(uint8_t from) const {
    for (uint8_t i = from; i < probeCount_; ++i) {
        uint32_t baud = probes_[i].baudKbps;
        if (settings_.canBaudMode != CAN_BAUD_AUTO) return i;
        if (confirmedBaudKbps_ != 0) {
            if (baud == confirmedBaudKbps_) return i;
            continue;
        }
        uint8_t bit = (baud == LISTEN_BAUDS[0]) ? 1 : 2;
        if ((noisyBauds_ & bit) == 0) return i;
    }
    return probeCount_;
}

void CanObd::selectProbe(uint8_t idx, uint32_t nowMs) {
    if (idx >= probeCount_) {
        beginListen(0, nowMs); // Traffic present but speed not recognised: keep listening
        return;
    }
    probeIdx_        = idx;
    probeAttempts_   = 0;
    currentExtended_ = probes_[idx].extended;
    uint32_t baud    = probes_[idx].baudKbps;
    if (!driverInstalled_ || listenOnly_ || baud != currentBaudKbps_) {
        startTwai(baud);
        currentBaudKbps_ = baud;
    }
    char msg[48];
    snprintf(msg, sizeof(msg), "Szukam ECU (%luk %s)",
             static_cast<unsigned long>(currentBaudKbps_),
             currentExtended_ ? "29b" : "11b");
    setStatus(msg);
    state_     = ST_PROBE_SEND;
    stateTsMs_ = nowMs;
}

void CanObd::buildPollSchedule() {
    fastCount_ = 0;
    medCount_  = 0;
    slowCount_ = 0;

    auto addFast = [&](uint8_t pid) {
        if (fastCount_ < MAX_POLL_PIDS && obd::isPidSupported(mask00_, mask20_, mask40_, pid)) {
            fastPids_[fastCount_++] = pid;
        }
    };
    auto addMed = [&](uint8_t pid) {
        if (medCount_ < MAX_POLL_PIDS && obd::isPidSupported(mask00_, mask20_, mask40_, pid)) {
            medPids_[medCount_++] = pid;
        }
    };
    auto addSlow = [&](uint8_t pid) {
        if (slowCount_ < MAX_POLL_PIDS && obd::isPidSupported(mask00_, mask20_, mask40_, pid)) {
            slowPids_[slowCount_++] = pid;
        }
    };

    // High-priority V6 3.6 ERB + STAG 300-6 QMAX PLUS PIDs
    addFast(obd::PID_STFT_B1);
    addFast(obd::PID_LTFT_B1);
    addFast(obd::PID_STFT_B2);
    addFast(obd::PID_LTFT_B2);
    addFast(obd::PID_MAP);
    addFast(obd::PID_RPM);
    addFast(obd::PID_FUEL_SYS_STATUS);
    addFast(obd::PID_O2_B1S1);
    addFast(obd::PID_O2_B2S1);

    if (!obd::isPidSupported(mask00_, mask20_, mask40_, obd::PID_O2_B1S1)) {
        if (obd::isPidSupported(mask00_, mask20_, mask40_, obd::PID_O2_WR_B1S1_I)) {
            addFast(obd::PID_O2_WR_B1S1_I);
        } else if (obd::isPidSupported(mask00_, mask20_, mask40_, obd::PID_O2_WR_B1S1_V)) {
            addFast(obd::PID_O2_WR_B1S1_V);
        }
    }

    // Medium-rate driving & diagnostics context
    addMed(obd::PID_THROTTLE);
    addMed(obd::PID_TIMING_ADV);
    addMed(obd::PID_ENGINE_LOAD);
    addMed(obd::PID_SPEED);
    addMed(obd::PID_MAF);
    addMed(obd::PID_CMD_EQUIV_RATIO);

    // Slow-rate temperatures & PCM voltage
    addSlow(obd::PID_COOLANT_TEMP);
    addSlow(obd::PID_CTRL_VOLT);
    addSlow(obd::PID_IAT);

    if (fastCount_ == 0) {
        fastPids_[fastCount_++] = obd::PID_STFT_B1;
        fastPids_[fastCount_++] = obd::PID_LTFT_B1;
        fastPids_[fastCount_++] = obd::PID_STFT_B2;
        fastPids_[fastCount_++] = obd::PID_LTFT_B2;
        fastPids_[fastCount_++] = obd::PID_MAP;
        fastPids_[fastCount_++] = obd::PID_RPM;
        fastPids_[fastCount_++] = obd::PID_FUEL_SYS_STATUS;
    }

    tier_       = 0;
    tierIdx_    = 0;
    cycleCount_ = 0;
}

void CanObd::applyDecodedPid(const obd::DecodedPid& dec, uint32_t nowMs) {
    if (data_.primaryEcuId == 0) {
        data_.primaryEcuId = dec.ecuId;
    } else if (dec.ecuId != data_.primaryEcuId) {
        bool isEnginePcm = (!currentExtended_ && dec.ecuId == 0x7E8UL);
        bool isFuelTrim  = (dec.pid == obd::PID_STFT_B1 || dec.pid == obd::PID_LTFT_B1);
        if (isEnginePcm && isFuelTrim) {
            data_.primaryEcuId = dec.ecuId;
            useDirectPcm11_    = true;
        } else {
            return;
        }
    }

    data_.ecuConnected   = true;
    data_.fuelMode       = fuelMode_;
    data_.lastUpdateMs   = nowMs;
    lastValidRxMs_       = nowMs;
    consecutiveTimeouts_ = 0;

    switch (dec.pid) {
        case obd::PID_FUEL_SYS_STATUS:
            data_.fuelStatus1   = static_cast<uint8_t>(dec.value);
            data_.fuelStatus2   = static_cast<uint8_t>(dec.auxValue);
            data_.hasFuelStatus = true;
            break;
        case obd::PID_STFT_B1:
            data_.stft1    = dec.value;
            data_.hasStft1 = true;
            break;
        case obd::PID_LTFT_B1:
            data_.ltft1    = dec.value;
            data_.hasLtft1 = true;
            break;
        case obd::PID_STFT_B2:
            data_.stft2    = dec.value;
            data_.hasStft2 = true;
            break;
        case obd::PID_LTFT_B2:
            data_.ltft2    = dec.value;
            data_.hasLtft2 = true;
            break;
        case obd::PID_O2_B1S1:
            data_.o2B1S1V   = dec.value;
            data_.hasO2B1S1 = true;
            break;
        case obd::PID_O2_B2S1:
            data_.o2B2S1V   = dec.value;
            data_.hasO2B2S1 = true;
            break;
        case obd::PID_RPM:
            data_.rpm    = dec.value;
            data_.hasRpm = true;
            break;
        case obd::PID_MAP:
            data_.mapKpa = dec.value;
            data_.hasMap = true;
            break;
        case obd::PID_ENGINE_LOAD:
            data_.loadPct = dec.value;
            data_.hasLoad = true;
            break;
        case obd::PID_SPEED:
            data_.speedKmh = dec.value;
            data_.hasSpeed = true;
            break;
        case obd::PID_TIMING_ADV:
            data_.timingDeg = dec.value;
            data_.hasTiming = true;
            break;
        case obd::PID_CTRL_VOLT:
            data_.ctrlVoltV   = dec.value;
            data_.hasCtrlVolt = true;
            break;
        case obd::PID_MAF:
            data_.mafGs  = dec.value;
            data_.hasMaf = true;
            break;
        case obd::PID_THROTTLE:
            data_.throttlePct = dec.value;
            data_.hasThrottle = true;
            break;
        case obd::PID_COOLANT_TEMP:
            data_.coolantC   = dec.value;
            data_.hasCoolant = true;
            break;
        case obd::PID_IAT:
            data_.iatC   = dec.value;
            data_.hasIat = true;
            break;
        case obd::PID_O2_WR_B1S1_V:
        case obd::PID_O2_WR_B1S1_I:
            data_.lambda            = dec.value;
            data_.hasWidebandLambda = true;
            break;
        case obd::PID_CMD_EQUIV_RATIO:
            data_.cmdLambda    = dec.value;
            data_.hasCmdLambda = true;
            break;
        default:
            break;
    }
}

void CanObd::update(uint32_t nowMs) {
    if (demoMode_) {
        updateDemoSimulation(nowMs);
        return;
    }

    if (state_ == ST_STOPPED) {
        return;
    }

    checkBusHealth(nowMs);
    if (state_ == ST_RECOVERY) {
        return;
    }

    auto makeReq = [&](uint8_t pid) -> obd::CanFrame {
        if (useDirectPcm11_ && !currentExtended_) {
            return obd::buildPcmMode01Request(pid);
        }
        return obd::buildMode01Request(pid, currentExtended_);
    };

    auto drainForPid = [&](uint8_t expectedPid, obd::DecodedPid& found, bool preferEnginePcm) -> bool {
        obd::CanFrame rx{};
        bool gotAny = false;
        obd::DecodedPid best{};
        for (int i = 0; i < 16; ++i) {
            if (!readFrame(rx)) break;
            obd::DecodedPid cand{};
            if (obd::parseMode01Response(rx, expectedPid, cand)) {
                if (data_.primaryEcuId != 0 && cand.ecuId != data_.primaryEcuId &&
                    !(preferEnginePcm && !currentExtended_ && cand.ecuId == 0x7E8UL)) {
                    continue;
                }
                best   = cand;
                gotAny = true;
                if (!preferEnginePcm || cand.ecuId == 0x7E8UL || cand.ecuId == data_.primaryEcuId) {
                    break;
                }
            }
        }
        if (gotAny) {
            found = best;
        }
        return gotAny;
    };

    auto pumpIsoTp = [&]() -> obd::IsoTpResult {
        obd::CanFrame rx{};
        for (int i = 0; i < 16; ++i) {
            if (!readFrame(rx)) break;
            obd::IsoTpResult res = isotp_.feed(rx);
            if (res == obd::ISOTP_NEED_FC) {
                sendFrame(obd::buildFlowControl(isotp_.ecuId(), currentExtended_));
                stateTsMs_ = nowMs;
            } else if (res == obd::ISOTP_COMPLETE || res == obd::ISOTP_ERROR) {
                return res;
            } else if (res == obd::ISOTP_IN_PROGRESS) {
                stateTsMs_ = nowMs;
            }
        }
        return obd::ISOTP_IGNORED;
    };

    auto sendService = [&](uint8_t service) {
        isotp_.reset(data_.primaryEcuId);
        dtcTimeoutMs_ = DTC_REPLY_MS;
        stateTsMs_    = nowMs;
        sendFrame(obd::buildServiceRequest(service, currentExtended_, useDirectPcm11_));
    };

    enum WaitResult : uint8_t { W_WAITING, W_POSITIVE, W_REFUSED, W_FAILED };
    auto waitService = [&](uint8_t service) -> WaitResult {
        obd::IsoTpResult res = pumpIsoTp();
        if (res == obd::ISOTP_ERROR) return W_FAILED;
        if (res == obd::ISOTP_COMPLETE) {
            obd::ServiceReply reply = obd::classifyServiceReply(isotp_.payload(), isotp_.length(), service);
            if (reply != obd::SVC_UNRELATED) lastValidRxMs_ = nowMs;
            if (reply == obd::SVC_POSITIVE) return W_POSITIVE;
            if (reply == obd::SVC_REFUSED) return W_REFUSED;
            if (reply == obd::SVC_PENDING) {
                dtcTimeoutMs_ = DTC_PENDING_MS;
                stateTsMs_    = nowMs;
            }
            isotp_.reset(data_.primaryEcuId);
        }
        return (nowMs - stateTsMs_ >= dtcTimeoutMs_) ? W_FAILED : W_WAITING;
    };

    switch (state_) {
        case ST_LISTEN: {
            obd::CanFrame rx{};
            for (int i = 0; i < 16 && readFrame(rx); ++i) {}
            if (confirmedBaudKbps_ != 0) {
                selectProbe(nextProbe(0), nowMs);
                return;
            }
            if (nowMs - stateTsMs_ < LISTEN_MS) return;

            twai_status_info_t info{};
            if (driverInstalled_ && twai_get_status_info(&info) == ESP_OK && info.bus_error_count > 0) {
                noisyBauds_ |= static_cast<uint8_t>(1U << listenIdx_);
            }
            if (listenIdx_ == 0) {
                beginListen(1, nowMs);
            } else if (nextProbe(0) < probeCount_) {
                selectProbe(nextProbe(0), nowMs);
            } else {
                startProbing(nowMs);
            }
            break;
        }

        case ST_PROBE_SEND: {
            if (nowMs - stateTsMs_ < 120) return;
            if (!driverInstalled_) startTwai(currentBaudKbps_);
            obd::CanFrame req = (!currentExtended_ && (probeAttempts_ % 2 == 0))
                                    ? obd::buildPcmMode01Request(obd::PID_SUPPORTED_00)
                                    : obd::buildMode01Request(obd::PID_SUPPORTED_00, currentExtended_);
            sendFrame(req);
            activePid_ = obd::PID_SUPPORTED_00;
            state_     = ST_PROBE_WAIT;
            stateTsMs_ = nowMs;
            break;
        }

        case ST_PROBE_WAIT: {
            obd::DecodedPid dec{};
            if (drainForPid(obd::PID_SUPPORTED_00, dec, true)) {
                mask00_            = dec.rawMask;
                data_.extendedId   = currentExtended_;
                data_.primaryEcuId = dec.ecuId;
                useDirectPcm11_    = (!currentExtended_ && dec.ecuId == 0x7E8UL);
                data_.ecuConnected = true;
                data_.fuelMode     = fuelMode_;
                data_.lastUpdateMs = nowMs;
                lastValidRxMs_     = nowMs;

                char msg[48];
                snprintf(msg, sizeof(msg), "PCM OK (%luk %s 0x%lX)",
                         static_cast<unsigned long>(currentBaudKbps_),
                         currentExtended_ ? "29b" : "11b",
                         static_cast<unsigned long>(dec.ecuId));
                setStatus(msg);

                if ((mask00_ & 1UL) != 0) {
                    state_ = ST_DISCOVER_20_SEND;
                } else {
                    buildPollSchedule();
                    state_ = ST_POLL_SEND;
                }
                stateTsMs_ = nowMs;
                return;
            }

            if (nowMs - stateTsMs_ >= 240) {
                probeAttempts_++;
                if (probeAttempts_ >= 2) {
                    uint8_t next = nextProbe(probeIdx_ + 1);
                    if (next < probeCount_) {
                        selectProbe(next, nowMs);
                    } else {
                        startProbing(nowMs);
                    }
                    return;
                }
                state_     = ST_PROBE_SEND;
                stateTsMs_ = nowMs;
            }
            break;
        }

        case ST_DISCOVER_20_SEND: {
            sendFrame(makeReq(obd::PID_SUPPORTED_20));
            state_     = ST_DISCOVER_20_WAIT;
            stateTsMs_ = nowMs;
            break;
        }

        case ST_DISCOVER_20_WAIT: {
            obd::DecodedPid dec{};
            if (drainForPid(obd::PID_SUPPORTED_20, dec, false)) {
                mask20_ = dec.rawMask;
                if ((mask20_ & 1UL) != 0) {
                    state_ = ST_DISCOVER_40_SEND;
                } else {
                    buildPollSchedule();
                    state_ = ST_POLL_SEND;
                }
                stateTsMs_ = nowMs;
                return;
            }
            if (nowMs - stateTsMs_ >= 150) {
                buildPollSchedule();
                state_     = ST_POLL_SEND;
                stateTsMs_ = nowMs;
            }
            break;
        }

        case ST_DISCOVER_40_SEND: {
            sendFrame(makeReq(obd::PID_SUPPORTED_40));
            state_     = ST_DISCOVER_40_WAIT;
            stateTsMs_ = nowMs;
            break;
        }

        case ST_DISCOVER_40_WAIT: {
            obd::DecodedPid dec{};
            if (drainForPid(obd::PID_SUPPORTED_40, dec, false)) {
                mask40_ = dec.rawMask;
                buildPollSchedule();
                state_     = ST_POLL_SEND;
                stateTsMs_ = nowMs;
                return;
            }
            if (nowMs - stateTsMs_ >= 150) {
                buildPollSchedule();
                state_     = ST_POLL_SEND;
                stateTsMs_ = nowMs;
            }
            break;
        }

        case ST_POLL_SEND: {
            // Handle queued DTC scan/clear cleanly between PID requests
            if (pendingDtcCmd_ == DTC_CMD_SCAN) {
                pendingDtcCmd_ = DTC_CMD_NONE;
                state_         = ST_DTC_M03_SEND;
                stateTsMs_     = nowMs;
                return;
            }
            if (pendingDtcCmd_ == DTC_CMD_CLEAR) {
                pendingDtcCmd_ = DTC_CMD_NONE;
                state_         = ST_DTC_CLR_SEND;
                stateTsMs_     = nowMs;
                return;
            }

            uint32_t paceMs = settings_.turboObd ? 2 : 5;
            if (nowMs - stateTsMs_ < paceMs) return;

            uint32_t medEvery  = settings_.turboObd ? 6 : 2;
            uint32_t slowEvery = settings_.turboObd ? 25 : 10;

            uint8_t nextPid = 0;
            if (tier_ == 0) {
                nextPid = fastPids_[tierIdx_++];
                if (tierIdx_ >= fastCount_) {
                    tierIdx_ = 0;
                    cycleCount_++;
                    if (medCount_ > 0 && (cycleCount_ % medEvery == 0)) {
                        tier_ = 1;
                    } else if (slowCount_ > 0 && (cycleCount_ % slowEvery == 0)) {
                        tier_ = 2;
                    }
                }
            } else if (tier_ == 1) {
                nextPid = medPids_[tierIdx_++];
                if (tierIdx_ >= medCount_) {
                    tierIdx_ = 0;
                    if (slowCount_ > 0 && (cycleCount_ % slowEvery == 0)) {
                        tier_ = 2;
                    } else {
                        tier_ = 0;
                    }
                }
            } else {
                nextPid = slowPids_[tierIdx_++];
                if (tierIdx_ >= slowCount_) {
                    tierIdx_ = 0;
                    tier_    = 0;
                }
            }

            activePid_ = nextPid;
            sendFrame(makeReq(activePid_));
            state_     = ST_POLL_WAIT;
            stateTsMs_ = nowMs;
            break;
        }

        case ST_POLL_WAIT: {
            obd::DecodedPid dec{};
            if (drainForPid(activePid_, dec, false)) {
                applyDecodedPid(dec, nowMs);
                state_     = ST_POLL_SEND;
                stateTsMs_ = nowMs;
                return;
            }

            uint32_t toMs = settings_.turboObd ? 55 : 70;
            if (nowMs - stateTsMs_ >= toMs) {
                consecutiveTimeouts_++;
                if (nowMs - lastValidRxMs_ > 3500 || consecutiveTimeouts_ > 24) {
                    clearLiveData();
                    consecutiveTimeouts_ = 0;
                    failDtc("Przerwano: utracono polaczenie z ECU");
                    startProbing(nowMs);
                    return;
                }
                state_     = ST_POLL_SEND;
                stateTsMs_ = nowMs;
            }
            break;
        }

        case ST_DTC_M03_SEND: {
            dtc_.storedCount  = 0;
            dtc_.pendingCount = 0;
            dtc_.storedOk     = false;
            dtc_.pendingOk    = false;
            sendService(0x03);
            state_ = ST_DTC_M03_WAIT;
            break;
        }

        case ST_DTC_M03_WAIT: {
            WaitResult res = waitService(0x03);
            if (res == W_WAITING) return;
            if (res == W_POSITIVE) {
                dtc_.storedCount = static_cast<uint8_t>(
                    obd::parseDtcPayload(isotp_.payload(), isotp_.length(), 0x43, dtc_.stored, obd::MAX_DTCS));
                dtc_.storedOk = true;
            }
            // Still try Mode 07 pending DTCs even if Mode 03 failed
            state_     = ST_DTC_M07_SEND;
            stateTsMs_ = nowMs;
            break;
        }

        case ST_DTC_M07_SEND: {
            sendService(0x07);
            state_ = ST_DTC_M07_WAIT;
            break;
        }

        case ST_DTC_M07_WAIT: {
            WaitResult res = waitService(0x07);
            if (res == W_WAITING) return;
            if (res == W_POSITIVE) {
                dtc_.pendingCount = static_cast<uint8_t>(
                    obd::parseDtcPayload(isotp_.payload(), isotp_.length(), 0x47, dtc_.pending, obd::MAX_DTCS));
                dtc_.pendingOk = true;
            }
            dtc_.busy      = false;
            dtc_.hasResult = true;
            char msg[64];
            if (dtc_.storedOk && dtc_.pendingOk) {
                snprintf(msg, sizeof(msg), "Odczytano: %u zapisanych, %u oczekujacych",
                         static_cast<unsigned>(dtc_.storedCount),
                         static_cast<unsigned>(dtc_.pendingCount));
            } else {
                snprintf(msg, sizeof(msg), "ODCZYT NIEPELNY: Mode 03 %s, Mode 07 %s",
                         dtc_.storedOk ? "OK" : "brak", dtc_.pendingOk ? "OK" : "brak");
            }
            setDtcMessage(msg);
            state_     = ST_POLL_SEND;
            stateTsMs_ = nowMs;
            break;
        }

        case ST_DTC_CLR_SEND: {
            sendService(0x04);
            state_ = ST_DTC_CLR_WAIT;
            break;
        }

        case ST_DTC_CLR_WAIT: {
            WaitResult res = waitService(0x04);
            if (res == W_WAITING) return;
            dtc_.busy = false;
            if (res == W_POSITIVE) {
                dtc_.storedCount  = 0;
                dtc_.pendingCount = 0;
                dtc_.storedOk     = true;
                dtc_.pendingOk    = true;
                dtc_.hasResult    = true;
                setDtcMessage("Bledy DTC skasowane (ECU potwierdzilo 0x44)");
            } else if (res == W_REFUSED) {
                setDtcMessage("ECU odmowilo kasowania (zgas silnik, zostaw zaplon)");
            } else {
                setDtcMessage("Brak potwierdzenia kasowania (sprawdz zaplon)");
            }
            state_     = ST_POLL_SEND;
            stateTsMs_ = nowMs;
            break;
        }

        default:
            break;
    }
}

void CanObd::updateDemoSimulation(uint32_t nowMs) {
    if (nowMs - lastDemoTickMs_ < 100) return;
    lastDemoTickMs_ = nowMs;

    float t = fmodf(static_cast<float>(nowMs - demoStartMs_) * 0.001f, 60.0f);
    float ripple1 = sinf(t * 2.7f) * 0.9f + cosf(t * 1.1f) * 0.5f;
    float ripple2 = cosf(t * 2.3f) * 0.8f + sinf(t * 1.4f) * 0.4f;
    float o2Osc1  = 0.50f + 0.34f * sinf(t * 5.2f);
    float o2Osc2  = 0.50f + 0.34f * sinf(t * 5.2f + 0.8f);

    data_.demoMode          = true;
    data_.ecuConnected      = true;
    data_.fuelMode          = fuelMode_;
    data_.activeBaudKbps    = 500;
    data_.extendedId        = false;
    data_.primaryEcuId      = 0x7E8;
    data_.hasStft1          = true;
    data_.hasLtft1          = true;
    data_.hasStft2          = true;
    data_.hasLtft2          = true;
    data_.hasO2B1S1         = true;
    data_.hasO2B2S1         = true;
    data_.hasFuelStatus     = true;
    data_.hasWidebandLambda = false;
    data_.hasCmdLambda      = false;
    data_.hasRpm            = true;
    data_.hasMap            = true;
    data_.hasLoad           = true;
    data_.hasSpeed          = true;
    data_.hasMaf            = false;
    data_.hasThrottle       = true;
    data_.hasCoolant        = true;
    data_.hasIat            = true;
    data_.hasTiming         = true;
    data_.hasCtrlVolt       = true;

    data_.coolantC    = 91.0f + sinf(t * 0.1f) * 2.0f;
    data_.iatC        = 29.0f + cosf(t * 0.15f) * 2.0f;
    data_.ctrlVoltV   = 14.20f + sinf(t * 0.4f) * 0.08f;
    data_.fuelStatus1 = obd::FUEL_SYS_CLOSED_LOOP;
    data_.fuelStatus2 = obd::FUEL_SYS_CLOSED_LOOP;

    // On PB simulate slight natural petrol offset (+1% B1, +2.5% B2); on LPG simulate tuning drift
    bool isPb = (fuelMode_ == fuel::FUEL_PB);

    if (t < 8.0f) {
        data_.rpm         = 680.0f + sinf(t * 3.0f) * 15.0f;
        data_.mapKpa      = 34.0f;
        data_.loadPct     = 21.0f;
        data_.speedKmh    = 0.0f;
        data_.timingDeg   = 13.5f;
        data_.stft1       = isPb ? (0.4f + ripple1 * 0.4f) : (1.0f + ripple1);
        data_.ltft1       = isPb ? 0.6f : 0.8f;
        data_.stft2       = isPb ? (0.6f + ripple2 * 0.4f) : (1.4f + ripple2);
        data_.ltft2       = isPb ? 1.9f : 1.2f;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 12.5f;
    } else if (t < 18.0f) {
        data_.rpm         = 1900.0f;
        data_.mapKpa      = 50.0f;
        data_.loadPct     = 38.0f;
        data_.speedKmh    = 58.0f;
        data_.timingDeg   = 26.0f;
        data_.stft1       = isPb ? (0.3f + ripple1 * 0.4f) : (-4.2f + ripple1);
        data_.ltft1       = isPb ? 0.8f : -3.1f;
        data_.stft2       = isPb ? (0.5f + ripple2 * 0.4f) : (-3.8f + ripple2);
        data_.ltft2       = isPb ? 2.0f : -2.8f;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 24.0f;
    } else if (t < 28.0f) {
        data_.rpm         = 2650.0f;
        data_.mapKpa      = 65.0f;
        data_.loadPct     = 56.0f;
        data_.speedKmh    = 84.0f;
        data_.timingDeg   = 22.5f;
        data_.stft1       = isPb ? (0.4f + ripple1 * 0.4f) : (-8.5f + ripple1);
        data_.ltft1       = isPb ? 0.8f : -5.2f;
        data_.stft2       = isPb ? (0.6f + ripple2 * 0.4f) : (-7.8f + ripple2);
        data_.ltft2       = isPb ? 2.0f : -4.6f;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 39.0f;
    } else if (t < 38.0f) {
        data_.rpm         = 2250.0f;
        data_.mapKpa      = 55.0f;
        data_.loadPct     = 43.0f;
        data_.speedKmh    = 112.0f;
        data_.timingDeg   = 31.0f;
        data_.stft1       = isPb ? (0.3f + ripple1 * 0.4f) : (0.8f + ripple1);
        data_.ltft1       = isPb ? 0.7f : 1.2f;
        data_.stft2       = isPb ? (0.5f + ripple2 * 0.4f) : (1.1f + ripple2);
        data_.ltft2       = isPb ? 1.9f : 1.6f;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 31.0f;
    } else if (t < 50.0f) {
        data_.rpm         = 3750.0f;
        data_.mapKpa      = 82.0f;
        data_.loadPct     = 74.0f;
        data_.speedKmh    = 126.0f;
        data_.timingDeg   = 18.0f;
        data_.stft1       = isPb ? (0.5f + ripple1 * 0.4f) : (7.8f + ripple1);
        data_.ltft1       = isPb ? 0.8f : 4.6f;
        data_.stft2       = isPb ? (0.7f + ripple2 * 0.4f) : (11.2f + ripple2);
        data_.ltft2       = isPb ? 2.1f : 6.8f;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 58.0f;
    } else if (t < 56.0f) {
        // WOT Open Loop - must be strictly excluded from STAG 3D map!
        data_.fuelStatus1 = obd::FUEL_SYS_OPEN_LOOP_LOAD;
        data_.fuelStatus2 = obd::FUEL_SYS_OPEN_LOOP_LOAD;
        data_.rpm         = 5150.0f;
        data_.mapKpa      = 96.0f;
        data_.loadPct     = 95.0f;
        data_.speedKmh    = 142.0f;
        data_.timingDeg   = 15.5f;
        data_.stft1       = 0.0f;
        data_.ltft1       = isPb ? 0.8f : 4.2f;
        data_.stft2       = 0.0f;
        data_.ltft2       = isPb ? 2.1f : 6.0f;
        data_.o2B1S1V     = 0.86f;
        data_.o2B2S1V     = isPb ? 0.87f : 0.83f;
        data_.throttlePct = 92.0f;
    } else {
        // Engine braking / DFCO (hamowanie silnikiem) - excluded from STAG 3D map!
        data_.rpm         = 1850.0f;
        data_.mapKpa      = 22.0f;
        data_.loadPct     = 11.0f;
        data_.speedKmh    = 58.0f;
        data_.timingDeg   = 29.0f;
        data_.stft1       = 0.0f;
        data_.ltft1       = isPb ? 0.8f : 1.2f;
        data_.stft2       = 0.0f;
        data_.ltft2       = isPb ? 2.0f : 1.5f;
        data_.o2B1S1V     = 0.06f;
        data_.o2B2S1V     = 0.05f;
        data_.throttlePct = 11.0f;
    }

    data_.txFrames += 6;
    data_.rxFrames += 6;
    data_.lastUpdateMs = nowMs;
}
