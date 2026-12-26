#include <Arduino.h>
#include <M5Cardputer.h>

#include "can_obd.h"
#include "config.h"
#include "data_logger.h"
#include "display_ui.h"
#include "fuel_trim.h"
#include "settings_store.h"
#include "web_portal.h"

static AppSettings gSettings;
static CanObd      gObd;
static DataLogger  gLogger;
static WebPortal   gPortal;
static DisplayUi   gUi;

static void onWebSettingsChanged(bool canChanged, bool wifiChanged) {
    if (canChanged) {
        gObd.reconfigure(gSettings);
        gUi.showToast("Zastosowano ustawienia CAN");
    } else if (wifiChanged) {
        gUi.showToast("Nowe WiFi po restarcie");
    } else {
        gUi.showToast("Zapisano ustawienia");
    }
}

static const char* baudModeLabel(uint8_t mode) {
    switch (mode) {
        case CAN_BAUD_500K: return "CAN: 500 kbps";
        case CAN_BAUD_250K: return "CAN: 250 kbps";
        case CAN_BAUD_125K: return "CAN: 125 kbps";
        default:            return "CAN: AUTO (500/250k)";
    }
}

static void toggleLogging() {
    if (gLogger.isLogging()) {
        gLogger.userStop();
        gUi.showToast("Zapis CSV ZATRZYMANY");
    } else {
        if (gLogger.userStart()) {
            gUi.showToast("Zapis CSV START");
        } else {
            gUi.showToast("Blad startu zapisu!");
        }
    }
}

static void handleKeyboard() {
    // Physical G0 button: quick Start / Stop CSV logging
    if (M5Cardputer.BtnA.wasPressed()) {
        toggleLogging();
    }

    if (!M5Cardputer.Keyboard.isChange() || !M5Cardputer.Keyboard.isPressed()) {
        return;
    }

    Keyboard_Class::KeysState ks = M5Cardputer.Keyboard.keysState();
    if (ks.tab) {
        gUi.nextPage();
        return;
    }

    for (char raw : ks.word) {
        char c = (raw >= 'A' && raw <= 'Z') ? static_cast<char>(raw - 'A' + 'a') : raw;
        switch (c) {
            case '1': gUi.setPage(PAGE_LIVE); break;
            case '2': gUi.setPage(PAGE_GRAPH); break;
            case '3': gUi.setPage(PAGE_WIFI_LOG); break;
            case '4': gUi.setPage(PAGE_CAN_HELP); break;

            case 'f': {
                fuel::FuelMode next = (gObd.fuelMode() == fuel::FUEL_LPG)
                                          ? fuel::FUEL_PB
                                          : fuel::FUEL_LPG;
                gObd.setFuelMode(next);
                gSettings.fuelIsPb = (next == fuel::FUEL_PB);
                SettingsStore::save(gSettings);
                gUi.showToast(next == fuel::FUEL_PB ? "Paliwo: BENZYNA (PB)" : "Paliwo: GAZ (LPG)");
                break;
            }

            case 'r':
                toggleLogging();
                break;

            case 'd': {
                bool nextDemo = !gObd.isDemoMode();
                gObd.setDemoMode(nextDemo);
                gUi.showToast(nextDemo ? "Tryb DEMO 3.6 ERB: ON" : "Tryb DEMO: OFF (CAN)");
                break;
            }

            case 'b': {
                gSettings.canBaudMode = (gSettings.canBaudMode + 1) % 4;
                SettingsStore::save(gSettings);
                gObd.reconfigure(gSettings);
                gUi.showToast(baudModeLabel(gSettings.canBaudMode));
                break;
            }

            case 's': {
                gSettings.swapCanPins = !gSettings.swapCanPins;
                SettingsStore::save(gSettings);
                gObd.reconfigure(gSettings);
                gUi.showToast(gSettings.swapCanPins ? "CAN TX=G1 RX=G2 (SWAP)" : "CAN TX=G2 RX=G1 (GROVE)");
                break;
            }

            case 'w': {
                gSettings.wifiEnabled = !gSettings.wifiEnabled;
                SettingsStore::save(gSettings);
                if (gSettings.wifiEnabled) {
                    gPortal.begin(gSettings, gObd, gLogger);
                    gUi.showToast("WiFi AP: WLACZONE");
                } else {
                    gPortal.stop();
                    gUi.showToast("WiFi AP: WYLACZONE");
                }
                break;
            }

            case 'm': {
                gSettings.buzzerAlert = !gSettings.buzzerAlert;
                SettingsStore::save(gSettings);
                gUi.showToast(gSettings.buzzerAlert ? "Buzzer ubogo: ON" : "Buzzer ubogo: OFF");
                break;
            }

            case 'o': {
                gSettings.flipScreen180 = !gSettings.flipScreen180;
                SettingsStore::save(gSettings);
                gUi.applyRotation(gSettings.flipScreen180);
                gUi.showToast(gSettings.flipScreen180 ? "Ekran: obroc. 180" : "Ekran: normalny");
                break;
            }

            default:
                break;
        }
    }
}

static void serviceTelemetry() {
    uint32_t now = millis();
    gObd.update(now);
    fuel::MixtureAssessment assess = fuel::classifyMixture(
        gObd.data(), gSettings.okThresholdPct, gSettings.warnThresholdPct);
    gLogger.update(now, gObd.data(), assess, gSettings);
    gUi.update(now, gSettings, gObd, assess, gLogger, gPortal);
}

void setup() {
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true); // Enable Cardputer-Adv TCA8418 I2C keyboard
    Serial.begin(115200);

    SettingsStore::load(gSettings);

    gUi.begin(gSettings.flipScreen180);
    gUi.showToast("M5 FuelTrim 3.6 ERB");

    gLogger.begin();
    gObd.setFuelMode(gSettings.fuelIsPb ? fuel::FUEL_PB : fuel::FUEL_LPG);
    gObd.begin(gSettings);

    gPortal.setSettingsChangedCallback(onWebSettingsChanged);
    gPortal.setBackgroundCallback(serviceTelemetry);
    if (gSettings.wifiEnabled) {
        gPortal.begin(gSettings, gObd, gLogger);
    }
}

void loop() {
    M5Cardputer.update();
    handleKeyboard();
    serviceTelemetry();
    gPortal.update();
}
