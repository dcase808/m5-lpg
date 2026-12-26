#include "settings_store.h"

#include <Preferences.h>
#include <string.h>

static constexpr char NVS_NAMESPACE[] = "fueltrim";

static void copyBounded(char* dst, size_t dstSize, const String& src, const char* fallback) {
    if (dstSize == 0) return;
    const char* s = (src.length() > 0) ? src.c_str() : fallback;
    strncpy(dst, s, dstSize - 1);
    dst[dstSize - 1] = '\0';
}

void SettingsStore::clamp(AppSettings& s) {
    if (s.apSsid[0] == '\0') {
        strncpy(s.apSsid, DEFAULT_AP_SSID, sizeof(s.apSsid) - 1);
        s.apSsid[sizeof(s.apSsid) - 1] = '\0';
    }

    if (s.canBaudMode > CAN_BAUD_125K) s.canBaudMode = CAN_BAUD_AUTO;
    if (s.canIdMode > CAN_ID_29BIT) s.canIdMode = CAN_ID_AUTO;

    if (s.okThresholdPct < 2.0f) s.okThresholdPct = 2.0f;
    if (s.okThresholdPct > 15.0f) s.okThresholdPct = 15.0f;
    if (s.warnThresholdPct < s.okThresholdPct + 2.0f) {
        s.warnThresholdPct = s.okThresholdPct + 3.0f;
    }
    if (s.warnThresholdPct > 30.0f) s.warnThresholdPct = 30.0f;

    if (s.minCoolantC < 40) s.minCoolantC = 40;
    if (s.minCoolantC > 100) s.minCoolantC = 100;

    if (s.logIntervalMs < 100) s.logIntervalMs = 100;
    if (s.logIntervalMs > 5000) s.logIntervalMs = 5000;
}

bool SettingsStore::load(AppSettings& s) {
    setDefaultSettings(s);

    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, true)) {
        return false;
    }

    copyBounded(s.apSsid, sizeof(s.apSsid), prefs.getString("ap_ssid", DEFAULT_AP_SSID), DEFAULT_AP_SSID);

    s.wifiEnabled       = prefs.getBool("wifi_en", true);
    s.canBaudMode       = prefs.getUChar("can_baud", CAN_BAUD_AUTO);
    s.canIdMode         = prefs.getUChar("can_id", CAN_ID_AUTO);
    s.swapCanPins       = prefs.getBool("can_swap", false);
    s.turboObd          = prefs.getBool("turbo", false);
    s.okThresholdPct    = prefs.getFloat("ok_thr", 5.0f);
    s.warnThresholdPct  = prefs.getFloat("warn_thr", 10.0f);
    s.stagFilterEnabled = prefs.getBool("stag_flt", true);
    s.minCoolantC       = prefs.getUChar("min_ect", 80);
    s.logIntervalMs     = prefs.getUShort("log_ms", 200);
    s.autoLog           = prefs.getBool("auto_log", true);
    s.buzzerAlert       = prefs.getBool("buz_alrt", false);
    s.fuelIsPb          = prefs.getBool("fuel_pb", false);
    s.flipScreen180     = prefs.getBool("flip180", false);

    prefs.end();
    clamp(s);
    return true;
}

bool SettingsStore::save(const AppSettings& raw) {
    AppSettings s = raw;
    clamp(s);

    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, false)) {
        return false;
    }

    prefs.putString("ap_ssid", s.apSsid);
    prefs.putBool("wifi_en", s.wifiEnabled);
    prefs.putUChar("can_baud", s.canBaudMode);
    prefs.putUChar("can_id", s.canIdMode);
    prefs.putBool("can_swap", s.swapCanPins);
    prefs.putBool("turbo", s.turboObd);
    prefs.putFloat("ok_thr", s.okThresholdPct);
    prefs.putFloat("warn_thr", s.warnThresholdPct);
    prefs.putBool("stag_flt", s.stagFilterEnabled);
    prefs.putUChar("min_ect", s.minCoolantC);
    prefs.putUShort("log_ms", s.logIntervalMs);
    prefs.putBool("auto_log", s.autoLog);
    prefs.putBool("buz_alrt", s.buzzerAlert);
    prefs.putBool("fuel_pb", s.fuelIsPb);
    prefs.putBool("flip180", s.flipScreen180);

    prefs.end();
    return true;
}
