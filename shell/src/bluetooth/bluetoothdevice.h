// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QString>

namespace ginna {

// A Bluetooth device as the Settings list shows it (a BlueZ org.bluez.Device1).
struct BluetoothDevice
{
    QString path;          // its D-Bus object path, what the actions take
    QString name;          // the alias (its name, or the address when it has none)
    QString kind;          // BlueZ's icon name: "audio-headset", "phone", "input-keyboard", ...
    int rssi = 0;          // dBm while found by a scan, else 0
    bool paired = false;
    bool connected = false;
    // "pairing", "connecting", "disconnecting" while the shell is doing that, else empty
    QString busy;
};

} // namespace ginna
