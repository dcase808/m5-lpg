#pragma once

#include "config.h"

class SettingsStore {
public:
    static bool load(AppSettings& s);
    static bool save(const AppSettings& s);
    static void clamp(AppSettings& s);
};
