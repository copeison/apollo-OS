// SPDX-License-Identifier: GPL-2.0-only
#include "network/wifinetworkmodel.h"

#include <algorithm>

namespace ginna {

int WifiNetworkModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_networks.size());
}

QVariant WifiNetworkModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_networks.size())
        return {};
    const WifiNetwork &n = m_networks.at(index.row());
    switch (role) {
    case SsidRole: return n.ssid;
    case StrengthRole: return n.strength;
    case SecuredRole: return n.secured;
    case ActiveRole: return n.active;
    case KnownRole: return n.known;
    }
    return {};
}

QHash<int, QByteArray> WifiNetworkModel::roleNames() const
{
    return {{SsidRole, "ssid"},
            {StrengthRole, "strength"},
            {SecuredRole, "secured"},
            {ActiveRole, "active"},
            {KnownRole, "known"}};
}

void WifiNetworkModel::setNetworks(QList<WifiNetwork> networks)
{
    std::sort(networks.begin(), networks.end(), [](const WifiNetwork &a, const WifiNetwork &b) {
        if (a.active != b.active)
            return a.active;
        if (a.strength != b.strength)
            return a.strength > b.strength;
        return a.ssid < b.ssid;
    });
    const bool sameOrder =
        networks.size() == m_networks.size() &&
        std::equal(networks.cbegin(), networks.cend(), m_networks.cbegin(),
                   [](const WifiNetwork &a, const WifiNetwork &b) { return a.ssid == b.ssid; });
    if (sameOrder) {
        m_networks = std::move(networks);
        if (!m_networks.isEmpty())
            emit dataChanged(index(0), index(int(m_networks.size()) - 1));
        return;
    }
    beginResetModel();
    m_networks = std::move(networks);
    endResetModel();
}

} // namespace ginna
