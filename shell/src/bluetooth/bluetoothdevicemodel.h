// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "bluetooth/bluetoothdevice.h"

#include <QAbstractListModel>
#include <QList>

namespace ginna {

// The devices for QML (Bluetooth.devices): connected first, then paired, then the ones found by
// the scan, strongest first.
class BluetoothDeviceModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        PathRole = Qt::UserRole + 1,
        NameRole,
        KindRole,
        PairedRole,
        ConnectedRole,
        BusyRole,
    };

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // replace the list; rows that only changed values are updated in place (no flicker)
    void setDevices(QList<BluetoothDevice> devices);
    const QList<BluetoothDevice> &devices() const { return m_devices; }

private:
    QList<BluetoothDevice> m_devices;
};

} // namespace ginna
