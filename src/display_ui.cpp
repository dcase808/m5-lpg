#include "display_ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static constexpr int SCREEN_W = 240;
static constexpr int SCREEN_H = 135;

// RGB565 colors
static constexpr uint16_t COL_BG      = 0x0861; // Deep navy-slate
static constexpr uint16_t COL_CARD    = 0x10E3;
static constexpr uint16_t COL_BORDER  = 0x29A7;
static constexpr uint16_t COL_TEXT    = 0xFFFF;
static constexpr uint16_t COL_MUTED   = 0x9CF3;
static constexpr uint16_t COL_OK      = 0x1E29; // Green
static constexpr uint16_t COL_OK_BG   = 0x0AE4;
static constexpr uint16_t COL_LEAN    = 0xF9A6; // Red
static constexpr uint16_t COL_LEAN_BG = 0x8041;
static constexpr uint16_t COL_LEANS   = 0xFBA0; // Orange
static constexpr uint16_t COL_RICH    = 0x3C7F; // Blue
static constexpr uint16_t COL_RICH_BG = 0x11D1;
static constexpr uint16_t COL_OL      = 0xFDE0; // Yellow
static constexpr uint16_t COL_OL_BG   = 0x72A0;
static constexpr uint16_t COL_LPG     = 0x15AE; // Emerald
static constexpr uint16_t COL_PB      = 0xECA0; // Amber

DisplayUi::DisplayUi()
    : canvas_(&M5Cardputer.Display),
      canvasReady_(false),
      baseRotation_(0),
      page_(PAGE_LIVE),
      lastDrawMs_(0),
      lastBeepMs_(0),
      toastUntilMs_(0) {
    toastText_[0] = '\0';
}

void DisplayUi::begin(bool flip180) {
    // Auto-detect landscape base rotation across M5GFX 0.2.x (portrait start) and 0.3.x+ (offset_rotation=1)
    if (M5Cardputer.Display.width() < M5Cardputer.Display.height()) {
        baseRotation_ = (M5Cardputer.Display.getRotation() + 1) & 3;
    } else {
        baseRotation_ = M5Cardputer.Display.getRotation() & 3;
    }
    applyRotation(flip180);

    M5Cardputer.Display.setBrightness(200);
    canvas_.setColorDepth(8); // 32 KB sprite in SRAM (zero PSRAM needed, flicker-free)
    canvasReady_ = (canvas_.createSprite(SCREEN_W, SCREEN_H) != nullptr);
    if (!canvasReady_) {
        M5Cardputer.Display.fillScreen(COL_BG);
    }
}

void DisplayUi::applyRotation(bool flip180) {
    uint8_t rot = (baseRotation_ + (flip180 ? 2 : 0)) & 3;
    M5Cardputer.Display.setRotation(rot);
    lastDrawMs_ = 0;
}

void DisplayUi::setPage(UiPage page) {
    if (page < PAGE_COUNT) {
        page_       = page;
        lastDrawMs_ = 0; // Force immediate redraw
    }
}

void DisplayUi::nextPage() {
    page_       = static_cast<UiPage>((static_cast<uint8_t>(page_) + 1) % PAGE_COUNT);
    lastDrawMs_ = 0;
}

void DisplayUi::showToast(const char* text, uint32_t durationMs) {
    strncpy(toastText_, text, sizeof(toastText_) - 1);
    toastText_[sizeof(toastText_) - 1] = '\0';
    toastUntilMs_ = millis() + durationMs;
    lastDrawMs_   = 0;
}

uint16_t DisplayUi::stateBgColor(fuel::MixtureState st) const {
    switch (st) {
        case fuel::MIX_LEAN_STRONG: return COL_LEAN_BG;
        case fuel::MIX_LEAN_SLIGHT: return 0x7980;
        case fuel::MIX_STOICH:      return COL_OK_BG;
        case fuel::MIX_RICH_SLIGHT: return 0x0A50;
        case fuel::MIX_RICH_STRONG: return COL_RICH_BG;
        case fuel::MIX_OPEN_LOOP:   return COL_OL_BG;
        default:                    return COL_CARD;
    }
}

uint16_t DisplayUi::trimTextColor(float pct, const AppSettings& settings) const {
    if (pct >= settings.warnThresholdPct)  return COL_LEAN;
    if (pct > settings.okThresholdPct)     return COL_LEANS;
    if (pct <= -settings.warnThresholdPct) return COL_RICH;
    if (pct < -settings.okThresholdPct)    return 0x5EBF;
    return COL_OK;
}

void DisplayUi::drawTopBar(const CanObd& obd, const DataLogger& logger, const WebPortal& portal) {
    const fuel::TelemetryData& d = obd.data();
    canvas_.fillRect(0, 0, SCREEN_W, 16, 0x0021);
    canvas_.drawFastHLine(0, 16, SCREEN_W, COL_BORDER);

    // Fuel badge (LPG / PB)
    bool isPb = (d.fuelMode == fuel::FUEL_PB);
    canvas_.fillRoundRect(2, 2, 28, 12, 3, isPb ? COL_PB : COL_LPG);
    canvas_.setTextColor(0x0000);
    canvas_.setTextSize(1);
    canvas_.setCursor(isPb ? 9 : 6, 4);
    canvas_.print(isPb ? "PB" : "LPG");

    // ECU / DEMO pill
    canvas_.setCursor(34, 4);
    if (d.demoMode) {
        canvas_.setTextColor(COL_OL);
        canvas_.print("DEMO");
    } else if (d.ecuConnected) {
        canvas_.setTextColor(COL_OK);
        canvas_.printf("%luk", static_cast<unsigned long>(d.activeBaudKbps));
    } else {
        canvas_.setTextColor(COL_MUTED);
        canvas_.print("NO-CAN");
    }

    // REC indicator
    if (logger.isLogging()) {
        canvas_.fillCircle(82, 8, 3, COL_LEAN);
        canvas_.setTextColor(COL_LEAN);
        canvas_.setCursor(88, 4);
        canvas_.print("REC");
    } else {
        canvas_.setTextColor(COL_MUTED);
        canvas_.setCursor(82, 4);
        canvas_.print("STOP");
    }

    // Page indicator (1/4)
    canvas_.setTextColor(COL_MUTED);
    canvas_.setCursor(124, 4);
    canvas_.printf("[%u/4]", static_cast<unsigned>(page_) + 1);

    // WiFi & Battery
    canvas_.setCursor(160, 4);
    if (portal.isRunning()) {
        canvas_.setTextColor(portal.connectedClients() > 0 ? COL_OK : COL_RICH);
        canvas_.printf("W:%u", static_cast<unsigned>(portal.connectedClients()));
    } else {
        canvas_.setTextColor(COL_MUTED);
        canvas_.print("W:--");
    }

    int batt = M5Cardputer.Power.getBatteryLevel();
    if (batt < 0) batt = 0;
    if (batt > 100) batt = 100;
    canvas_.setTextColor(batt < 20 ? COL_LEAN : COL_TEXT);
    canvas_.setCursor(196, 4);
    canvas_.printf("%3d%%", batt);
}

void DisplayUi::drawPageLive(const AppSettings& settings,
                             const fuel::TelemetryData& d,
                             const fuel::MixtureAssessment& m) {
    // Big Rich / OK / Lean banner
    uint16_t bg = stateBgColor(m.state);
    canvas_.fillRoundRect(3, 19, SCREEN_W - 6, 26, 5, bg);
    canvas_.drawRoundRect(3, 19, SCREEN_W - 6, 26, 5, COL_BORDER);

    canvas_.setTextColor(COL_TEXT);
    canvas_.setTextSize(2);
    canvas_.setCursor(9, 24);
    canvas_.print(m.labelPl);

    // Worst-bank effective total trim on right of banner
    if (d.hasBank1() || d.hasBank2()) {
        char buf[12];
        snprintf(buf, sizeof(buf), "%+.1f%%", static_cast<double>(m.effectiveTrimPct));
        int tw = static_cast<int>(strlen(buf)) * 12;
        canvas_.setCursor(SCREEN_W - 9 - tw, 24);
        canvas_.print(buf);
    }

    // Dual-Bank V6 boxes (Bank 1 left, Bank 2 right)
    auto drawBankBox = [&](int x, const char* title, bool hasT, float stft, float ltft, float tot, bool hasO2, float o2v) {
        canvas_.fillRoundRect(x, 48, 115, 48, 4, COL_CARD);
        canvas_.drawRoundRect(x, 48, 115, 48, 4, COL_BORDER);

        canvas_.setTextSize(1);
        canvas_.setTextColor(COL_MUTED);
        canvas_.setCursor(x + 4, 51);
        canvas_.print(title);

        if (hasO2) {
            canvas_.setTextColor(o2v < 0.35f ? COL_LEAN : (o2v > 0.70f ? COL_RICH : COL_OK));
            canvas_.setCursor(x + 74, 51);
            canvas_.printf("%.2fV", static_cast<double>(o2v));
        }

        canvas_.setTextSize(2);
        canvas_.setCursor(x + 4, 62);
        if (hasT) {
            canvas_.setTextColor(trimTextColor(tot, settings));
            canvas_.printf("%+.1f%%", static_cast<double>(tot));
        } else {
            canvas_.setTextColor(COL_MUTED);
            canvas_.print("--.-%");
        }

        canvas_.setTextSize(1);
        canvas_.setTextColor(COL_TEXT);
        canvas_.setCursor(x + 4, 83);
        if (hasT) {
            canvas_.printf("S:%+.0f L:%+.0f", static_cast<double>(stft), static_cast<double>(ltft));
        } else {
            canvas_.print("S:--  L:--");
        }
    };

    drawBankBox(3,   "B1 1-3-5", d.hasBank1(), d.stft1, d.ltft1, d.totalTrim1(), d.hasO2B1S1, d.o2B1S1V);
    drawBankBox(122, "B2 2-4-6", d.hasBank2(), d.stft2, d.ltft2, d.totalTrim2(), d.hasO2B2S1, d.o2B2S1V);

    // Rich <-> Stoich <-> Lean horizontal gauge bar (-25% .. +25%)
    const int bx = 4, by = 99, bw = 232, bh = 10;
    canvas_.fillRect(bx, by, 76, bh, COL_RICH_BG);
    canvas_.fillRect(bx + 76, by, 80, bh, COL_OK_BG);
    canvas_.fillRect(bx + 156, by, 76, bh, COL_LEAN_BG);
    canvas_.drawRect(bx, by, bw, bh, COL_BORDER);
    canvas_.drawFastVLine(bx + bw / 2, by, bh, COL_TEXT);

    auto drawMarker = [&](float trim, uint16_t col) {
        float clamped = trim;
        if (clamped < -25.0f) clamped = -25.0f;
        if (clamped > 25.0f) clamped = 25.0f;
        int mx = bx + static_cast<int>(((clamped + 25.0f) / 50.0f) * (bw - 4)) + 2;
        canvas_.fillRect(mx - 2, by - 1, 5, bh + 2, col);
    };
    if (d.hasBank2()) drawMarker(d.totalTrim2(), COL_OL);
    if (d.hasBank1()) drawMarker(d.totalTrim1(), COL_TEXT);

    // Bottom engine strip (RPM, MAP bar, Coolant, B1-B2 diff)
    canvas_.setTextSize(1);
    canvas_.setCursor(4, 114);
    canvas_.setTextColor(COL_TEXT);
    if (d.hasRpm) {
        canvas_.printf("RPM:%4.0f ", static_cast<double>(d.rpm));
    } else {
        canvas_.print("RPM:---- ");
    }
    if (d.hasMap) {
        canvas_.printf("MAP:%.2fb ", static_cast<double>(d.mapBar()));
    } else {
        canvas_.print("MAP:-.-- ");
    }
    if (d.hasCoolant) {
        canvas_.printf("T:%2.0fC", static_cast<double>(d.coolantC));
    } else {
        canvas_.print("T:--C");
    }

    canvas_.setCursor(4, 125);
    if (d.hasBank1() && d.hasBank2()) {
        canvas_.setTextColor(m.bankImbalance ? COL_LEANS : COL_MUTED);
        canvas_.printf("B1-B2:%+.1f%% %s", static_cast<double>(m.bankDiffPct),
                       m.bankImbalance ? "ASYMETRIA!" : "OK");
    } else {
        canvas_.setTextColor(COL_MUTED);
        canvas_.print("[F]LPG/PB [R]Rec [Tab]Strona");
    }
}

void DisplayUi::drawPageGraph(const AppSettings& settings,
                              const fuel::TelemetryData& d,
                              const DataLogger& logger) {
    (void)settings;
    const int gx = 24, gy = 20, gw = 212, gh = 92;
    canvas_.fillRect(gx, gy, gw, gh, 0x0000);
    canvas_.drawRect(gx, gy, gw, gh, COL_BORDER);

    auto yOf = [&](float pct) -> int {
        if (pct > 25.0f) pct = 25.0f;
        if (pct < -25.0f) pct = -25.0f;
        return gy + static_cast<int>((1.0f - (pct + 25.0f) / 50.0f) * (gh - 2)) + 1;
    };

    // +/-5% OK green band
    int yP5 = yOf(5.0f);
    int yM5 = yOf(-5.0f);
    canvas_.fillRect(gx + 1, yP5, gw - 2, yM5 - yP5, 0x01C0);
    canvas_.drawFastHLine(gx + 1, yOf(0.0f), gw - 2, COL_BORDER);
    canvas_.drawFastHLine(gx + 1, yOf(10.0f), gw - 2, 0x4000);
    canvas_.drawFastHLine(gx + 1, yOf(-10.0f), gw - 2, 0x00A8);

    canvas_.setTextSize(1);
    canvas_.setTextColor(COL_MUTED);
    canvas_.setCursor(1, yOf(20.0f) - 3); canvas_.print("+20");
    canvas_.setCursor(6, yOf(0.0f) - 3);  canvas_.print(" 0");
    canvas_.setCursor(1, yOf(-20.0f) - 3); canvas_.print("-20");

    const fuel::HistoryRing& ring = logger.history();
    size_t cnt = ring.count();
    if (cnt >= 2) {
        int prevX = gx + 1;
        int prevY1 = yOf(ring.at(0).total1_x10 * 0.1f);
        int prevY2 = yOf(ring.at(0).total2_x10 * 0.1f);
        for (size_t i = 1; i < cnt; ++i) {
            fuel::HistoryPoint p = ring.at(i);
            int x  = gx + 1 + static_cast<int>((i * (gw - 3)) / (cnt - 1));
            int y1 = yOf(p.total1_x10 * 0.1f);
            int y2 = yOf(p.total2_x10 * 0.1f);
            canvas_.drawLine(prevX, prevY2, x, y2, COL_OL);
            canvas_.drawLine(prevX, prevY1, x, y1, COL_TEXT);
            prevX  = x;
            prevY1 = y1;
            prevY2 = y2;
        }
    }

    canvas_.setCursor(4, 116);
    canvas_.setTextColor(COL_TEXT);
    canvas_.printf("B1:%+.1f%% ", static_cast<double>(d.totalTrim1()));
    canvas_.setTextColor(COL_OL);
    canvas_.printf("B2:%+.1f%% ", static_cast<double>(d.totalTrim2()));
    canvas_.setTextColor(COL_MUTED);
    canvas_.printf("MAP:%.2fb", static_cast<double>(d.mapBar()));
}

void DisplayUi::drawPageWifiLog(const AppSettings& settings,
                                const DataLogger& logger,
                                const WebPortal& portal) {
    canvas_.setTextSize(1);
    canvas_.setCursor(4, 21);
    canvas_.setTextColor(COL_RICH);
    canvas_.print("WIFI AP (OTWARTA - BEZ HASLA)");

    canvas_.setTextColor(COL_TEXT);
    canvas_.setCursor(4, 36);
    canvas_.printf("SSID:  %s", settings.apSsid);
    canvas_.setCursor(4, 49);
    canvas_.printf("Adres: http://%s", portal.apIpString());
    canvas_.setCursor(4, 62);
    canvas_.printf("lub:   http://%s.local", DEFAULT_MDNS_HOST);

    canvas_.drawFastHLine(4, 78, SCREEN_W - 8, COL_BORDER);

    canvas_.setTextColor(COL_OK);
    canvas_.setCursor(4, 85);
    canvas_.printf("Pamiec: %s (%.1f MB)", logger.backendName(),
                   static_cast<double>(logger.freeBytes()) / (1024.0 * 1024.0));

    canvas_.setTextColor(COL_TEXT);
    canvas_.setCursor(4, 98);
    if (logger.isLogging()) {
        canvas_.printf("Plik: %s", logger.activeFilename());
        canvas_.setCursor(4, 110);
        canvas_.printf("Wiersze: %lu  Czas: %lus",
                       static_cast<unsigned long>(logger.sessionRows()),
                       static_cast<unsigned long>(logger.sessionDurationSec(millis())));
    } else {
        canvas_.print("Zapis zatrzymany (wcisnij R / G0)");
    }

    if (logger.lastError()[0]) {
        canvas_.setTextColor(COL_LEAN);
        canvas_.setCursor(4, 123);
        canvas_.print(logger.lastError());
    }
}

void DisplayUi::drawPageCanHelp(const AppSettings& settings, const CanObd& obd) {
    const fuel::TelemetryData& d = obd.data();
    canvas_.setTextSize(1);
    canvas_.setCursor(4, 21);
    canvas_.setTextColor(COL_OL);
    canvas_.print("CAN OBD-II (3.6 ERB / CA-IS3050G)");

    canvas_.setTextColor(COL_TEXT);
    canvas_.setCursor(4, 33);
    canvas_.printf("Status: %s", obd.statusText());
    canvas_.setCursor(4, 44);
    canvas_.printf("Piny:   TX=G%d  RX=G%d (%s)",
                   obd.txPin(), obd.rxPin(),
                   settings.swapCanPins ? "SWAP" : "GROVE");
    canvas_.setCursor(4, 55);
    canvas_.printf("Ramki:  RX=%lu TX=%lu ERR=%lu",
                   static_cast<unsigned long>(d.rxFrames),
                   static_cast<unsigned long>(d.txFrames),
                   static_cast<unsigned long>(d.canErrors));

    canvas_.drawFastHLine(4, 68, SCREEN_W - 8, COL_BORDER);
    canvas_.setTextColor(COL_RICH);
    canvas_.setCursor(4, 73);
    canvas_.print("SKROTY KLAWIATURY:");
    canvas_.setTextColor(COL_TEXT);
    canvas_.setCursor(4, 85);
    canvas_.print("[1-4/Tab] Ekran   [F] LPG <-> PB");
    canvas_.setCursor(4, 96);
    canvas_.print("[R / G0]  Zapis   [D] Tryb DEMO");
    canvas_.setCursor(4, 107);
    canvas_.print("[B] CAN Baud      [S] Zamien TX/RX");
    canvas_.setCursor(4, 118);
    canvas_.print("[W] WiFi  [M] Buzzer  [O] Obrot180");
}

void DisplayUi::drawToast(uint32_t nowMs) {
    if (toastText_[0] == '\0' || nowMs >= toastUntilMs_) return;
    int tw = static_cast<int>(strlen(toastText_)) * 6 + 14;
    if (tw > SCREEN_W - 8) tw = SCREEN_W - 8;
    int tx = (SCREEN_W - tw) / 2;
    canvas_.fillRoundRect(tx, SCREEN_H - 22, tw, 18, 4, 0x0000);
    canvas_.drawRoundRect(tx, SCREEN_H - 22, tw, 18, 4, COL_OK);
    canvas_.setTextSize(1);
    canvas_.setTextColor(COL_TEXT);
    canvas_.setCursor(tx + 7, SCREEN_H - 17);
    canvas_.print(toastText_);
}

void DisplayUi::update(uint32_t nowMs,
                       const AppSettings& settings,
                       const CanObd& obd,
                       const fuel::MixtureAssessment& assess,
                       const DataLogger& logger,
                       const WebPortal& portal) {
    // Optional audible lean warning on Cardputer-Adv speaker
    if (settings.buzzerAlert &&
        assess.state == fuel::MIX_LEAN_STRONG &&
        (nowMs - lastBeepMs_ >= 3000UL)) {
        lastBeepMs_ = nowMs;
        M5Cardputer.Speaker.tone(1800, 65);
    }

    if (nowMs - lastDrawMs_ < 160) return;
    lastDrawMs_ = nowMs;

    if (!canvasReady_) return;

    canvas_.fillScreen(COL_BG);
    drawTopBar(obd, logger, portal);

    switch (page_) {
        case PAGE_LIVE:     drawPageLive(settings, obd.data(), assess); break;
        case PAGE_GRAPH:    drawPageGraph(settings, obd.data(), logger); break;
        case PAGE_WIFI_LOG: drawPageWifiLog(settings, logger, portal); break;
        case PAGE_CAN_HELP: drawPageCanHelp(settings, obd); break;
        default:            break;
    }

    drawToast(nowMs);
    canvas_.pushSprite(0, 0);
}
