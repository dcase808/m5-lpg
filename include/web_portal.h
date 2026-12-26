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

    // Set callback invoked when settings change via web UI (e.g., CAN reconfigure)
    using SettingsChangedCb = void (*)(bool canChanged, bool wifiChanged);
    void setSettingsChangedCallback(SettingsChangedCb cb) { onSettingsChanged_ = cb; }

private:
    static constexpr size_t MAX_SESSIONS = 4;

    void registerRoutes();
    bool isAuthenticated();
    void issueSessionToken(char* tokenOut, size_t outSize);
    void revokeCurrentSession();
    void sendJsonEscaped(String& dst, const char* s);

    void handleRoot();
    void handleCaptiveRedirect();
    void handleAuthCheck();
    void handleLogin();
    void handleLogout();
    void handleTimeSync();
    void handleLive();
    void handleHistory();
    void handleHeatmap();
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

    char sessions_[MAX_SESSIONS][33];
    size_t nextSessionSlot_;
};
