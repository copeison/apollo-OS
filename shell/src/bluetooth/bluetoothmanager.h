// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "bluetooth/bluetoothdevicemodel.h"

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QDBusPendingCallWatcher;

namespace ginna {

class BluetoothAgent;

// Bluetooth through BlueZ (system bus): on/off, the paired devices and the ones a scan finds,
// pairing, connecting, disconnecting and forgetting. QML: the Bluetooth singleton
// (import Ginna.Shell).
class BluetoothManager : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Bluetooth)
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY changed)
    // the name of a connected device (the first), or empty
    Q_PROPERTY(QString connectedName READ connectedName NOTIFY changed)
    Q_PROPERTY(QAbstractListModel *devices READ devices CONSTANT)
    // while true (the Bluetooth page is open) the adapter looks for devices
    Q_PROPERTY(bool scanning READ isScanning WRITE setScanning NOTIFY scanningChanged)
    // what pairing asks of the user now ({} when nothing): kind (confirm, authorize, pin, passkey,
    // displayPin, displayPasskey), name, code, entered (see BluetoothAgent::request)
    Q_PROPERTY(QVariantMap pairingRequest READ pairingRequest NOTIFY pairingRequestChanged)

public:
    explicit BluetoothManager(QObject *parent = nullptr);

    bool isAvailable() const { return !m_adapter.isEmpty(); }
    bool isEnabled() const { return m_powered; }
    void setEnabled(bool enabled);
    QString connectedName() const { return m_connectedName; }
    QAbstractListModel *devices() { return &m_devices; }
    bool isScanning() const { return m_scanning; }
    void setScanning(bool scanning);

    // pairs first if needed (and trusts it, so it may reconnect by itself), then connects
    Q_INVOKABLE void connectDevice(const QString &path);
    Q_INVOKABLE void disconnectDevice(const QString &path);
    // unpairs and forgets it
    Q_INVOKABLE void forget(const QString &path);
    QVariantMap pairingRequest() const { return m_request; }
    // the user's answer to pairingRequest; value: the PIN or passkey typed in. For the codes to
    // type on the device, accept=false cancels the pairing.
    Q_INVOKABLE void answerPairing(bool accept, const QString &value = {});

signals:
    void changed();
    void scanningChanged();
    void pairingRequestChanged();
    // an action on `name` failed; `message` from BlueZ
    void failed(const QString &name, const QString &message);

private slots:
    void scheduleRefresh();

private:
    void refresh();
    void registerAgent();
    void updateDiscovery();
    void setBusy(const QString &path, const QString &busy);
    QString nameOf(const QString &path) const;
    // calls `method` on `path`'s `interface`; `done(error)` with an empty error on success
    void call(const QString &path, const QString &interface, const QString &method,
              const QList<QVariant> &args, int timeoutMs,
              std::function<void(const QString &error)> done);
    void setProperty(const QString &path, const QString &interface, const QString &name,
                     const QVariant &value, std::function<void(const QString &error)> done = {});

    QString m_adapter;           // the adapter's D-Bus path (/org/bluez/hci0)
    bool m_powered = false;
    bool m_discovering = false;
    bool m_scanning = false;
    bool m_appliedSavedState = false;
    QString m_connectedName;
    QHash<QString, QString> m_busy;   // device path -> "pairing" / "connecting" / ...
    BluetoothDeviceModel m_devices;
    BluetoothAgent *m_agent;
    bool m_agentRegistered = false;
    QVariantMap m_request;
    QTimer m_refreshTimer;       // coalesces the signals BlueZ sends in bursts
};

} // namespace ginna
