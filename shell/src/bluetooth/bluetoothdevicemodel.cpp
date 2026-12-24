// SPDX-License-Identifier: GPL-2.0-only
#include "bluetooth/bluetoothdevicemodel.h"

#include <algorithm>

namespace ginna {

int BluetoothDeviceModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_devices.size());
}

QVariant BluetoothDeviceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_devices.size())
        return {};
    const BluetoothDevice &d = m_devices.at(index.row());
    switch (role) {
    case PathRole: return d.path;
    case NameRole: return d.name;
    case KindRole: return d.kind;
    case PairedRole: return d.paired;
    case ConnectedRole: return d.connected;
    case BusyRole: return d.busy;
    }
    return {};
}

QHash<int, QByteArray> BluetoothDeviceModel::roleNames() const
{
    return {{PathRole, "path"},
            {NameRole, "name"},
            {KindRole, "kind"},
            {PairedRole, "paired"},
            {ConnectedRole, "connected"},
            {BusyRole, "busy"}};
}

void BluetoothDeviceModel::setDevices(QList<BluetoothDevice> devices)
{
    std::sort(devices.begin(), devices.end(),
              [](const BluetoothDevice &a, const BluetoothDevice &b) {
                  if (a.connected != b.connected)
                      return a.connected;
                  if (a.paired != b.paired)
                      return a.paired;
                  if (a.rssi != b.rssi)
                      return a.rssi > b.rssi;
                  return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
              });
    const bool sameOrder =
        devices.size() == m_devices.size() &&
        std::equal(devices.cbegin(), devices.cend(), m_devices.cbegin(),
                   [](const BluetoothDevice &a, const BluetoothDevice &b) {
                       return a.path == b.path;
                   });
    if (sameOrder) {
        m_devices = std::move(devices);
        if (!m_devices.isEmpty())
            emit dataChanged(index(0), index(int(m_devices.size()) - 1));
        return;
    }
    beginResetModel();
    m_devices = std::move(devices);
    endResetModel();
}

} // namespace ginna
