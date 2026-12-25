// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QObject>
#include <QSet>

namespace ginna {

// The pairing agent BlueZ asks during pairing (org.bluez.Agent1, registered as KeyboardDisplay,
// so every way of pairing works). The device the shell is pairing from Settings pairs without
// a question when it needs none ("just works"); anything that needs the user (a code to compare,
// a PIN or passkey to type in, a code to type on a keyboard, or a device asking to pair by
// itself) becomes a request() the shell shows, and BlueZ waits for answer().
class BluetoothAgent : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.bluez.Agent1")

public:
    using QObject::QObject;

    // the device the shell is pairing with right now (its path), or empty
    void setPairing(const QString &device) { m_pairing = device; }
    // the user's answer to the waiting request: value is the PIN or passkey typed in
    void answer(bool accept, const QString &value);

signals:
    // kind: confirm (compare code), authorize (it wants to pair), pin, passkey (type one in),
    // displayPin, displayPasskey (type code on the device; entered: digits typed so far)
    void request(const QString &kind, const QString &device, const QString &code, int entered);
    // BlueZ gave up on it (timeout, the device went away)
    void cancelled();
    // the user accepted a device that asked by itself: trust it so it may connect
    void accepted(const QString &device);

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
    // hold the call until answer()
    bool wait(const QString &kind, const QString &device, const QString &code = {});

    QString m_pairing;
    QDBusMessage m_waiting;          // the call answer() replies to
    QString m_waitingKind;
    QString m_waitingDevice;
    QSet<QString> m_accepted;        // devices the user let pair by themselves
};

} // namespace ginna
