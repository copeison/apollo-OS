// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QString>

namespace ginna {

// A Wi-Fi network as the Settings list shows it: one entry per SSID (its strongest access point).
struct WifiNetwork
{
    QString ssid;
    QString accessPoint;   // D-Bus path of the strongest access point
    int strength = 0;      // 0..100
    bool secured = false;
    bool active = false;   // the one wlan0 is on (or connecting to)
    bool known = false;    // a saved connection exists
};

} // namespace ginna
