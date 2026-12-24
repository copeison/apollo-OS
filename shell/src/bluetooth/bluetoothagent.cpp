// SPDX-License-Identifier: GPL-2.0-only
#include "bluetooth/bluetoothagent.h"

#include <QDBusConnection>
#include <QDBusMessage>

namespace ginna {

void BluetoothAgent::reject()
{
    sendErrorReply(QStringLiteral("org.bluez.Error.Rejected"), QStringLiteral("Rejected"));
}

void BluetoothAgent::Release() {}

QString BluetoothAgent::RequestPinCode(const QDBusObjectPath &)
{
    reject();
    return {};
}

void BluetoothAgent::DisplayPinCode(const QDBusObjectPath &, const QString &) {}

uint BluetoothAgent::RequestPasskey(const QDBusObjectPath &)
{
    reject();
    return 0;
}

void BluetoothAgent::DisplayPasskey(const QDBusObjectPath &, uint, ushort) {}

// only the device being paired from Settings
void BluetoothAgent::RequestConfirmation(const QDBusObjectPath &device, uint)
{
    if (device.path() != m_pairing)
        reject();
}

void BluetoothAgent::RequestAuthorization(const QDBusObjectPath &device)
{
    if (device.path() != m_pairing)
        reject();
}

// a paired device connecting a profile (audio, ...): BlueZ only asks for untrusted ones, and the
// shell trusts what it pairs, so anything else is refused
void BluetoothAgent::AuthorizeService(const QDBusObjectPath &device, const QString &)
{
    if (device.path() != m_pairing)
        reject();
}

void BluetoothAgent::Cancel() {}

} // namespace ginna
