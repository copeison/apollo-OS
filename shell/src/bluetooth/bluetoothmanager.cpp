// SPDX-License-Identifier: GPL-2.0-only
#include "bluetooth/bluetoothmanager.h"

#include "bluetooth/bluetoothagent.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QSettings>

#include <algorithm>

using DBusInterfaces = QMap<QString, QVariantMap>;
using DBusManagedObjects = QMap<QDBusObjectPath, DBusInterfaces>;
Q_DECLARE_METATYPE(DBusInterfaces)
Q_DECLARE_METATYPE(DBusManagedObjects)

namespace ginna {

namespace {

const QString service = QStringLiteral("org.bluez");
const QString adapterIface = QStringLiteral("org.bluez.Adapter1");
const QString deviceIface = QStringLiteral("org.bluez.Device1");
const QString agentPath = QStringLiteral("/org/apollo/bluetooth/agent");
const QString enabledKey = QStringLiteral("bluetooth/enabled");

QDBusConnection bus()
{
    return QDBusConnection::systemBus();
}

} // namespace

BluetoothManager::BluetoothManager(QObject *parent)
    : QObject(parent), m_agent(new BluetoothAgent(this))
{
    qDBusRegisterMetaType<DBusInterfaces>();
    qDBusRegisterMetaType<DBusManagedObjects>();

    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(150);
    connect(&m_refreshTimer, &QTimer::timeout, this, &BluetoothManager::refresh);

    bus().registerObject(agentPath, m_agent, QDBusConnection::ExportAllSlots);
    connect(m_agent, &BluetoothAgent::request, this,
            [this](const QString &kind, const QString &device, const QString &code, int entered) {
        QString name = nameOf(device);
        if (name.isEmpty()) {
            // a device asking by itself may not be listed yet
            QDBusInterface properties(service, device, QStringLiteral("org.freedesktop.DBus.Properties"),
                                      bus());
            const QDBusReply<QDBusVariant> alias =
                properties.call(QStringLiteral("Get"), deviceIface, QStringLiteral("Alias"));
            name = alias.isValid() ? alias.value().variant().toString() : tr("A device");
        }
        m_request = {{QStringLiteral("kind"), kind},  {QStringLiteral("device"), device},
                     {QStringLiteral("name"), name},  {QStringLiteral("code"), code},
                     {QStringLiteral("entered"), entered}};
        emit pairingRequestChanged();
    });
    connect(m_agent, &BluetoothAgent::cancelled, this, [this] {
        // a code shown for typing stays until the pairing ends; a question goes
        if (m_request.value(QStringLiteral("kind")).toString().startsWith(QLatin1String("display")))
            return;
        m_request.clear();
        emit pairingRequestChanged();
    });
    connect(m_agent, &BluetoothAgent::accepted, this, [this](const QString &device) {
        setProperty(device, deviceIface, QStringLiteral("Trusted"), true);
    });

    bus().connect(service, QStringLiteral("/"), QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                  QStringLiteral("InterfacesAdded"), this, SLOT(scheduleRefresh()));
    bus().connect(service, QStringLiteral("/"), QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                  QStringLiteral("InterfacesRemoved"), this, SLOT(scheduleRefresh()));
    // any object's properties (the adapter's and every device's)
    bus().connect(service, QString(), QStringLiteral("org.freedesktop.DBus.Properties"),
                  QStringLiteral("PropertiesChanged"), this, SLOT(scheduleRefresh()));

    auto *watcher = new QDBusServiceWatcher(service, bus(),
        QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration,
        this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this] {
        m_agentRegistered = false;
        m_appliedSavedState = false;
        scheduleRefresh();
    });
    connect(watcher, &QDBusServiceWatcher::serviceUnregistered, this, [this] {
        m_agentRegistered = false;
        scheduleRefresh();
    });

    refresh();
}

void BluetoothManager::scheduleRefresh()
{
    m_refreshTimer.start();
}

void BluetoothManager::refresh()
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        service, QStringLiteral("/"), QStringLiteral("org.freedesktop.DBus.ObjectManager"),
        QStringLiteral("GetManagedObjects"));
    auto *watcher = new QDBusPendingCallWatcher(bus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusPendingReply<DBusManagedObjects> reply = *watcher;

        QString adapter;
        bool powered = false, discovering = false;
        QList<BluetoothDevice> devices;
        QString connectedName;

        if (!reply.isError()) {
            const DBusManagedObjects objects = reply.value();
            for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
                if (!it.value().contains(adapterIface) || !adapter.isEmpty())
                    continue;
                const QVariantMap a = it.value().value(adapterIface);
                adapter = it.key().path();
                powered = a.value(QStringLiteral("Powered")).toBool();
                discovering = a.value(QStringLiteral("Discovering")).toBool();
            }
            for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
                if (!it.value().contains(deviceIface))
                    continue;
                const QVariantMap d = it.value().value(deviceIface);
                if (d.value(QStringLiteral("Adapter")).value<QDBusObjectPath>().path() != adapter)
                    continue;
                BluetoothDevice dev;
                dev.path = it.key().path();
                dev.name = d.value(QStringLiteral("Alias")).toString();
                dev.kind = d.value(QStringLiteral("Icon")).toString();
                dev.paired = d.value(QStringLiteral("Paired")).toBool();
                dev.connected = d.value(QStringLiteral("Connected")).toBool();
                const bool inRange = d.contains(QStringLiteral("RSSI"));
                dev.rssi = inRange ? d.value(QStringLiteral("RSSI")).toInt() : -1000;
                dev.busy = m_busy.value(dev.path);
                // unpaired ones only while found by a scan, and only with a real name
                if (!dev.paired && (!inRange || !d.contains(QStringLiteral("Name"))))
                    continue;
                if (dev.connected && connectedName.isEmpty())
                    connectedName = dev.name;
                devices.append(dev);
            }
        }

        const bool adapterChanged = adapter != m_adapter;
        const bool stateChanged = adapterChanged || powered != m_powered
            || connectedName != m_connectedName;
        m_adapter = adapter;
        m_powered = powered;
        m_discovering = discovering;
        m_connectedName = connectedName;
        m_devices.setDevices(devices);
        if (stateChanged)
            emit changed();

        if (!m_adapter.isEmpty()) {
            if (!m_agentRegistered)
                registerAgent();
            // the on/off chosen in Settings survives restarts (BlueZ powers on by itself)
            if (!m_appliedSavedState) {
                m_appliedSavedState = true;
                const bool wanted = QSettings().value(enabledKey, true).toBool();
                if (wanted != m_powered)
                    setProperty(m_adapter, adapterIface, QStringLiteral("Powered"), wanted);
            }
            updateDiscovery();
        }
    });
}

void BluetoothManager::registerAgent()
{
    m_agentRegistered = true;
    call(QStringLiteral("/org/bluez"), QStringLiteral("org.bluez.AgentManager1"),
         QStringLiteral("RegisterAgent"),
         {QVariant::fromValue(QDBusObjectPath(agentPath)), QStringLiteral("KeyboardDisplay")},
         -1, [this](const QString &error) {
             if (!error.isEmpty() && !error.contains(QLatin1String("AlreadyExists"))) {
                 qWarning("bluetooth: cannot register the agent: %s", qPrintable(error));
                 return;
             }
             call(QStringLiteral("/org/bluez"), QStringLiteral("org.bluez.AgentManager1"),
                  QStringLiteral("RequestDefaultAgent"),
                  {QVariant::fromValue(QDBusObjectPath(agentPath))}, -1, {});
         });
}

void BluetoothManager::setEnabled(bool enabled)
{
    QSettings().setValue(enabledKey, enabled);
    if (m_adapter.isEmpty() || enabled == m_powered)
        return;
    setProperty(m_adapter, adapterIface, QStringLiteral("Powered"), enabled,
                [this](const QString &error) {
                    if (!error.isEmpty())
                        qWarning("bluetooth: cannot switch: %s", qPrintable(error));
                    scheduleRefresh();
                });
}

void BluetoothManager::setScanning(bool scanning)
{
    if (scanning == m_scanning)
        return;
    m_scanning = scanning;
    emit scanningChanged();
    updateDiscovery();
}

// discovering exactly while the page wants it and the adapter is on
void BluetoothManager::updateDiscovery()
{
    if (m_adapter.isEmpty())
        return;
    // not while pairing: scanning at the same time makes it slow and flaky
    const bool pairing = std::any_of(m_busy.cbegin(), m_busy.cend(),
                                     [](const QString &b) { return b == QLatin1String("pairing"); });
    const bool want = m_scanning && m_powered && !pairing;
    if (want == m_discovering)
        return;
    m_discovering = want;   // until BlueZ confirms (or a refresh corrects it)
    call(m_adapter, adapterIface,
         want ? QStringLiteral("StartDiscovery") : QStringLiteral("StopDiscovery"), {}, -1,
         [this](const QString &) { scheduleRefresh(); });
}

void BluetoothManager::setBusy(const QString &path, const QString &busy)
{
    if (busy.isEmpty())
        m_busy.remove(path);
    else
        m_busy.insert(path, busy);
    // shown at once, not with the next BlueZ signal
    QList<BluetoothDevice> devices = m_devices.devices();
    for (BluetoothDevice &d : devices) {
        if (d.path == path)
            d.busy = busy;
    }
    m_devices.setDevices(devices);
}

QString BluetoothManager::nameOf(const QString &path) const
{
    for (const BluetoothDevice &d : m_devices.devices()) {
        if (d.path == path)
            return d.name;
    }
    return {};
}

void BluetoothManager::connectDevice(const QString &path)
{
    if (m_busy.contains(path))
        return;
    bool paired = false;
    for (const BluetoothDevice &d : m_devices.devices()) {
        if (d.path == path)
            paired = d.paired;
    }

    auto connectNow = [this, path] {
        setBusy(path, QStringLiteral("connecting"));
        call(path, deviceIface, QStringLiteral("Connect"), {}, 30000,
             [this, path](const QString &error) {
                 setBusy(path, {});
                 if (!error.isEmpty())
                     emit failed(nameOf(path), error);
                 scheduleRefresh();
             });
    };
    if (paired) {
        connectNow();
        return;
    }

    // pairing: scanning at the same time makes it slow and flaky
    if (m_discovering)
        call(m_adapter, adapterIface, QStringLiteral("StopDiscovery"), {}, -1, {});
    m_discovering = false;
    setBusy(path, QStringLiteral("pairing"));
    m_agent->setPairing(path);
    call(path, deviceIface, QStringLiteral("Pair"), {}, 60000,
         [this, path, connectNow](const QString &error) {
             m_agent->setPairing({});
             // a code shown for typing on the device is done with either way
             if (m_request.value(QStringLiteral("device")).toString() == path) {
                 m_request.clear();
                 emit pairingRequestChanged();
             }
             if (!error.isEmpty() && !error.contains(QLatin1String("AlreadyExists"))) {
                 setBusy(path, {});
                 emit failed(nameOf(path), error);
                 scheduleRefresh();
                 return;
             }
             // trusted: it may reconnect by itself later (headphones switched on)
             setProperty(path, deviceIface, QStringLiteral("Trusted"), true);
             connectNow();
         });
}

void BluetoothManager::answerPairing(bool accept, const QString &value)
{
    const QString kind = m_request.value(QStringLiteral("kind")).toString();
    const QString device = m_request.value(QStringLiteral("device")).toString();
    if (kind.isEmpty())
        return;
    m_request.clear();
    emit pairingRequestChanged();
    if (kind.startsWith(QLatin1String("display"))) {
        if (!accept)
            call(device, deviceIface, QStringLiteral("CancelPairing"), {}, -1, {});
        return;
    }
    m_agent->answer(accept, value);
}

void BluetoothManager::disconnectDevice(const QString &path)
{
    if (m_busy.contains(path))
        return;
    setBusy(path, QStringLiteral("disconnecting"));
    call(path, deviceIface, QStringLiteral("Disconnect"), {}, 15000,
         [this, path](const QString &error) {
             setBusy(path, {});
             if (!error.isEmpty())
                 emit failed(nameOf(path), error);
             scheduleRefresh();
         });
}

void BluetoothManager::forget(const QString &path)
{
    if (m_adapter.isEmpty())
        return;
    call(m_adapter, adapterIface, QStringLiteral("RemoveDevice"),
         {QVariant::fromValue(QDBusObjectPath(path))}, -1, [this, path](const QString &error) {
             if (!error.isEmpty())
                 emit failed(nameOf(path), error);
             scheduleRefresh();
         });
}

void BluetoothManager::call(const QString &path, const QString &interface, const QString &method,
                            const QList<QVariant> &args, int timeoutMs,
                            std::function<void(const QString &error)> done)
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, interface, method);
    message.setArguments(args);
    auto *watcher = new QDBusPendingCallWatcher(bus().asyncCall(message, timeoutMs), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, done] {
        watcher->deleteLater();
        const QDBusPendingReply<> reply = *watcher;
        if (done)
            done(reply.isError() ? reply.error().message() : QString());
    });
}

void BluetoothManager::setProperty(const QString &path, const QString &interface,
                                   const QString &name, const QVariant &value,
                                   std::function<void(const QString &error)> done)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        service, path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Set"));
    message << interface << name << QVariant::fromValue(QDBusVariant(value));
    auto *watcher = new QDBusPendingCallWatcher(bus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, done] {
        watcher->deleteLater();
        const QDBusPendingReply<> reply = *watcher;
        if (done)
            done(reply.isError() ? reply.error().message() : QString());
    });
}

} // namespace ginna
