#pragma once

#include "config.h"
#include "fuel_trim.h"
#include "obd_protocol.h"

#include <stdint.h>

struct DtcState {
    bool busy;
    bool hasResult;
    bool storedOk;  // ECU really answered Mode 03 (an empty list then means "no codes")
    bool pendingOk; // Same for Mode 07
    obd::DtcCode stored[obd::MAX_DTCS];
    uint8_t storedCount;
    obd::DtcCode pending[obd::MAX_DTCS];
    uint8_t pendingCount;
    char message[64];
};

class CanObd {
public:
    CanObd();

    bool begin(const AppSettings& settings);
    bool reconfigure(const AppSettings& settings);
    void stop();

    // Call frequently in loop() (non-blocking state machine)
    void update(uint32_t nowMs);

    void setDemoMode(bool enabled);
    bool isDemoMode() const { return demoMode_; }

    void setFuelMode(fuel::FuelMode mode);
    fuel::FuelMode fuelMode() const { return fuelMode_; }

    // Non-blocking OBD-II DTC commands (Mode 03/07 read & Mode 04 clear)
    bool requestDtcScan();
    bool requestDtcClear();
    const DtcState& dtcState() const { return dtc_; }

    const fuel::TelemetryData& data() const { return data_; }
    const char* statusText() const { return statusText_; }

    int txPin() const { return txPin_; }
    int rxPin() const { return rxPin_; }

private:
    enum State : uint8_t {
        ST_STOPPED = 0,
        ST_LISTEN, // AUTO baud: receive-only until the bus speed is known
        ST_PROBE_SEND,
        ST_PROBE_WAIT,
        ST_DISCOVER_20_SEND,
        ST_DISCOVER_20_WAIT,
        ST_DISCOVER_40_SEND,
        ST_DISCOVER_40_WAIT,
        ST_POLL_SEND,
        ST_POLL_WAIT,
        ST_DTC_M03_SEND,
        ST_DTC_M03_WAIT,
        ST_DTC_M07_SEND,
        ST_DTC_M07_WAIT,
        ST_DTC_CLR_SEND,
        ST_DTC_CLR_WAIT,
        ST_RECOVERY
    };

    enum PendingDtcCmd : uint8_t {
        DTC_CMD_NONE  = 0,
        DTC_CMD_SCAN  = 1,
        DTC_CMD_CLEAR = 2
    };

    struct ProbeOption {
        uint32_t baudKbps;
        bool extended;
    };

    bool startTwai(uint32_t baudKbps, bool listenOnly = false);
    void stopTwai();
    bool sendFrame(const obd::CanFrame& frame);
    bool readFrame(obd::CanFrame& out);
    void checkBusHealth(uint32_t nowMs);

    void buildProbeList();
    void startProbing(uint32_t nowMs);
    void beginListen(uint8_t idx, uint32_t nowMs);
    void selectProbe(uint8_t idx, uint32_t nowMs);
    uint8_t nextProbe(uint8_t from) const;
    void clearLiveData();
    void resetDtc();
    void failDtc(const char* text);
    void buildPollSchedule();
    void applyDecodedPid(const obd::DecodedPid& dec, uint32_t nowMs);
    void updateDemoSimulation(uint32_t nowMs);
    void setStatus(const char* text);
    void setDtcMessage(const char* text);

    AppSettings settings_{};
    fuel::TelemetryData data_{};
    DtcState dtc_{};
    PendingDtcCmd pendingDtcCmd_;
    obd::IsoTpReassembler isotp_;

    State state_;
    bool driverInstalled_;
    bool demoMode_;
    bool demoDtcCleared_;
    fuel::FuelMode fuelMode_;
    bool useDirectPcm11_;
    int txPin_;
    int rxPin_;
    uint32_t currentBaudKbps_;
    bool currentExtended_;

    ProbeOption probes_[4];
    uint8_t probeCount_;
    uint8_t probeIdx_;
    uint8_t probeAttempts_;

    bool listenOnly_;
    uint8_t listenIdx_;
    uint8_t noisyBauds_;        // Bit per LISTEN_BAUDS entry: traffic at a different speed
    uint32_t confirmedBaudKbps_; // Speed at which a valid frame was received (0 = unknown)
    uint32_t lastFrameMs_;
    uint32_t dtcTimeoutMs_;

    uint32_t mask00_;
    uint32_t mask20_;
    uint32_t mask40_;

    static constexpr uint8_t MAX_POLL_PIDS = 16;
    uint8_t fastPids_[MAX_POLL_PIDS];
    uint8_t fastCount_;
    uint8_t medPids_[MAX_POLL_PIDS];
    uint8_t medCount_;
    uint8_t slowPids_[MAX_POLL_PIDS];
    uint8_t slowCount_;

    uint8_t tier_;       // 0 = fast, 1 = med, 2 = slow
    uint8_t tierIdx_;
    uint32_t cycleCount_;
    uint8_t activePid_;

    uint32_t stateTsMs_;
    uint32_t lastValidRxMs_;
    uint32_t lastHealthMs_;
    uint32_t demoStartMs_;
    uint32_t lastDemoTickMs_;
    uint8_t consecutiveTimeouts_;

    char statusText_[48];
};
