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
    // WPA2 AP password must be either empty (open) or >= 8 chars
    size_t passLen = strlen(s.apPass);
    if (passLen > 0 && passLen < 8) {
        strncpy(s.apPass, DEFAULT_AP_PASS, sizeof(s.apPass) - 1);
        s.apPass[sizeof(s.apPass) - 1] = '\0';
    }
    if (s.webUser[0] == '\0') {
        strncpy(s.webUser, DEFAULT_WEB_USER, sizeof(s.webUser) - 1);
        s.webUser[sizeof(s.webUser) - 1] = '\0';
    }
    if (s.webPass[0] == '\0') {
        strncpy(s.webPass, DEFAULT_WEB_PASS, sizeof(s.webPass) - 1);
        s.webPass[sizeof(s.webPass) - 1] = '\0';
    }

    if (s.canBaudMode > CAN_BAUD_125K) s.canBaudMode = CAN_BAUD_AUTO;
    if (s.canIdMode > CAN_ID_29BIT) s.canIdMode = CAN_ID_AUTO;

    if (s.okThresholdPct < 2.0f) s.okThresholdPct = 2.0f;
    if (s.okThresholdPct > 15.0f) s.okThresholdPct = 15.0f;
    if (s.warnThresholdPct < s.okThresholdPct + 2.0f) {
        s.warnThresholdPct = s.okThresholdPct + 3.0f;
    }
    if (s.warnThresholdPct > 30.0f) s.warnThresholdPct = 30.0f;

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
    String storedPass = prefs.getString("ap_pass", DEFAULT_AP_PASS);
    strncpy(s.apPass, storedPass.c_str(), sizeof(s.apPass) - 1);
    s.apPass[sizeof(s.apPass) - 1] = '\0';

    copyBounded(s.webUser, sizeof(s.webUser), prefs.getString("web_usr", DEFAULT_WEB_USER), DEFAULT_WEB_USER);
    copyBounded(s.webPass, sizeof(s.webPass), prefs.getString("web_pwd", DEFAULT_WEB_PASS), DEFAULT_WEB_PASS);

    s.authEnabled      = prefs.getBool("auth_en", true);
    s.wifiEnabled      = prefs.getBool("wifi_en", true);
    s.canBaudMode      = prefs.getUChar("can_baud", CAN_BAUD_AUTO);
    s.canIdMode        = prefs.getUChar("can_id", CAN_ID_AUTO);
    s.swapCanPins      = prefs.getBool("can_swap", false);
    s.okThresholdPct   = prefs.getFloat("ok_thr", 5.0f);
    s.warnThresholdPct = prefs.getFloat("warn_thr", 10.0f);
    s.logIntervalMs    = prefs.getUShort("log_ms", 200);
    s.autoLog          = prefs.getBool("auto_log", true);
    s.buzzerAlert      = prefs.getBool("buz_alrt", false);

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
    prefs.putString("ap_pass", s.apPass);
    prefs.putString("web_usr", s.webUser);
    prefs.putString("web_pwd", s.webPass);
    prefs.putBool("auth_en", s.authEnabled);
    prefs.putBool("wifi_en", s.wifiEnabled);
    prefs.putUChar("can_baud", s.canBaudMode);
    prefs.putUChar("can_id", s.canIdMode);
    prefs.putBool("can_swap", s.swapCanPins);
    prefs.putFloat("ok_thr", s.okThresholdPct);
    prefs.putFloat("warn_thr", s.warnThresholdPct);
    prefs.putUShort("log_ms", s.logIntervalMs);
    prefs.putBool("auto_log", s.autoLog);
    prefs.putBool("buz_alrt", s.buzzerAlert);

    prefs.end();
    return true;
}
