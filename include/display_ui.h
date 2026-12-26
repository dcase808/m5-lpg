#pragma once

#include "can_obd.h"
#include "config.h"
#include "data_logger.h"
#include "fuel_trim.h"
#include "web_portal.h"

#include <M5Cardputer.h>
#include <stdint.h>

enum UiPage : uint8_t {
    PAGE_LIVE = 0,
    PAGE_GRAPH = 1,
    PAGE_WIFI_LOG = 2,
    PAGE_CAN_HELP = 3,
    PAGE_COUNT = 4
};

class DisplayUi {
public:
    DisplayUi();

    void begin(bool flip180 = false);
    void applyRotation(bool flip180);
    void setPage(UiPage page);
    void nextPage();
    UiPage page() const { return page_; }

    void showToast(const char* text, uint32_t durationMs = 1800);

    void update(uint32_t nowMs,
                const AppSettings& settings,
                const CanObd& obd,
                const fuel::MixtureAssessment& assess,
                const DataLogger& logger,
                const WebPortal& portal);

private:
    uint16_t stateBgColor(fuel::MixtureState st) const;
    uint16_t trimTextColor(float pct, const AppSettings& settings) const;

    void drawTopBar(const CanObd& obd, const DataLogger& logger, const WebPortal& portal);
    void drawPageLive(const AppSettings& settings, const fuel::TelemetryData& d, const fuel::MixtureAssessment& m);
    void drawPageGraph(const AppSettings& settings, const fuel::TelemetryData& d, const DataLogger& logger);
    void drawPageWifiLog(const AppSettings& settings, const DataLogger& logger, const WebPortal& portal);
    void drawPageCanHelp(const AppSettings& settings, const CanObd& obd);
    void drawToast(uint32_t nowMs);

    M5Canvas canvas_;
    bool canvasReady_;
    uint8_t baseRotation_;
    UiPage page_;
    uint32_t lastDrawMs_;
    uint32_t lastBeepMs_;

    char toastText_[48];
    uint32_t toastUntilMs_;
};
