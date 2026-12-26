#include "data_logger.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

DataLogger::DataLogger()
    : backend_(STORAGE_NONE),
      logging_(false),
      sessionStartMs_(0),
      sessionRows_(0),
      rowsSinceFlush_(0),
      lastLogMs_(0),
      lastFlushMs_(0),
      lastHistoryMs_(0),
      ecuLostSinceMs_(0),
      timeSynced_(false),
      syncEpochSec_(0),
      syncMillis_(0) {
    activeFilename_[0] = '\0';
    activePath_[0]     = '\0';
    lastError_[0]      = '\0';
}

void DataLogger::setError(const char* msg) {
    strncpy(lastError_, msg, sizeof(lastError_) - 1);
    lastError_[sizeof(lastError_) - 1] = '\0';
}

fs::FS* DataLogger::activeFs() const {
    if (backend_ == STORAGE_SD) return &SD;
    if (backend_ == STORAGE_LITTLEFS) return &LittleFS;
    return nullptr;
}

const char* DataLogger::backendName() const {
    switch (backend_) {
        case STORAGE_SD:       return "Karta SD";
        case STORAGE_LITTLEFS: return "Pamiec wewn. (LittleFS)";
        default:               return "Brak pamieci";
    }
}

bool DataLogger::begin() {
    return remount();
}

bool DataLogger::remount() {
    stopSession();
    setError("");

    // Primary: onboard MicroSD card slot (Cardputer-Adv SPI pins 40/39/14/12)
    SD.end();
    SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
    if (SD.begin(PIN_SD_CS, SPI, 20000000)) {
        if (SD.cardType() != CARD_NONE) {
            backend_ = STORAGE_SD;
            if (ensureLogsDir()) {
                return true;
            }
        }
        SD.end();
    }

    // Automatic fallback: internal LittleFS partition (~4.8 MB on 8MB flash)
    if (LittleFS.begin(true)) {
        backend_ = STORAGE_LITTLEFS;
        if (ensureLogsDir()) {
            return true;
        }
    }

    backend_ = STORAGE_NONE;
    setError("Blad montowania SD i LittleFS");
    return false;
}

bool DataLogger::ensureLogsDir() {
    fs::FS* fs = activeFs();
    if (!fs) return false;
    if (!fs->exists(LOGS_DIR)) {
        if (!fs->mkdir(LOGS_DIR)) {
            setError("Nie mozna utworzyc /logs");
            return false;
        }
    }
    return true;
}

void DataLogger::setUnixTime(uint64_t epochSec, uint32_t nowMs) {
    // Sanity check: year >= 2024
    if (epochSec < 1704067200ULL) return;
    syncEpochSec_ = epochSec;
    syncMillis_   = nowMs;
    timeSynced_   = true;
}

void DataLogger::formatIsoTime(uint32_t nowMs, char* out, size_t outSize) const {
    if (!out || outSize == 0) return;
    if (!timeSynced_) {
        out[0] = '\0';
        return;
    }
    uint64_t deltaSec = static_cast<uint64_t>(nowMs - syncMillis_) / 1000ULL;
    time_t t = static_cast<time_t>(syncEpochSec_ + deltaSec);
    struct tm tmUtc{};
    gmtime_r(&t, &tmUtc);
    snprintf(out, outSize, "%04d-%02d-%02dT%02d:%02d:%02dZ",
             tmUtc.tm_year + 1900, tmUtc.tm_mon + 1, tmUtc.tm_mday,
             tmUtc.tm_hour, tmUtc.tm_min, tmUtc.tm_sec);
}

void DataLogger::generateFilename(char* out, size_t outSize) {
    fs::FS* fs = activeFs();
    if (timeSynced_) {
        uint64_t deltaSec = static_cast<uint64_t>(millis() - syncMillis_) / 1000ULL;
        time_t t = static_cast<time_t>(syncEpochSec_ + deltaSec);
        struct tm tmUtc{};
        gmtime_r(&t, &tmUtc);
        snprintf(out, outSize, "jazda_%04d%02d%02d_%02d%02d%02d.csv",
                 tmUtc.tm_year + 1900, tmUtc.tm_mon + 1, tmUtc.tm_mday,
                 tmUtc.tm_hour, tmUtc.tm_min, tmUtc.tm_sec);
        char full[80];
        snprintf(full, sizeof(full), "%s/%s", LOGS_DIR, out);
        if (!fs || !fs->exists(full)) {
            return;
        }
    }

    // Sequential fallback: jazda_0001.csv, jazda_0002.csv, ...
    uint32_t maxNum = 0;
    if (fs) {
        File dir = fs->open(LOGS_DIR);
        if (dir && dir.isDirectory()) {
            File entry = dir.openNextFile();
            while (entry) {
                const char* full = entry.name();
                const char* base = strrchr(full, '/');
                base = base ? (base + 1) : full;
                unsigned long num = 0;
                if (sscanf(base, "jazda_%lu.csv", &num) == 1) {
                    if (num > maxNum) maxNum = static_cast<uint32_t>(num);
                }
                entry.close();
                entry = dir.openNextFile();
            }
            dir.close();
        }
    }
    snprintf(out, outSize, "jazda_%04lu.csv", static_cast<unsigned long>(maxNum + 1));
}

bool DataLogger::startSession() {
    if (logging_) return true;

    fs::FS* fs = activeFs();
    if (!fs) {
        if (!remount()) return false;
        fs = activeFs();
    }

    uint64_t minFree = (backend_ == STORAGE_SD) ? (512ULL * 1024ULL) : (64ULL * 1024ULL);
    if (freeBytes() < minFree) {
        setError("Brak wolnego miejsca w pamieci");
        return false;
    }

    ensureLogsDir();
    generateFilename(activeFilename_, sizeof(activeFilename_));
    snprintf(activePath_, sizeof(activePath_), "%s/%s", LOGS_DIR, activeFilename_);

    activeFile_ = fs->open(activePath_, FILE_WRITE);
    if (!activeFile_) {
        setError("Nie udalo sie otworzyc pliku CSV");
        activeFilename_[0] = '\0';
        activePath_[0]     = '\0';
        return false;
    }

    const char* hdr = fuel::csvHeader();
    activeFile_.write(reinterpret_cast<const uint8_t*>(hdr), strlen(hdr));
    activeFile_.flush();

    uint32_t now    = millis();
    logging_        = true;
    sessionStartMs_ = now;
    sessionRows_    = 0;
    rowsSinceFlush_ = 0;
    lastLogMs_      = 0;
    lastFlushMs_    = now;
    stats_.reset();
    setError("");
    return true;
}

void DataLogger::stopSession() {
    if (!logging_) return;
    if (activeFile_) {
        activeFile_.flush();
        activeFile_.close();
    }
    logging_ = false;
}

uint32_t DataLogger::sessionDurationSec(uint32_t nowMs) const {
    if (!logging_) return 0;
    return (nowMs - sessionStartMs_) / 1000UL;
}

void DataLogger::update(uint32_t nowMs,
                        const fuel::TelemetryData& data,
                        const fuel::MixtureAssessment& assess,
                        const AppSettings& settings) {
    bool activeSignal = (data.ecuConnected || data.demoMode) && (data.hasBank1() || data.hasRpm || data.hasWidebandLambda);

    // Update live history ring at ~2.5 Hz (every 400 ms) for smooth ~64s graph
    if (activeSignal && (nowMs - lastHistoryMs_ >= 400)) {
        lastHistoryMs_ = nowMs;
        history_.push(fuel::makeHistoryPoint(nowMs, data, assess));
        if (!logging_) {
            stats_.addSample(nowMs, data, assess, settings.stagFilterEnabled, settings.minCoolantC);
        }
    }

    // Auto-start / auto-stop logging when ECU connects or ignition shuts off
    if (settings.autoLog) {
        bool engineRunning = activeSignal && (!data.hasRpm || data.rpm > 200.0f);
        if (engineRunning) {
            ecuLostSinceMs_ = 0;
            if (!logging_ && backend_ != STORAGE_NONE) {
                startSession();
            }
        } else if (logging_) {
            if (ecuLostSinceMs_ == 0) {
                ecuLostSinceMs_ = nowMs;
            } else if (nowMs - ecuLostSinceMs_ > 15000UL) {
                // Cleanly close log 15 seconds after engine/ECU turns off
                stopSession();
                ecuLostSinceMs_ = 0;
            }
        }
    }

    if (!logging_ || !activeSignal) {
        return;
    }

    uint32_t interval = settings.logIntervalMs;
    if (interval < 100) interval = 100;
    if (lastLogMs_ != 0 && (nowMs - lastLogMs_ < interval)) {
        return;
    }
    lastLogMs_ = nowMs;

    char iso[28];
    formatIsoTime(nowMs, iso, sizeof(iso));

    char row[320];
    size_t len = fuel::formatCsvRow(row, sizeof(row), data, assess, nowMs - sessionStartMs_, iso);
    if (len > 0 && activeFile_) {
        size_t written = activeFile_.write(reinterpret_cast<const uint8_t*>(row), len);
        if (written != len) {
            setError("Blad zapisu (brak miejsca?)");
            stopSession();
            return;
        }
        sessionRows_++;
        rowsSinceFlush_++;
        stats_.addSample(nowMs, data, assess, settings.stagFilterEnabled, settings.minCoolantC);

        if (rowsSinceFlush_ >= 15 || (nowMs - lastFlushMs_ >= 2000UL)) {
            activeFile_.flush();
            rowsSinceFlush_ = 0;
            lastFlushMs_    = nowMs;

            // Periodic low-space guard
            uint64_t minFree = (backend_ == STORAGE_SD) ? (256ULL * 1024ULL) : (32ULL * 1024ULL);
            if (freeBytes() < minFree) {
                setError("Pamiec pelna - zatrzymano zapis");
                stopSession();
            }
        }
    }
}

uint64_t DataLogger::totalBytes() const {
    if (backend_ == STORAGE_SD) return SD.totalBytes();
    if (backend_ == STORAGE_LITTLEFS) return LittleFS.totalBytes();
    return 0;
}

uint64_t DataLogger::usedBytes() const {
    if (backend_ == STORAGE_SD) return SD.usedBytes();
    if (backend_ == STORAGE_LITTLEFS) return LittleFS.usedBytes();
    return 0;
}

uint64_t DataLogger::freeBytes() const {
    uint64_t tot = totalBytes();
    uint64_t usr = usedBytes();
    return (tot > usr) ? (tot - usr) : 0;
}

std::vector<LogFileInfo> DataLogger::listFiles() {
    std::vector<LogFileInfo> list;
    fs::FS* fs = activeFs();
    if (!fs) return list;

    if (logging_ && activeFile_) {
        activeFile_.flush();
    }

    File dir = fs->open(LOGS_DIR);
    if (!dir || !dir.isDirectory()) {
        return list;
    }

    File entry = dir.openNextFile();
    while (entry) {
        if (!entry.isDirectory()) {
            const char* full = entry.name();
            const char* base = strrchr(full, '/');
            base = base ? (base + 1) : full;

            char safe[65];
            if (fuel::sanitizeLogFilename(base, safe, sizeof(safe))) {
                LogFileInfo info{};
                strncpy(info.name, safe, sizeof(info.name) - 1);
                info.sizeBytes = entry.size();
                info.active    = (logging_ && strcmp(safe, activeFilename_) == 0);
                list.push_back(info);
            }
        }
        entry.close();
        entry = dir.openNextFile();
    }
    dir.close();

    // Sort descending by filename (newest first) using simple insertion sort
    for (size_t i = 1; i < list.size(); ++i) {
        LogFileInfo key = list[i];
        size_t j = i;
        while (j > 0 && strcmp(list[j - 1].name, key.name) < 0) {
            list[j] = list[j - 1];
            --j;
        }
        list[j] = key;
    }
    return list;
}

File DataLogger::openForRead(const char* safeFilename) {
    fs::FS* fs = activeFs();
    if (!fs) return File();

    char clean[65];
    if (!fuel::sanitizeLogFilename(safeFilename, clean, sizeof(clean))) {
        return File();
    }

    if (logging_ && activeFile_ && strcmp(clean, activeFilename_) == 0) {
        activeFile_.flush();
    }

    char path[80];
    snprintf(path, sizeof(path), "%s/%s", LOGS_DIR, clean);
    return fs->open(path, FILE_READ);
}

bool DataLogger::deleteFile(const char* safeFilename, char* errOut, size_t errOutSize) {
    auto writeErr = [&](const char* msg) {
        if (errOut && errOutSize > 0) {
            strncpy(errOut, msg, errOutSize - 1);
            errOut[errOutSize - 1] = '\0';
        }
    };

    fs::FS* fs = activeFs();
    if (!fs) {
        writeErr("Brak dostepnej pamieci");
        return false;
    }

    char clean[65];
    if (!fuel::sanitizeLogFilename(safeFilename, clean, sizeof(clean))) {
        writeErr("Nieprawidlowa nazwa pliku");
        return false;
    }

    if (logging_ && strcmp(clean, activeFilename_) == 0) {
        writeErr("Zatrzymaj zapis przed usunieciem aktywnego pliku");
        return false;
    }

    char path[80];
    snprintf(path, sizeof(path), "%s/%s", LOGS_DIR, clean);
    if (!fs->exists(path)) {
        writeErr("Plik nie istnieje");
        return false;
    }

    if (!fs->remove(path)) {
        writeErr("Nie udalo sie usunac pliku");
        return false;
    }
    return true;
}
