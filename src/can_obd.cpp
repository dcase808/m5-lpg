#include "can_obd.h"

#include <Arduino.h>
#include <driver/twai.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

CanObd::CanObd()
    : state_(ST_STOPPED),
      driverInstalled_(false),
      demoMode_(false),
      fuelMode_(fuel::FUEL_LPG),
      useDirectPcm11_(false),
      txPin_(PIN_CAN_TX_DEFAULT),
      rxPin_(PIN_CAN_RX_DEFAULT),
      currentBaudKbps_(500),
      currentExtended_(false),
      probeCount_(0),
      probeIdx_(0),
      probeAttempts_(0),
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
}

void CanObd::setStatus(const char* text) {
    strncpy(statusText_, text, sizeof(statusText_) - 1);
    statusText_[sizeof(statusText_) - 1] = '\0';
}

void CanObd::setFuelMode(fuel::FuelMode mode) {
    fuelMode_      = mode;
    data_.fuelMode = mode;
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
    data_.demoMode = keepDemo;
    data_.fuelMode = fuelMode_;
    useDirectPcm11_ = false;

    mask00_ = 0;
    mask20_ = 0;
    mask40_ = 0;
    consecutiveTimeouts_ = 0;
    buildProbeList();
    probeIdx_      = 0;
    probeAttempts_ = 0;

    if (demoMode_) {
        setStatus("Tryb DEMO (3.6 ERB V6)");
        return true;
    }

    if (probeCount_ == 0) {
        setStatus("Brak profilu CAN");
        state_ = ST_STOPPED;
        return false;
    }

    currentBaudKbps_ = probes_[0].baudKbps;
    currentExtended_ = probes_[0].extended;
    if (!startTwai(currentBaudKbps_)) {
        setStatus("Blad sterownika TWAI");
        state_ = ST_STOPPED;
        return false;
    }

    state_     = ST_PROBE_SEND;
    stateTsMs_ = millis();
    char msg[48];
    snprintf(msg, sizeof(msg), "Szukam ECU (%luk %s)",
             static_cast<unsigned long>(currentBaudKbps_),
             currentExtended_ ? "29b" : "11b");
    setStatus(msg);
    return true;
}

void CanObd::stop() {
    stopTwai();
    state_ = ST_STOPPED;
    data_.ecuConnected = false;
    setStatus("CAN zatrzymany");
}

void CanObd::setDemoMode(bool enabled) {
    if (demoMode_ == enabled) return;
    demoMode_ = enabled;

    if (demoMode_) {
        stopTwai();
        memset(&data_, 0, sizeof(data_));
        data_.demoMode       = true;
        data_.ecuConnected   = true;
        data_.fuelMode       = fuelMode_;
        data_.activeBaudKbps = 500;
        data_.primaryEcuId   = 0x7E8;
        demoStartMs_         = millis();
        lastDemoTickMs_      = 0;
        setStatus("Tryb DEMO (3.6 ERB V6)");
    } else {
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
            // 500 kbps first (Dodge Journey 3.6 ERB CAN-C)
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
            // 11-bit first (Dodge Journey 3.6 ERB ISO 15765-4)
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

bool CanObd::startTwai(uint32_t baudKbps) {
    stopTwai();

    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(
        static_cast<gpio_num_t>(txPin_),
        static_cast<gpio_num_t>(rxPin_),
        TWAI_MODE_NORMAL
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
    if (!driverInstalled_) return false;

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
        data_.ecuConnected = false;
        setStatus("CAN Bus-Off - restart...");
        twai_initiate_recovery();
        state_     = ST_RECOVERY;
        stateTsMs_ = nowMs;
    } else if (state_ == ST_RECOVERY && info.state == TWAI_STATE_STOPPED) {
        if (twai_start() == ESP_OK) {
            state_     = ST_PROBE_SEND;
            stateTsMs_ = nowMs;
            setStatus("CAN wznowiony - szukam ECU");
        }
    }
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

    // High-priority V6 3.6 ERB + STAG 300-6 QMAX PLUS PIDs:
    // Both banks fuel trims + MAP + RPM + Fuel status + upstream narrowband O2 B1S1/B2S1
    addFast(obd::PID_STFT_B1);
    addFast(obd::PID_LTFT_B1);
    addFast(obd::PID_STFT_B2);
    addFast(obd::PID_LTFT_B2);
    addFast(obd::PID_MAP);
    addFast(obd::PID_RPM);
    addFast(obd::PID_FUEL_SYS_STATUS);
    addFast(obd::PID_O2_B1S1);
    addFast(obd::PID_O2_B2S1);

    // Optional wideband O2 lambda if vehicle has wideband instead of narrowband
    if (!obd::isPidSupported(mask00_, mask20_, mask40_, obd::PID_O2_B1S1)) {
        if (obd::isPidSupported(mask00_, mask20_, mask40_, obd::PID_O2_WR_B1S1_I)) {
            addFast(obd::PID_O2_WR_B1S1_I);
        } else if (obd::isPidSupported(mask00_, mask20_, mask40_, obd::PID_O2_WR_B1S1_V)) {
            addFast(obd::PID_O2_WR_B1S1_V);
        }
    }

    // Medium-rate driving analysis context
    addMed(obd::PID_ENGINE_LOAD);
    addMed(obd::PID_SPEED);
    addMed(obd::PID_THROTTLE);
    addMed(obd::PID_MAF);
    addMed(obd::PID_CMD_EQUIV_RATIO);

    // Slow-rate temperatures (coolant temp important for LPG warm-up check)
    addSlow(obd::PID_COOLANT_TEMP);
    addSlow(obd::PID_IAT);

    // Safe fallback if bitmask was sparse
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
    // Prefer primary Engine PCM (0x7E8) over TCM (0x7E9) on Dodge Journey 3.6 ERB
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
                // If locked to primary ECU, only accept its reply (or 0x7E8 override)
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

    switch (state_) {
        case ST_PROBE_SEND: {
            if (nowMs - stateTsMs_ < 120) return;
            // On 11-bit probe, try direct 0x7E0 on odd attempts and functional 0x7DF on even attempts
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
                    probeAttempts_ = 0;
                    probeIdx_      = (probeIdx_ + 1) % probeCount_;
                    uint32_t nextBaud = probes_[probeIdx_].baudKbps;
                    bool nextExt      = probes_[probeIdx_].extended;
                    if (nextBaud != currentBaudKbps_) {
                        startTwai(nextBaud);
                    }
                    currentExtended_ = nextExt;
                    char msg[48];
                    snprintf(msg, sizeof(msg), "Szukam ECU (%luk %s)",
                             static_cast<unsigned long>(currentBaudKbps_),
                             currentExtended_ ? "29b" : "11b");
                    setStatus(msg);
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
            if (nowMs - stateTsMs_ < 5) return;

            uint8_t nextPid = 0;
            if (tier_ == 0) {
                nextPid = fastPids_[tierIdx_++];
                if (tierIdx_ >= fastCount_) {
                    tierIdx_ = 0;
                    cycleCount_++;
                    if (medCount_ > 0 && (cycleCount_ % 2 == 0)) {
                        tier_ = 1;
                    } else if (slowCount_ > 0 && (cycleCount_ % 10 == 0)) {
                        tier_ = 2;
                    }
                }
            } else if (tier_ == 1) {
                nextPid = medPids_[tierIdx_++];
                if (tierIdx_ >= medCount_) {
                    tierIdx_ = 0;
                    if (slowCount_ > 0 && (cycleCount_ % 10 == 0)) {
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

            if (nowMs - stateTsMs_ >= 70) {
                consecutiveTimeouts_++;
                if (nowMs - lastValidRxMs_ > 3500 || consecutiveTimeouts_ > 24) {
                    data_.ecuConnected = false;
                    data_.primaryEcuId = 0;
                    useDirectPcm11_    = false;
                    setStatus("Brak odpowiedzi ECU - szukam...");
                    state_         = ST_PROBE_SEND;
                    probeAttempts_ = 0;
                    stateTsMs_     = nowMs;
                    return;
                }
                state_     = ST_POLL_SEND;
                stateTsMs_ = nowMs;
            }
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
    // Realistic narrowband O2 switching wave (0.15V <-> 0.85V) in closed loop
    float o2Osc1 = 0.50f + 0.34f * sinf(t * 5.2f);
    float o2Osc2 = 0.50f + 0.34f * sinf(t * 5.2f + 0.8f);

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
    data_.hasWidebandLambda = false; // 3.6 ERB stock uses narrowband O2
    data_.hasCmdLambda      = false;
    data_.hasRpm            = true;
    data_.hasMap            = true;
    data_.hasLoad           = true;
    data_.hasSpeed          = true;
    data_.hasMaf            = false; // 3.6 ERB uses MAP speed-density
    data_.hasThrottle       = true;
    data_.hasCoolant        = true;
    data_.hasIat            = true;

    data_.coolantC    = 91.0f + sinf(t * 0.1f) * 2.0f;
    data_.iatC        = 29.0f + cosf(t * 0.15f) * 2.0f;
    data_.fuelStatus1 = obd::FUEL_SYS_CLOSED_LOOP;
    data_.fuelStatus2 = obd::FUEL_SYS_CLOSED_LOOP;

    // On PB mode simulate healthy petrol trims near 0%; on LPG simulate tuning drift across RPMxMAP
    float lpgScale = (fuelMode_ == fuel::FUEL_PB) ? 0.18f : 1.0f;

    if (t < 8.0f) {
        // Idle ~680 RPM, MAP ~0.34 bar (OK)
        data_.rpm         = 680.0f + sinf(t * 3.0f) * 20.0f;
        data_.mapKpa      = 34.0f;
        data_.loadPct     = 21.0f;
        data_.speedKmh    = 0.0f;
        data_.stft1       = (1.0f + ripple1) * lpgScale;
        data_.ltft1       = 0.8f * lpgScale;
        data_.stft2       = (1.4f + ripple2) * lpgScale;
        data_.ltft2       = 1.2f * lpgScale;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 12.5f;
    } else if (t < 18.0f) {
        // City cruise ~1900 RPM, MAP ~0.50 bar (slightly rich on LPG)
        data_.rpm         = 1900.0f + sinf(t * 1.2f) * 200.0f;
        data_.mapKpa      = 50.0f;
        data_.loadPct     = 38.0f;
        data_.speedKmh    = 58.0f;
        data_.stft1       = (-4.2f + ripple1) * lpgScale;
        data_.ltft1       = -3.1f * lpgScale;
        data_.stft2       = (-3.8f + ripple2) * lpgScale;
        data_.ltft2       = -2.8f * lpgScale;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 24.0f;
    } else if (t < 28.0f) {
        // Mid-load rich (BOGATO -> odejmij w STAG przy 2600 RPM / 0.65 bar)
        data_.rpm         = 2650.0f + sinf(t * 1.4f) * 180.0f;
        data_.mapKpa      = 65.0f;
        data_.loadPct     = 56.0f;
        data_.speedKmh    = 84.0f;
        data_.stft1       = (-8.5f + ripple1) * lpgScale;
        data_.ltft1       = -5.2f * lpgScale;
        data_.stft2       = (-7.8f + ripple2) * lpgScale;
        data_.ltft2       = -4.6f * lpgScale;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 39.0f;
    } else if (t < 38.0f) {
        // Highway cruise ~2200 RPM, MAP ~0.55 bar (OK)
        data_.rpm         = 2250.0f + sinf(t * 0.8f) * 110.0f;
        data_.mapKpa      = 55.0f;
        data_.loadPct     = 43.0f;
        data_.speedKmh    = 112.0f;
        data_.stft1       = (0.8f + ripple1) * lpgScale;
        data_.ltft1       = 1.2f * lpgScale;
        data_.stft2       = (1.1f + ripple2) * lpgScale;
        data_.ltft2       = 1.6f * lpgScale;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 31.0f;
    } else if (t < 50.0f) {
        // High-load lean + slight Bank 2 asymmetry (UBOGO -> dodaj w STAG przy 3700 RPM / 0.82 bar!)
        data_.rpm         = 3750.0f + sinf(t * 1.3f) * 260.0f;
        data_.mapKpa      = 82.0f;
        data_.loadPct     = 74.0f;
        data_.speedKmh    = 126.0f;
        data_.stft1       = (7.8f + ripple1) * lpgScale;
        data_.ltft1       = 4.6f * lpgScale;
        data_.stft2       = (11.2f + ripple2) * lpgScale;
        data_.ltft2       = 6.8f * lpgScale;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 58.0f;
    } else if (t < 56.0f) {
        // WOT Open Loop ~5100 RPM, MAP 0.96 bar (O2 steady rich 0.86V on PB, or warning check!)
        data_.fuelStatus1 = obd::FUEL_SYS_OPEN_LOOP_LOAD;
        data_.fuelStatus2 = obd::FUEL_SYS_OPEN_LOOP_LOAD;
        data_.rpm         = 5150.0f + sinf(t * 2.0f) * 280.0f;
        data_.mapKpa      = 96.0f;
        data_.loadPct     = 95.0f;
        data_.speedKmh    = 142.0f;
        data_.stft1       = 0.0f;
        data_.ltft1       = 4.2f * lpgScale;
        data_.stft2       = 0.0f;
        data_.ltft2       = 6.0f * lpgScale;
        data_.o2B1S1V     = 0.86f;
        data_.o2B2S1V     = (fuelMode_ == fuel::FUEL_LPG) ? 0.83f : 0.87f;
        data_.throttlePct = 92.0f;
    } else {
        // Decel / coast
        data_.rpm         = 1400.0f;
        data_.mapKpa      = 24.0f;
        data_.loadPct     = 16.0f;
        data_.speedKmh    = 46.0f;
        data_.stft1       = (-0.8f + ripple1 * 0.5f) * lpgScale;
        data_.ltft1       = 1.2f * lpgScale;
        data_.stft2       = (-0.6f + ripple2 * 0.5f) * lpgScale;
        data_.ltft2       = 1.5f * lpgScale;
        data_.o2B1S1V     = o2Osc1;
        data_.o2B2S1V     = o2Osc2;
        data_.throttlePct = 13.0f;
    }

    data_.txFrames += 6;
    data_.rxFrames += 6;
    data_.lastUpdateMs = nowMs;
}
