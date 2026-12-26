#pragma once

#include <stdint.h>

// Decides when CSV logging starts / stops by itself (pure logic, unit tested on PC).
class AutoLogControl {
public:
    static constexpr uint32_t ENGINE_OFF_MS  = 15000UL; // Engine off this long = end of drive
    static constexpr uint32_t RETRY_AFTER_MS = 10000UL; // Pause after a failed start / write error

    enum Action : uint8_t { NONE = 0, START = 1, STOP = 2 };

    // Driver pressed "stop": do not auto-start again until the engine has been off or a manual start.
    void userStopped() { hold_ = true; }

    void userStarted() {
        hold_     = false;
        offTimer_ = false; // Manual start with engine off gets a full ENGINE_OFF_MS
        failed_   = false;
    }

    void storageFailed(uint32_t nowMs) {
        failed_     = true;
        failedAtMs_ = nowMs;
    }

    bool isHeld() const { return hold_; }

    Action update(uint32_t nowMs, bool enabled, bool engineRunning, bool logging) {
        if (engineRunning) {
            offTimer_ = false;
            if (!enabled || logging || hold_) return NONE;
            if (failed_ && (nowMs - failedAtMs_) < RETRY_AFTER_MS) return NONE;
            failed_ = false;
            return START;
        }

        if (!offTimer_) {
            offTimer_   = true;
            offSinceMs_ = nowMs;
            return NONE;
        }
        if (nowMs - offSinceMs_ > ENGINE_OFF_MS) {
            hold_ = false; // Next drive records automatically again
            if (enabled && logging) return STOP;
        }
        return NONE;
    }

private:
    bool hold_           = false;
    bool offTimer_       = false;
    bool failed_         = false;
    uint32_t offSinceMs_ = 0;
    uint32_t failedAtMs_ = 0;
};
