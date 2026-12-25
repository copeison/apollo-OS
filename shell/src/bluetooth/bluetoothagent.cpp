// SPDX-License-Identifier: GPL-2.0-only
#include "bluetooth/bluetoothagent.h"

#include <QDBusConnection>

namespace ginna {

namespace {

QString sixDigits(uint passkey)
{
    return QStringLiteral("%1").arg(passkey, 6, 10, QLatin1Char('0'));
}

} // namespace

void BluetoothAgent::reject()
{
    sendErrorReply(QStringLiteral("org.bluez.Error.Rejected"), QStringLiteral("Rejected"));
}

bool BluetoothAgent::wait(const QString &kind, const QString &device, const QString &code)
{
    // one question at a time
    if (m_waiting.type() != QDBusMessage::InvalidMessage) {
        reject();
        return false;
    }
    setDelayedReply(true);
    m_waiting = message();
    m_waitingKind = kind;
    m_waitingDevice = device;
    emit request(kind, device, code, 0);
    return true;
}

void BluetoothAgent::answer(bool accept, const QString &value)
{
    if (m_waiting.type() == QDBusMessage::InvalidMessage)
        return;
    QDBusMessage reply;
    if (!accept) {
        reply = m_waiting.createErrorReply(QStringLiteral("org.bluez.Error.Rejected"),
                                           QStringLiteral("Rejected"));
    } else if (m_waitingKind == QLatin1String("pin")) {
        reply = m_waiting.createReply(value);
    } else if (m_waitingKind == QLatin1String("passkey")) {
        reply = m_waiting.createReply(QVariant::fromValue(value.toUInt()));
    } else {
        reply = m_waiting.createReply();
    }
    QDBusConnection::systemBus().send(reply);
    if (accept && m_waitingDevice != m_pairing) {
        m_accepted.insert(m_waitingDevice);
        emit accepted(m_waitingDevice);
    }
    m_waiting = {};
    m_waitingKind.clear();
    m_waitingDevice.clear();
}

void BluetoothAgent::Release() {}

QString BluetoothAgent::RequestPinCode(const QDBusObjectPath &device)
{
    wait(QStringLiteral("pin"), device.path());
    return {};
}

void BluetoothAgent::DisplayPinCode(const QDBusObjectPath &device, const QString &pincode)
{
    emit request(QStringLiteral("displayPin"), device.path(), pincode, 0);
}

uint BluetoothAgent::RequestPasskey(const QDBusObjectPath &device)
{
    wait(QStringLiteral("passkey"), device.path());
    return 0;
}

void BluetoothAgent::DisplayPasskey(const QDBusObjectPath &device, uint passkey, ushort entered)
{
    emit request(QStringLiteral("displayPasskey"), device.path(), sixDigits(passkey), entered);
}

void BluetoothAgent::RequestConfirmation(const QDBusObjectPath &device, uint passkey)
{
    wait(QStringLiteral("confirm"), device.path(), sixDigits(passkey));
}

// "just works" pairing: fine for the device being paired from Settings; a device asking by
// itself has to be accepted
void BluetoothAgent::RequestAuthorization(const QDBusObjectPath &device)
{
    if (device.path() == m_pairing)
        return;
    wait(QStringLiteral("authorize"), device.path());
}

// a device connecting a profile (audio, ...): BlueZ only asks for untrusted ones, and the shell
// trusts what it pairs, so only devices paired just now pass
void BluetoothAgent::AuthorizeService(const QDBusObjectPath &device, const QString &)
{
    if (device.path() != m_pairing && !m_accepted.contains(device.path()))
        reject();
}

void BluetoothAgent::Cancel()
{
    m_waiting = {};
    m_waitingKind.clear();
    m_waitingDevice.clear();
    emit cancelled();
}

} // namespace ginna
