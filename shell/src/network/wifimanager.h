// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "network/wifinetworkmodel.h"

#include <QDBusObjectPath>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// Wi-Fi through NetworkManager (system bus): on/off, the networks in range, connecting (new
// networks with a password, saved ones as they are), disconnecting and forgetting. The phone user
// may do this through polkit (rootfs/networkmanager/50-ginna-network.rules).
// QML: the Wifi singleton (import Ginna.Shell).
class WifiManager : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Wifi)
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled NOTIFY changed)
    // "disconnected", "connecting", "connected"
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString connectedSsid READ connectedSsid NOTIFY changed)
    Q_PROPERTY(QAbstractListModel *networks READ networks CONSTANT)
    // while true (the Wi-Fi page is open) the list is rescanned now and then
    Q_PROPERTY(bool scanning READ isScanning WRITE setScanning NOTIFY scanningChanged)

public:
    explicit WifiManager(QObject *parent = nullptr);

    bool isAvailable() const { return !m_device.isEmpty(); }
    bool isEnabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    QString status() const { return m_status; }
    QString connectedSsid() const { return m_connectedSsid; }
    QAbstractListModel *networks() { return &m_networks; }
    bool isScanning() const { return m_scanTimer.isActive(); }
    void setScanning(bool scanning);

    // a saved or open network: no password needed
    Q_INVOKABLE void connectTo(const QString &ssid);
    // a new secured network (WPA/WPA2/WPA3 personal)
    Q_INVOKABLE void connectWithPassword(const QString &ssid, const QString &password);
    Q_INVOKABLE void disconnect();
    // delete its saved connection
    Q_INVOKABLE void forget(const QString &ssid);
    Q_INVOKABLE void scan();

signals:
    void changed();
    void scanningChanged();
    // connecting to `ssid` failed (for a new network: probably the password)
    void connectFailed(const QString &ssid);

private slots:
    void scheduleRefresh();
    void onDeviceStateChanged(uint newState, uint oldState, uint reason);

private:
    void findDevice();
    void refresh();
    QHash<QString, QString> savedConnections() const; // ssid -> connection path
    const WifiNetwork *network(const QString &ssid) const;

    QString m_device;            // the Wi-Fi device's D-Bus path
    bool m_enabled = false;
    QString m_status = QStringLiteral("disconnected");
    QString m_connectedSsid;
    QString m_connectingSsid;
    QString m_newConnection;     // added for a connect that may yet fail: removed if it does
    WifiNetworkModel m_networks;
    QTimer m_refreshTimer;       // coalesces the signals NetworkManager sends in bursts
    QTimer m_scanTimer;
};

} // namespace ginna
