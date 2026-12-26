#pragma once

#include "config.h"
#include "fuel_trim.h"
#include "obd_protocol.h"

#include <stdint.h>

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

    const fuel::TelemetryData& data() const { return data_; }
    const char* statusText() const { return statusText_; }

    int txPin() const { return txPin_; }
    int rxPin() const { return rxPin_; }

private:
    enum State : uint8_t {
        ST_STOPPED = 0,
        ST_PROBE_SEND,
        ST_PROBE_WAIT,
        ST_DISCOVER_20_SEND,
        ST_DISCOVER_20_WAIT,
        ST_DISCOVER_40_SEND,
        ST_DISCOVER_40_WAIT,
        ST_POLL_SEND,
        ST_POLL_WAIT,
        ST_RECOVERY
    };

    struct ProbeOption {
        uint32_t baudKbps;
        bool extended;
    };

    bool startTwai(uint32_t baudKbps);
    void stopTwai();
    bool sendFrame(const obd::CanFrame& frame);
    bool readFrame(obd::CanFrame& out);
    void checkBusHealth(uint32_t nowMs);

    void buildProbeList();
    void buildPollSchedule();
    void applyDecodedPid(const obd::DecodedPid& dec, uint32_t nowMs);
    void updateDemoSimulation(uint32_t nowMs);
    void setStatus(const char* text);

    AppSettings settings_{};
    fuel::TelemetryData data_{};
    State state_;
    bool driverInstalled_;
    bool demoMode_;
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
