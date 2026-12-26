#pragma once

#include <stddef.h>
#include <stdint.h>

#ifndef FW_VERSION
#define FW_VERSION "1.1.0"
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
// Default Network Settings (Open WiFi AP - no password / no web login)
// ============================================================================

constexpr char DEFAULT_AP_SSID[]   = "M5-FuelTrim";
constexpr char DEFAULT_MDNS_HOST[] = "fueltrim";
constexpr char LOGS_DIR[]          = "/logs";

// ============================================================================
// CAN Bus & Application Configuration Enums / Struct
// ============================================================================

enum CanBaudMode : uint8_t {
    CAN_BAUD_AUTO = 0, // Auto-try 500 kbps -> 250 kbps
    CAN_BAUD_500K = 1, // Standard OBD-II passenger cars (ISO 15765-4 / Dodge 3.6 ERB)
    CAN_BAUD_250K = 2, // Older cars / trucks / some Japanese & US ECUs
    CAN_BAUD_125K = 3  // Low-speed CAN
};

enum CanIdMode : uint8_t {
    CAN_ID_AUTO  = 0, // Auto-try 11-bit (0x7E0/0x7DF) -> 29-bit (0x18DB33F1)
    CAN_ID_11BIT = 1, // Standard 11-bit OBD-II (Dodge 3.6 ERB)
    CAN_ID_29BIT = 2  // Extended 29-bit OBD-II
};

struct AppSettings {
    char apSsid[33];
    bool wifiEnabled;

    uint8_t canBaudMode; // CanBaudMode
    uint8_t canIdMode;   // CanIdMode
    bool swapCanPins;    // false: TX=G2, RX=G1 (default Grove); true: TX=G1, RX=G2
    bool turboObd;       // Faster polling loop focused on STAG fuel trims + MAP + RPM + O2

    float okThresholdPct;   // +/- % considered OK / stoichiometric (default 5.0)
    float warnThresholdPct; // +/- % considered strongly rich/lean (default 10.0)

    bool stagFilterEnabled; // Filter cold engine, DFCO engine braking, and transients from 3D map
    uint8_t minCoolantC;    // Minimum coolant temp (C) for 3D map acceptance (default 80)

    uint16_t logIntervalMs; // CSV sample interval in ms (200, 500, 1000)
    bool autoLog;           // Automatically start logging when ECU/RPM active
    bool buzzerAlert;       // Beep on critically lean condition
    bool fuelIsPb;          // Last selected fuel tag (kept across restarts)
    bool flipScreen180;     // Flip horizontal display 180 deg (e.g. dash mount)
};

inline void setDefaultSettings(AppSettings& s) {
    for (size_t i = 0; i < sizeof(s.apSsid); ++i) s.apSsid[i] = 0;
    for (size_t i = 0; DEFAULT_AP_SSID[i] && i + 1 < sizeof(s.apSsid); ++i) {
        s.apSsid[i] = DEFAULT_AP_SSID[i];
    }

    s.wifiEnabled       = true;
    s.canBaudMode       = CAN_BAUD_AUTO;
    s.canIdMode         = CAN_ID_AUTO;
    s.swapCanPins       = false;
    s.turboObd          = false;
    s.okThresholdPct    = 5.0f;
    s.warnThresholdPct  = 10.0f;
    s.stagFilterEnabled = true;
    s.minCoolantC       = 80;
    s.logIntervalMs     = 200;
    s.autoLog           = true;
    s.buzzerAlert       = false;
    s.fuelIsPb          = false;
    s.flipScreen180     = false;
}
