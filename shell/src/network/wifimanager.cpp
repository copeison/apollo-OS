// SPDX-License-Identifier: GPL-2.0-only
#include "network/wifimanager.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>

namespace ginna {

namespace {

using ConnectionSettings = QMap<QString, QVariantMap>; // a{sa{sv}}

const QString nm = QStringLiteral("org.freedesktop.NetworkManager");
const QString nmPath = QStringLiteral("/org/freedesktop/NetworkManager");
const QString settingsPath = QStringLiteral("/org/freedesktop/NetworkManager/Settings");
const QString deviceInterface = QStringLiteral("org.freedesktop.NetworkManager.Device");
const QString wirelessInterface = QStringLiteral("org.freedesktop.NetworkManager.Device.Wireless");
const QString accessPointInterface = QStringLiteral("org.freedesktop.NetworkManager.AccessPoint");
const QString connectionInterface =
    QStringLiteral("org.freedesktop.NetworkManager.Settings.Connection");
const QString propertiesInterface = QStringLiteral("org.freedesktop.DBus.Properties");

constexpr uint deviceTypeWifi = 2;
// NMDeviceState
constexpr uint stateDisconnected = 30;
constexpr uint statePrepare = 40;
constexpr uint stateActivated = 100;
constexpr uint stateFailed = 120;

constexpr int scanIntervalMs = 15000;

QDBusInterface object(const QString &path, const QString &interface)
{
    return QDBusInterface(nm, path, interface, QDBusConnection::systemBus());
}

QString pathOf(const QVariant &value)
{
    return value.value<QDBusObjectPath>().path();
}

} // namespace

WifiManager::WifiManager(QObject *parent) : QObject(parent)
{
    qDBusRegisterMetaType<ConnectionSettings>();

    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(200);
    connect(&m_refreshTimer, &QTimer::timeout, this, &WifiManager::refresh);
    m_scanTimer.setInterval(scanIntervalMs);
    connect(&m_scanTimer, &QTimer::timeout, this, &WifiManager::scan);

    QDBusConnection bus = QDBusConnection::systemBus();
    // NetworkManager's own properties (WirelessEnabled) and every access point's and device's
    bus.connect(nm, {}, propertiesInterface, QStringLiteral("PropertiesChanged"), this,
                SLOT(scheduleRefresh()));
    findDevice();
    refresh();
}

void WifiManager::findDevice()
{
    QDBusReply<QList<QDBusObjectPath>> devices =
        object(nmPath, nm).call(QStringLiteral("GetDevices"));
    if (!devices.isValid())
        return;
    for (const QDBusObjectPath &path : devices.value()) {
        if (object(path.path(), deviceInterface).property("DeviceType").toUInt() == deviceTypeWifi) {
            m_device = path.path();
            break;
        }
    }
    if (m_device.isEmpty())
        return;
    QDBusConnection bus = QDBusConnection::systemBus();
    bus.connect(nm, m_device, deviceInterface, QStringLiteral("StateChanged"), this,
                SLOT(onDeviceStateChanged(uint, uint, uint)));
    bus.connect(nm, m_device, wirelessInterface, QStringLiteral("AccessPointAdded"), this,
                SLOT(scheduleRefresh()));
    bus.connect(nm, m_device, wirelessInterface, QStringLiteral("AccessPointRemoved"), this,
                SLOT(scheduleRefresh()));
}

void WifiManager::scheduleRefresh()
{
    m_refreshTimer.start();
}

QHash<QString, QString> WifiManager::savedConnections() const
{
    QHash<QString, QString> result;
    QDBusReply<QList<QDBusObjectPath>> list =
        object(settingsPath, QStringLiteral("org.freedesktop.NetworkManager.Settings"))
            .call(QStringLiteral("ListConnections"));
    if (!list.isValid())
        return result;
    for (const QDBusObjectPath &path : list.value()) {
        QDBusReply<ConnectionSettings> settings =
            object(path.path(), connectionInterface).call(QStringLiteral("GetSettings"));
        if (!settings.isValid())
            continue;
        const QVariantMap wireless = settings.value().value(QStringLiteral("802-11-wireless"));
        const QByteArray ssid = wireless.value(QStringLiteral("ssid")).toByteArray();
        if (!ssid.isEmpty())
            result.insert(QString::fromUtf8(ssid), path.path());
    }
    return result;
}

void WifiManager::refresh()
{
    m_enabled = object(nmPath, nm).property("WirelessEnabled").toBool();
    QList<WifiNetwork> networks;
    QString connected;
    QString status = QStringLiteral("disconnected");

    if (!m_device.isEmpty()) {
        const uint state = object(m_device, deviceInterface).property("State").toUInt();
        if (state == stateActivated)
            status = QStringLiteral("connected");
        else if (state >= statePrepare && state < stateActivated)
            status = QStringLiteral("connecting");

        QDBusInterface wireless = object(m_device, wirelessInterface);
        const QString activePoint = pathOf(wireless.property("ActiveAccessPoint"));
        const QHash<QString, QString> saved = savedConnections();
        QDBusReply<QList<QDBusObjectPath>> points = wireless.call(QStringLiteral("GetAllAccessPoints"));

        QHash<QString, int> bySsid; // ssid -> index in networks
        for (const QDBusObjectPath &point : points.value()) {
            QDBusInterface ap = object(point.path(), accessPointInterface);
            const QString ssid = QString::fromUtf8(ap.property("Ssid").toByteArray());
            if (ssid.isEmpty())
                continue; // hidden networks are not listed
            WifiNetwork n;
            n.ssid = ssid;
            n.accessPoint = point.path();
            n.strength = ap.property("Strength").toInt();
            n.secured = (ap.property("Flags").toUInt() & 1) || ap.property("WpaFlags").toUInt() ||
                        ap.property("RsnFlags").toUInt();
            n.active = point.path() == activePoint && status != QLatin1String("disconnected");
            n.known = saved.contains(ssid);
            if (n.active)
                connected = ssid;
            const auto it = bySsid.constFind(ssid);
            if (it == bySsid.cend()) {
                bySsid.insert(ssid, int(networks.size()));
                networks.append(n);
            } else {
                WifiNetwork &kept = networks[*it];
                if (n.active || (!kept.active && n.strength > kept.strength))
                    kept = n;
            }
        }
    }
    m_networks.setNetworks(networks);
    m_status = status;
    m_connectedSsid = status == QLatin1String("connected") ? connected : QString();
    emit changed();
}

void WifiManager::setEnabled(bool enabled)
{
    object(nmPath, nm).setProperty("WirelessEnabled", enabled);
    scheduleRefresh();
}

void WifiManager::setScanning(bool scanning)
{
    if (scanning == isScanning())
        return;
    if (scanning) {
        scan();
        m_scanTimer.start();
    } else {
        m_scanTimer.stop();
    }
    emit scanningChanged();
}

void WifiManager::scan()
{
    if (m_device.isEmpty() || !m_enabled)
        return;
    // answers with an error while a scan is already running: nothing to do then
    object(m_device, wirelessInterface).asyncCall(QStringLiteral("RequestScan"), QVariantMap());
}

const WifiNetwork *WifiManager::network(const QString &ssid) const
{
    for (const WifiNetwork &n : m_networks.networks()) {
        if (n.ssid == ssid)
            return &n;
    }
    return nullptr;
}

void WifiManager::connectTo(const QString &ssid)
{
    const QHash<QString, QString> saved = savedConnections();
    const WifiNetwork *n = network(ssid);
    m_connectingSsid = ssid;
    m_newConnection.clear();
    const QDBusObjectPath device(m_device);
    const QDBusObjectPath point(n ? n->accessPoint : QStringLiteral("/"));
    if (saved.contains(ssid)) {
        object(nmPath, nm).asyncCall(QStringLiteral("ActivateConnection"),
                                     QVariant::fromValue(QDBusObjectPath(saved.value(ssid))),
                                     QVariant::fromValue(device), QVariant::fromValue(point));
        return;
    }
    // an open network: NetworkManager fills in the rest from the access point
    ConnectionSettings settings;
    settings[QStringLiteral("connection")] = {{QStringLiteral("id"), ssid}};
    auto *watcher = new QDBusPendingCallWatcher(
        object(nmPath, nm).asyncCall(QStringLiteral("AddAndActivateConnection"),
                                     QVariant::fromValue(settings), QVariant::fromValue(device),
                                     QVariant::fromValue(point)),
        this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        QDBusPendingReply<QDBusObjectPath, QDBusObjectPath> reply = *w;
        if (!reply.isError())
            m_newConnection = reply.argumentAt<0>().path();
        w->deleteLater();
    });
}

void WifiManager::connectWithPassword(const QString &ssid, const QString &password)
{
    const WifiNetwork *n = network(ssid);
    m_connectingSsid = ssid;
    m_newConnection.clear();
    ConnectionSettings settings;
    settings[QStringLiteral("connection")] = {{QStringLiteral("id"), ssid},
                                              {QStringLiteral("type"), QStringLiteral("802-11-wireless")}};
    settings[QStringLiteral("802-11-wireless")] = {{QStringLiteral("ssid"), ssid.toUtf8()}};
    // wpa-psk covers WPA/WPA2 personal and WPA3 transition networks
    settings[QStringLiteral("802-11-wireless-security")] = {
        {QStringLiteral("key-mgmt"), QStringLiteral("wpa-psk")},
        {QStringLiteral("psk"), password}};
    auto *watcher = new QDBusPendingCallWatcher(
        object(nmPath, nm).asyncCall(
            QStringLiteral("AddAndActivateConnection"), QVariant::fromValue(settings),
            QVariant::fromValue(QDBusObjectPath(m_device)),
            QVariant::fromValue(QDBusObjectPath(n ? n->accessPoint : QStringLiteral("/")))),
        this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, ssid](QDBusPendingCallWatcher *w) {
        QDBusPendingReply<QDBusObjectPath, QDBusObjectPath> reply = *w;
        if (reply.isError()) {
            qWarning("wifi: connecting failed: %s", qPrintable(reply.error().message()));
            emit connectFailed(ssid);
        } else {
            m_newConnection = reply.argumentAt<0>().path();
        }
        w->deleteLater();
    });
}

void WifiManager::onDeviceStateChanged(uint newState, uint, uint)
{
    if (newState == stateActivated) {
        m_newConnection.clear(); // it worked: keep it
        m_connectingSsid.clear();
    } else if (newState == stateFailed ||
               (newState == stateDisconnected && !m_connectingSsid.isEmpty() &&
                !m_newConnection.isEmpty())) {
        // a new network did not come up (wrong password): do not keep it saved
        if (!m_newConnection.isEmpty()) {
            object(m_newConnection, connectionInterface).asyncCall(QStringLiteral("Delete"));
            m_newConnection.clear();
        }
        if (!m_connectingSsid.isEmpty())
            emit connectFailed(m_connectingSsid);
        m_connectingSsid.clear();
    }
    scheduleRefresh();
}

void WifiManager::disconnect()
{
    if (!m_device.isEmpty())
        object(m_device, deviceInterface).asyncCall(QStringLiteral("Disconnect"));
}

void WifiManager::forget(const QString &ssid)
{
    const QString path = savedConnections().value(ssid);
    if (!path.isEmpty())
        object(path, connectionInterface).asyncCall(QStringLiteral("Delete"));
    scheduleRefresh();
}

} // namespace ginna
