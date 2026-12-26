#pragma once

#include "auto_log.h"
#include "config.h"
#include "fuel_trim.h"

#include <FS.h>
#include <stdint.h>
#include <vector>

enum StorageBackend : uint8_t {
    STORAGE_NONE     = 0,
    STORAGE_SD       = 1,
    STORAGE_LITTLEFS = 2
};

struct LogFileInfo {
    char name[65];
    size_t sizeBytes;
    bool active;
};

class DataLogger {
public:
    DataLogger();

    bool begin();
    bool remount();

    // Manual start / stop (keyboard, G0, web). A manual stop also holds off auto-logging.
    bool userStart();
    void userStop();
    bool isLogging() const { return logging_; }

    // Called periodically in loop(); handles sampling, history ring, stats, and auto-logging
    void update(uint32_t nowMs,
                const fuel::TelemetryData& data,
                const fuel::MixtureAssessment& assess,
                const AppSettings& settings);

    // Sync wall-clock Unix time (seconds) from phone browser for human-readable timestamps
    void setUnixTime(uint64_t epochSec, int32_t tzOffsetMin, uint32_t nowMs);
    bool hasTimeSync() const { return timeSynced_; }
    void formatIsoTime(uint32_t nowMs, char* out, size_t outSize) const;

    StorageBackend backend() const { return backend_; }
    const char* backendName() const;
    const char* activeFilename() const { return activeFilename_; }
    uint32_t sessionRows() const { return sessionRows_; }
    uint32_t sessionDurationSec(uint32_t nowMs) const;
    const char* lastError() const { return lastError_; }

    uint64_t totalBytes() const;
    uint64_t usedBytes() const;
    uint64_t freeBytes() const;

    std::vector<LogFileInfo> listFiles();
    // While a file is being sent, storage must not be remounted underneath it
    void setReading(bool reading) { reading_ = reading; }
    File openForRead(const char* safeFilename);
    bool deleteFile(const char* safeFilename, char* errOut, size_t errOutSize);

    const fuel::HistoryRing& history() const { return history_; }
    const fuel::SessionStats& stats() const { return demo_ ? demoStats_ : stats_; }
    void resetStats() { (demo_ ? demoStats_ : stats_).reset(); }

private:
    bool startSession();
    void stopSession();
    void failSession(const char* msg);
    fs::FS* activeFs() const;
    bool ensureLogsDir();
    void generateFilename(char* out, size_t outSize);
    void setError(const char* msg);

    StorageBackend backend_;
    bool logging_;
    File activeFile_;
    char activeFilename_[65];
    char activePath_[80];
    uint32_t sessionStartMs_;
    uint32_t sessionRows_;
    uint32_t rowsSinceFlush_;
    uint32_t lastLogMs_;
    uint32_t lastFlushMs_;
    uint32_t lastHistoryMs_;
    AutoLogControl auto_;
    bool storageFault_; // Last write / open failed -> remount before the next session
    bool reading_;
    bool demo_;         // Demo data is kept apart from real drives

    bool timeSynced_;
    uint64_t syncEpochSec_;
    int32_t tzOffsetMin_;
    uint32_t syncMillis_;

    fuel::HistoryRing history_;
    fuel::SessionStats stats_;
    fuel::SessionStats demoStats_;
    char lastError_[64];
};
