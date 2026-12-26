#pragma once

#include <stddef.h>
#include <stdint.h>

#ifndef FW_VERSION
#define FW_VERSION "1.0.0"
#endif

// ============================================================================
// M5Stack Cardputer-Adv (K132-Adv / Stamp-S3A / ESP32-S3FN8) Hardware Pinout
// ============================================================================

// HY2.0-4P Grove Port on Cardputer-Adv -> M5Stack CAN Unit (CA-IS3050G, U085)
// Grove Yellow wire = G2 -> Unit CAN TXD (ESP32 TWAI TX output)
// Grove White wire  = G1 -> Unit CAN RXD (ESP32 TWAI RX input)
constexpr int PIN_CAN_TX_DEFAULT = 2;
constexpr int PIN_CAN_RX_DEFAULT = 1;

// Onboard MicroSD Card Slot (SPI)
constexpr int PIN_SD_SCK  = 40;
constexpr int PIN_SD_MISO = 39;
constexpr int PIN_SD_MOSI = 14;
constexpr int PIN_SD_CS   = 12;

// ============================================================================
// Default Network & Authentication Settings
// ============================================================================

constexpr char DEFAULT_AP_SSID[]   = "M5-FuelTrim";
constexpr char DEFAULT_AP_PASS[]   = "12345678";
constexpr char DEFAULT_WEB_USER[]  = "admin";
constexpr char DEFAULT_WEB_PASS[]  = "fuel1234";
constexpr char DEFAULT_MDNS_HOST[] = "fueltrim";
constexpr char LOGS_DIR[]          = "/logs";

// ============================================================================
// CAN Bus & Application Configuration Enums / Struct
// ============================================================================

enum CanBaudMode : uint8_t {
    CAN_BAUD_AUTO = 0, // Auto-try 500 kbps -> 250 kbps
    CAN_BAUD_500K = 1, // Standard OBD-II passenger cars (ISO 15765-4)
    CAN_BAUD_250K = 2, // Older cars / trucks / some Japanese & US ECUs
    CAN_BAUD_125K = 3  // Low-speed CAN
};

enum CanIdMode : uint8_t {
    CAN_ID_AUTO  = 0, // Auto-try 11-bit (0x7DF) -> 29-bit (0x18DB33F1)
    CAN_ID_11BIT = 1, // Standard 11-bit OBD-II
    CAN_ID_29BIT = 2  // Extended 29-bit OBD-II (e.g. Honda, some newer ECUs)
};

struct AppSettings {
    char apSsid[33];
    char apPass[65];
    char webUser[25];
    char webPass[33];
    bool authEnabled;
    bool wifiEnabled;

    uint8_t canBaudMode; // CanBaudMode
    uint8_t canIdMode;   // CanIdMode
    bool swapCanPins;    // false: TX=G2, RX=G1 (default Grove); true: TX=G1, RX=G2

    float okThresholdPct;   // +/- % considered OK / stoichiometric (default 5.0)
    float warnThresholdPct; // +/- % considered strongly rich/lean (default 10.0)

    uint16_t logIntervalMs; // CSV sample interval in ms (200, 500, 1000)
    bool autoLog;           // Automatically start logging when ECU/RPM active
    bool buzzerAlert;       // Beep on critically lean condition (> warnThreshold + 5%)
};

inline void setDefaultSettings(AppSettings& s) {
    // Safe zero-init and bounded copies
    for (size_t i = 0; i < sizeof(s.apSsid); ++i) s.apSsid[i] = 0;
    for (size_t i = 0; i < sizeof(s.apPass); ++i) s.apPass[i] = 0;
    for (size_t i = 0; i < sizeof(s.webUser); ++i) s.webUser[i] = 0;
    for (size_t i = 0; i < sizeof(s.webPass); ++i) s.webPass[i] = 0;

    for (size_t i = 0; DEFAULT_AP_SSID[i] && i + 1 < sizeof(s.apSsid); ++i)
        s.apSsid[i] = DEFAULT_AP_SSID[i];
    for (size_t i = 0; DEFAULT_AP_PASS[i] && i + 1 < sizeof(s.apPass); ++i)
        s.apPass[i] = DEFAULT_AP_PASS[i];
    for (size_t i = 0; DEFAULT_WEB_USER[i] && i + 1 < sizeof(s.webUser); ++i)
        s.webUser[i] = DEFAULT_WEB_USER[i];
    for (size_t i = 0; DEFAULT_WEB_PASS[i] && i + 1 < sizeof(s.webPass); ++i)
        s.webPass[i] = DEFAULT_WEB_PASS[i];

    s.authEnabled      = true;
    s.wifiEnabled      = true;
    s.canBaudMode      = CAN_BAUD_AUTO;
    s.canIdMode        = CAN_ID_AUTO;
    s.swapCanPins      = false;
    s.okThresholdPct   = 5.0f;
    s.warnThresholdPct = 10.0f;
    s.logIntervalMs    = 200;
    s.autoLog          = true;
    s.buzzerAlert      = false;
}
