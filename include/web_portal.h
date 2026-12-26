#pragma once

#include "can_obd.h"
#include "config.h"
#include "data_logger.h"
#include "fuel_trim.h"

#include <DNSServer.h>
#include <WebServer.h>
#include <stdint.h>

class WebPortal {
public:
    WebPortal();

    bool begin(AppSettings& settings, CanObd& obd, DataLogger& logger);
    void stop();
    void update();

    bool isRunning() const { return running_; }
    uint8_t connectedClients() const;
    const char* apIpString() const { return "192.168.4.1"; }

    using SettingsChangedCb = void (*)(bool canChanged, bool wifiChanged);
    void setSettingsChangedCallback(SettingsChangedCb cb) { onSettingsChanged_ = cb; }

    // Called between chunks of a file download so sampling and the screen keep running
    using BackgroundCb = void (*)();
    void setBackgroundCallback(BackgroundCb cb) { background_ = cb; }

private:
    void registerRoutes();
    void sendJsonEscaped(String& dst, const char* s);

    void handleRoot();
    void handleCaptiveRedirect();
    void handleTimeSync();
    void handleLive();
    void handleHistory();
    void handleHeatmap();
    void handleDtcGet();
    void handleDtcRead();
    void handleDtcClear();
    void handleFuelMode();
    void handleDemoMode();
    void handleLogStart();
    void handleLogStop();
    void handleStatsReset();
    void handleFilesList();
    void handleFileDownload();
    void handleFileDelete();
    void handleSettingsGet();
    void handleSettingsPost();

    AppSettings* settings_;
    CanObd* obd_;
    DataLogger* logger_;
    WebServer server_;
    DNSServer dns_;
    bool running_;
    bool mdnsStarted_;
    SettingsChangedCb onSettingsChanged_;
    BackgroundCb background_;
};
