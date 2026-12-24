// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QDBusContext>
#include <QDBusObjectPath>
#include <QObject>

namespace ginna {

// The pairing agent BlueZ asks during pairing (org.bluez.Agent1, registered as NoInputNoOutput):
// "just works" pairing for the device the shell is pairing, nothing else. Headphones, speakers
// and most accessories pair this way; devices that insist on a PIN or a code comparison are
// refused for now.
class BluetoothAgent : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.bluez.Agent1")

public:
    using QObject::QObject;

    // the device the shell is pairing with right now (its path), or empty
    void setPairing(const QString &device) { m_pairing = device; }

public slots:
    void Release();
    QString RequestPinCode(const QDBusObjectPath &device);
    void DisplayPinCode(const QDBusObjectPath &device, const QString &pincode);
    uint RequestPasskey(const QDBusObjectPath &device);
    void DisplayPasskey(const QDBusObjectPath &device, uint passkey, ushort entered);
    void RequestConfirmation(const QDBusObjectPath &device, uint passkey);
    void RequestAuthorization(const QDBusObjectPath &device);
    void AuthorizeService(const QDBusObjectPath &device, const QString &uuid);
    void Cancel();

private:
    void reject();

    QString m_pairing;
};

} // namespace ginna
