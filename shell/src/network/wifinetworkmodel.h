// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include "network/wifinetwork.h"

#include <QAbstractListModel>
#include <QList>

namespace ginna {

// The networks in range for QML (Wifi.networks), the active one first, then by strength.
class WifiNetworkModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role { SsidRole = Qt::UserRole + 1, StrengthRole, SecuredRole, ActiveRole, KnownRole };

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // replace the list; rows that only changed values are updated in place (no flicker)
    void setNetworks(QList<WifiNetwork> networks);
    const QList<WifiNetwork> &networks() const { return m_networks; }

private:
    QList<WifiNetwork> m_networks;
};

} // namespace ginna
