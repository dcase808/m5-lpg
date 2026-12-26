#include "web_portal.h"
#include "settings_store.h"
#include "web_ui.h"

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ARDUINO_ARCH_ESP32
#include <M5Cardputer.h>
#endif

WebPortal::WebPortal()
    : settings_(nullptr),
      obd_(nullptr),
      logger_(nullptr),
      server_(80),
      running_(false),
      mdnsStarted_(false),
      onSettingsChanged_(nullptr),
      background_(nullptr) {}

bool WebPortal::begin(AppSettings& settings, CanObd& obd, DataLogger& logger) {
    settings_ = &settings;
    obd_      = &obd;
    logger_   = &logger;

    if (running_) {
        stop();
    }

    if (!settings_->wifiEnabled) {
        return true;
    }

    WiFi.mode(WIFI_AP);
    IPAddress ip(192, 168, 4, 1);
    IPAddress mask(255, 255, 255, 0);
    WiFi.softAPConfig(ip, ip, mask);

    if (!WiFi.softAP(settings_->apSsid, nullptr, 1, 0, 4)) {
        return false;
    }

    dns_.setErrorReplyCode(DNSReplyCode::NoError);
    dns_.start(53, "*", ip);

    mdnsStarted_ = MDNS.begin(DEFAULT_MDNS_HOST);
    if (mdnsStarted_) {
        MDNS.addService("http", "tcp", 80);
    }

    registerRoutes();
    server_.begin();

    running_ = true;
    return true;
}

void WebPortal::stop() {
    if (!running_) return;
    server_.stop();
    dns_.stop();
    if (mdnsStarted_) {
        MDNS.end();
        mdnsStarted_ = false;
    }
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    running_ = false;
}

void WebPortal::update() {
    if (!running_) return;
    dns_.processNextRequest();
    server_.handleClient();
}

uint8_t WebPortal::connectedClients() const {
    if (!running_) return 0;
    return static_cast<uint8_t>(WiFi.softAPgetStationNum());
}

void WebPortal::registerRoutes() {
    server_.on("/", HTTP_GET, [this]() { handleRoot(); });

    server_.on("/generate_204", HTTP_GET, [this]() { handleCaptiveRedirect(); });
    server_.on("/hotspot-detect.html", HTTP_GET, [this]() { handleCaptiveRedirect(); });
    server_.on("/connecttest.txt", HTTP_GET, [this]() { handleCaptiveRedirect(); });
    server_.on("/ncsi.txt", HTTP_GET, [this]() { handleCaptiveRedirect(); });
    server_.on("/fwlink", HTTP_GET, [this]() { handleCaptiveRedirect(); });

    server_.on("/api/time", HTTP_POST, [this]() { handleTimeSync(); });
    server_.on("/api/live", HTTP_GET, [this]() { handleLive(); });
    server_.on("/api/history", HTTP_GET, [this]() { handleHistory(); });
    server_.on("/api/heatmap", HTTP_GET, [this]() { handleHeatmap(); });
    server_.on("/api/dtc", HTTP_GET, [this]() { handleDtcGet(); });
    server_.on("/api/dtc/read", HTTP_POST, [this]() { handleDtcRead(); });
    server_.on("/api/dtc/clear", HTTP_POST, [this]() { handleDtcClear(); });
    server_.on("/api/fuel", HTTP_POST, [this]() { handleFuelMode(); });
    server_.on("/api/demo", HTTP_POST, [this]() { handleDemoMode(); });
    server_.on("/api/log/start", HTTP_POST, [this]() { handleLogStart(); });
    server_.on("/api/log/stop", HTTP_POST, [this]() { handleLogStop(); });
    server_.on("/api/stats/reset", HTTP_POST, [this]() { handleStatsReset(); });
    server_.on("/api/files", HTTP_GET, [this]() { handleFilesList(); });
    server_.on("/api/files/download", HTTP_GET, [this]() { handleFileDownload(); });
    server_.on("/api/files/delete", HTTP_POST, [this]() { handleFileDelete(); });
    server_.on("/api/settings", HTTP_GET, [this]() { handleSettingsGet(); });
    server_.on("/api/settings", HTTP_POST, [this]() { handleSettingsPost(); });

    server_.onNotFound([this]() {
        if (server_.uri().startsWith("/api/")) {
            server_.send(404, "text/plain", "Not Found");
        } else {
            handleCaptiveRedirect();
        }
    });
}

void WebPortal::sendJsonEscaped(String& dst, const char* s) {
    if (!s) return;
    for (const char* p = s; *p; ++p) {
        char c = *p;
        if (c == '"' || c == '\\') {
            dst += '\\';
            dst += c;
        } else if (c == '\n') {
            dst += "\\n";
        } else if (c == '\r') {
            dst += "\\r";
        } else if (static_cast<unsigned char>(c) >= 0x20) {
            dst += c;
        }
    }
}

void WebPortal::handleRoot() {
    server_.sendHeader("Cache-Control", "no-store");
    server_.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void WebPortal::handleCaptiveRedirect() {
    server_.sendHeader("Location", "http://192.168.4.1/", true);
    server_.send(302, "text/plain", "");
}

void WebPortal::handleTimeSync() {
    String ep = server_.arg("epoch");
    if (ep.length() >= 10) {
        uint64_t sec = strtoull(ep.c_str(), nullptr, 10);
        logger_->setUnixTime(sec, static_cast<int32_t>(server_.arg("tz").toInt()), millis());
    }
    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleLive() {
    const fuel::TelemetryData& d = obd_->data();
    const fuel::SessionStats& st = logger_->stats();
    fuel::MixtureAssessment m    = fuel::classifyMixture(d, settings_->okThresholdPct, settings_->warnThresholdPct);
    uint32_t now                 = millis();
    int batt                     = 100;
#ifdef ARDUINO_ARCH_ESP32
    batt = M5Cardputer.Power.getBatteryLevel();
    if (batt < 0) batt = 0;
    if (batt > 100) batt = 100;
#endif

    String j;
    j.reserve(1200);
    char num[384];

    j += "{\"ecu\":"; j += (d.ecuConnected ? "true" : "false");
    j += ",\"demo\":"; j += (d.demoMode ? "true" : "false");
    j += ",\"baud\":"; j += String(d.activeBaudKbps);
    j += ",\"fuel\":\""; j += fuel::fuelModeName(d.fuelMode); j += "\"";

    j += ",\"mix\":{\"st\":"; j += String(static_cast<int>(m.state));
    j += ",\"lbl\":\""; sendJsonEscaped(j, m.labelPl);
    j += "\",\"det\":\""; sendJsonEscaped(j, m.detailPl);
    snprintf(num, sizeof(num), "\",\"eff\":%.2f,\"bDiff\":%.2f,\"imb\":%s}",
             static_cast<double>(m.effectiveTrimPct),
             static_cast<double>(m.bankDiffPct),
             m.bankImbalance ? "true" : "false");
    j += num;

    snprintf(num, sizeof(num),
             ",\"b1\":{\"has\":%s,\"stft\":%.2f,\"ltft\":%.2f,\"tot\":%.2f,\"hasO2\":%s,\"o2\":%.3f}",
             d.hasBank1() ? "true" : "false",
             static_cast<double>(d.stft1), static_cast<double>(d.ltft1), static_cast<double>(d.totalTrim1()),
             d.hasO2B1S1 ? "true" : "false", static_cast<double>(d.o2B1S1V));
    j += num;

    snprintf(num, sizeof(num),
             ",\"b2\":{\"has\":%s,\"stft\":%.2f,\"ltft\":%.2f,\"tot\":%.2f,\"hasO2\":%s,\"o2\":%.3f}",
             d.hasBank2() ? "true" : "false",
             static_cast<double>(d.stft2), static_cast<double>(d.ltft2), static_cast<double>(d.totalTrim2()),
             d.hasO2B2S1 ? "true" : "false", static_cast<double>(d.o2B2S1V));
    j += num;

    snprintf(num, sizeof(num),
             ",\"eng\":{\"hasRpm\":%s,\"rpm\":%.0f,\"hasMap\":%s,\"mapKpa\":%.0f,\"mapBar\":%.2f,"
             "\"hasLoad\":%s,\"load\":%.1f,\"hasSpd\":%s,\"spd\":%.0f,"
             "\"hasThr\":%s,\"thr\":%.1f,\"hasEct\":%s,\"ect\":%.0f,"
             "\"hasTim\":%s,\"tim\":%.1f,\"hasVolt\":%s,\"volt\":%.2f,\"fs1\":\"%s\"}",
             d.hasRpm ? "true" : "false", static_cast<double>(d.rpm),
             d.hasMap ? "true" : "false", static_cast<double>(d.mapKpa), static_cast<double>(d.mapBar()),
             d.hasLoad ? "true" : "false", static_cast<double>(d.loadPct),
             d.hasSpeed ? "true" : "false", static_cast<double>(d.speedKmh),
             d.hasThrottle ? "true" : "false", static_cast<double>(d.throttlePct),
             d.hasCoolant ? "true" : "false", static_cast<double>(d.coolantC),
             d.hasTiming ? "true" : "false", static_cast<double>(d.timingDeg),
             d.hasCtrlVolt ? "true" : "false", static_cast<double>(d.ctrlVoltV),
             d.hasFuelStatus ? obd::fuelSystemStatusShort(d.fuelStatus1) : "--");
    j += num;

    snprintf(num, sizeof(num),
             ",\"flt\":{\"acc\":%lu,\"ol\":%lu,\"dfco\":%lu,\"cold\":%lu,\"tr\":%lu}",
             static_cast<unsigned long>(st.acceptedMapSamples),
             static_cast<unsigned long>(st.rejOpenLoop),
             static_cast<unsigned long>(st.rejDfco),
             static_cast<unsigned long>(st.rejCold),
             static_cast<unsigned long>(st.rejTransient));
    j += num;

    j += ",\"log\":{\"on\":"; j += (logger_->isLogging() ? "true" : "false");
    j += ",\"file\":\""; sendJsonEscaped(j, logger_->activeFilename());
    snprintf(num, sizeof(num), "\",\"rows\":%lu,\"dur\":%lu,\"freeKB\":%llu,\"backend\":\"",
             static_cast<unsigned long>(logger_->sessionRows()),
             static_cast<unsigned long>(logger_->sessionDurationSec(now)),
             static_cast<unsigned long long>(logger_->freeBytes() / 1024ULL));
    j += num;
    sendJsonEscaped(j, logger_->backendName());
    j += "\",\"err\":\""; sendJsonEscaped(j, logger_->lastError()); j += "\"}";

    snprintf(num, sizeof(num),
             ",\"sys\":{\"rx\":%lu,\"tx\":%lu,\"err\":%lu,\"batt\":%d,\"cli\":%u,\"turbo\":%s}}",
             static_cast<unsigned long>(d.rxFrames),
             static_cast<unsigned long>(d.txFrames),
             static_cast<unsigned long>(d.canErrors),
             batt,
             static_cast<unsigned>(connectedClients()),
             settings_->turboObd ? "true" : "false");
    j += num;

    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json", j);
}

void WebPortal::handleHistory() {
    const fuel::HistoryRing& ring = logger_->history();
    size_t n = ring.count();

    String j;
    j.reserve(n * 34 + 16);
    j += "[";
    char item[48];
    for (size_t i = 0; i < n; ++i) {
        fuel::HistoryPoint p = ring.at(i);
        if (i > 0) j += ",";
        snprintf(item, sizeof(item), "[%d,%d,%d,%d,%u,%u,%u,%u]",
                 static_cast<int>(p.stft1_x10),
                 static_cast<int>(p.ltft1_x10),
                 static_cast<int>(p.total1_x10),
                 static_cast<int>(p.total2_x10),
                 static_cast<unsigned>(p.rpm),
                 static_cast<unsigned>(p.mapKpa),
                 static_cast<unsigned>(p.state),
                 static_cast<unsigned>(p.fuelMode));
        j += item;
    }
    j += "]";
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json", j);
}

void WebPortal::handleHeatmap() {
    const fuel::SessionStats& st = logger_->stats();
    auto appendMap = [&](String& out, const fuel::HeatmapCell map[fuel::HEATMAP_RPM_BINS][fuel::HEATMAP_MAP_BINS]) {
        out += "[";
        char cellBuf[48];
        for (size_t r = 0; r < fuel::HEATMAP_RPM_BINS; ++r) {
            if (r > 0) out += ",";
            out += "[";
            for (size_t c = 0; c < fuel::HEATMAP_MAP_BINS; ++c) {
                if (c > 0) out += ",";
                snprintf(cellBuf, sizeof(cellBuf), "[%.2f,%lu,%.2f,%lu]",
                         static_cast<double>(map[r][c].avgB1()),
                         static_cast<unsigned long>(map[r][c].samplesB1),
                         static_cast<double>(map[r][c].avgB2()),
                         static_cast<unsigned long>(map[r][c].samplesB2));
                out += cellBuf;
            }
            out += "]";
        }
        out += "]";
    };

    String j;
    j.reserve(6500);
    j += "{\"lpg\":";
    appendMap(j, st.lpgMap);
    j += ",\"pb\":";
    appendMap(j, st.pbMap);
    char flt[128];
    snprintf(flt, sizeof(flt), ",\"flt\":{\"acc\":%lu,\"ol\":%lu,\"dfco\":%lu,\"cold\":%lu,\"tr\":%lu}}",
             static_cast<unsigned long>(st.acceptedMapSamples),
             static_cast<unsigned long>(st.rejOpenLoop),
             static_cast<unsigned long>(st.rejDfco),
             static_cast<unsigned long>(st.rejCold),
             static_cast<unsigned long>(st.rejTransient));
    j += flt;

    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json", j);
}

void WebPortal::handleDtcGet() {
    const DtcState& ds = obd_->dtcState();
    String j;
    j.reserve(1024);
    j += "{\"busy\":"; j += (ds.busy ? "true" : "false");
    j += ",\"hasRes\":"; j += (ds.hasResult ? "true" : "false");
    j += ",\"stOk\":"; j += (ds.storedOk ? "true" : "false");
    j += ",\"pdOk\":"; j += (ds.pendingOk ? "true" : "false");
    j += ",\"msg\":\""; sendJsonEscaped(j, ds.message);
    j += "\",\"stored\":[";
    for (uint8_t i = 0; i < ds.storedCount; ++i) {
        if (i > 0) j += ",";
        j += "{\"c\":\""; sendJsonEscaped(j, ds.stored[i].code);
        j += "\",\"d\":\""; sendJsonEscaped(j, obd::dtcDescriptionPl(ds.stored[i].code));
        j += "\"}";
    }
    j += "],\"pending\":[";
    for (uint8_t i = 0; i < ds.pendingCount; ++i) {
        if (i > 0) j += ",";
        j += "{\"c\":\""; sendJsonEscaped(j, ds.pending[i].code);
        j += "\",\"d\":\""; sendJsonEscaped(j, obd::dtcDescriptionPl(ds.pending[i].code));
        j += "\"}";
    }
    j += "]}";
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json", j);
}

void WebPortal::handleDtcRead() {
    bool ok = obd_->requestDtcScan();
    server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

void WebPortal::handleDtcClear() {
    bool ok = obd_->requestDtcClear();
    server_.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

void WebPortal::handleFuelMode() {
    String m = server_.arg("mode");
    bool pb  = m.equalsIgnoreCase("PB");
    obd_->setFuelMode(pb ? fuel::FUEL_PB : fuel::FUEL_LPG);
    if (settings_->fuelIsPb != pb) {
        settings_->fuelIsPb = pb;
        SettingsStore::save(*settings_);
    }
    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleDemoMode() {
    bool en = (server_.arg("enabled") == "1" || server_.arg("enabled") == "true");
    obd_->setDemoMode(en);
    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleLogStart() {
    bool ok = logger_->userStart();
    server_.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

void WebPortal::handleLogStop() {
    logger_->userStop();
    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleStatsReset() {
    logger_->resetStats();
    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleFilesList() {
    auto files = logger_->listFiles();
    String j;
    j.reserve(files.size() * 96 + 128);
    char hdr[128];
    snprintf(hdr, sizeof(hdr), "{\"freeKB\":%llu,\"totalKB\":%llu,\"backend\":\"",
             static_cast<unsigned long long>(logger_->freeBytes() / 1024ULL),
             static_cast<unsigned long long>(logger_->totalBytes() / 1024ULL));
    j += hdr;
    sendJsonEscaped(j, logger_->backendName());
    j += "\",\"files\":[";

    for (size_t i = 0; i < files.size(); ++i) {
        if (i > 0) j += ",";
        j += "{\"name\":\"";
        sendJsonEscaped(j, files[i].name);
        snprintf(hdr, sizeof(hdr), "\",\"size\":%lu,\"active\":%s}",
                 static_cast<unsigned long>(files[i].sizeBytes),
                 files[i].active ? "true" : "false");
        j += hdr;
    }
    j += "]}";
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json", j);
}

void WebPortal::handleFileDownload() {
    String rawName = server_.arg("name");
    char safe[65];
    if (!fuel::sanitizeLogFilename(rawName.c_str(), safe, sizeof(safe))) {
        server_.send(400, "text/plain", "Nieprawidlowa nazwa pliku");
        return;
    }

    File f = logger_->openForRead(safe);
    if (!f) {
        server_.send(404, "text/plain", "Plik nie istnieje");
        return;
    }

    if (server_.arg("inline") != "1") {
        char disp[112];
        snprintf(disp, sizeof(disp), "attachment; filename=\"%s\"", safe);
        server_.sendHeader("Content-Disposition", disp);
    }
    server_.sendHeader("Cache-Control", "no-store");

    // The active file may grow while being sent: send exactly the announced size
    size_t left = f.size();
    server_.setContentLength(left);
    server_.send(200, "text/csv; charset=utf-8", "");

    static uint8_t buf[2048];
    auto client = server_.client();
    logger_->setReading(true);
    while (left > 0 && client.connected()) {
        size_t want = (left < sizeof(buf)) ? left : sizeof(buf);
        size_t got  = f.read(buf, want);
        if (got == 0 || got > want || client.write(buf, got) != got) break;
        left -= got;
        if (background_) background_();
    }
    logger_->setReading(false);
    f.close();
    if (left > 0) client.stop(); // Incomplete: let the browser report a failed download
}

void WebPortal::handleFileDelete() {
    String rawName = server_.arg("name");
    char err[64] = {0};
    if (!logger_->deleteFile(rawName.c_str(), err, sizeof(err))) {
        server_.send(400, "text/plain", err);
        return;
    }
    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleSettingsGet() {
    String j;
    j.reserve(320);
    char num[240];
    snprintf(num, sizeof(num),
             "{\"canBaud\":%u,\"canId\":%u,\"swapPins\":%s,\"turboObd\":%s,"
             "\"okThr\":%.1f,\"warnThr\":%.1f,\"stagFilt\":%s,\"minEct\":%u,"
             "\"logMs\":%u,\"autoLog\":%s,\"buzzer\":%s,\"ssid\":\"",
             static_cast<unsigned>(settings_->canBaudMode),
             static_cast<unsigned>(settings_->canIdMode),
             settings_->swapCanPins ? "true" : "false",
             settings_->turboObd ? "true" : "false",
             static_cast<double>(settings_->okThresholdPct),
             static_cast<double>(settings_->warnThresholdPct),
             settings_->stagFilterEnabled ? "true" : "false",
             static_cast<unsigned>(settings_->minCoolantC),
             static_cast<unsigned>(settings_->logIntervalMs),
             settings_->autoLog ? "true" : "false",
             settings_->buzzerAlert ? "true" : "false");
    j += num;
    sendJsonEscaped(j, settings_->apSsid);
    j += "\"}";

    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json", j);
}

void WebPortal::handleSettingsPost() {
    AppSettings next = *settings_;
    bool canChanged  = false;
    bool wifiChanged = false;

    if (server_.hasArg("canBaud")) {
        uint8_t v = static_cast<uint8_t>(server_.arg("canBaud").toInt());
        if (v != next.canBaudMode) { next.canBaudMode = v; canChanged = true; }
    }
    if (server_.hasArg("canId")) {
        uint8_t v = static_cast<uint8_t>(server_.arg("canId").toInt());
        if (v != next.canIdMode) { next.canIdMode = v; canChanged = true; }
    }
    if (server_.hasArg("swapPins")) {
        bool v = (server_.arg("swapPins") == "1");
        if (v != next.swapCanPins) { next.swapCanPins = v; canChanged = true; }
    }
    if (server_.hasArg("turboObd")) {
        bool v = (server_.arg("turboObd") == "1");
        if (v != next.turboObd) { next.turboObd = v; canChanged = true; }
    }
    if (server_.hasArg("okThr"))    next.okThresholdPct    = server_.arg("okThr").toFloat();
    if (server_.hasArg("warnThr"))  next.warnThresholdPct  = server_.arg("warnThr").toFloat();
    if (server_.hasArg("stagFilt")) next.stagFilterEnabled = (server_.arg("stagFilt") == "1");
    if (server_.hasArg("minEct"))   next.minCoolantC       = static_cast<uint8_t>(server_.arg("minEct").toInt());
    if (server_.hasArg("logMs"))    next.logIntervalMs     = static_cast<uint16_t>(server_.arg("logMs").toInt());
    if (server_.hasArg("autoLog"))  next.autoLog           = (server_.arg("autoLog") == "1");
    if (server_.hasArg("buzzer"))   next.buzzerAlert       = (server_.arg("buzzer") == "1");

    if (server_.hasArg("ssid")) {
        String s = server_.arg("ssid");
        s.trim();
        if (s.length() > 0 && strcmp(s.c_str(), next.apSsid) != 0) {
            strncpy(next.apSsid, s.c_str(), sizeof(next.apSsid) - 1);
            next.apSsid[sizeof(next.apSsid) - 1] = '\0';
            wifiChanged = true;
        }
    }

    SettingsStore::clamp(next);
    *settings_ = next;
    SettingsStore::save(*settings_);

    if (wifiChanged) {
        server_.send(200, "text/plain", "Zapisano! Zrestartuj Cardputer aby zastosowac nowa nazwe WiFi.");
    } else {
        server_.send(200, "text/plain", "Zapisano i zastosowano ustawienia!");
    }

    if (onSettingsChanged_) {
        onSettingsChanged_(canChanged, wifiChanged);
    }
}
