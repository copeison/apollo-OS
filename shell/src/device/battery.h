// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class QSocketNotifier;

namespace ginna {

// The battery and the charger (/sys/class/power_supply: "battery" and "usb", from the kernel's
// PMI632 battery monitor). Updated on the kernel's power_supply uevents and every few seconds.
// QML: the Battery singleton (import Ginna.Shell).
class Battery : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // 0..100
    Q_PROPERTY(int level READ level NOTIFY changed)
    // "charging", "full", "not charging" (plugged in, but the charger is idle), "discharging"
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(bool charging READ isCharging NOTIFY changed)
    Q_PROPERTY(bool pluggedIn READ isPluggedIn NOTIFY changed)
    // "good", "warm", "cool", "overheat", "cold", "overvoltage"
    Q_PROPERTY(QString health READ health NOTIFY changed)
    // mA, positive while charging
    Q_PROPERTY(int currentMa READ currentMa NOTIFY changed)
    Q_PROPERTY(int voltageMv READ voltageMv NOTIFY changed)
    // estimated minutes to empty (discharging) or to full (charging); -1 when unknown
    Q_PROPERTY(int minutesLeft READ minutesLeft NOTIFY changed)

public:
    explicit Battery(QObject *parent = nullptr);
    ~Battery() override;

    bool isAvailable() const { return m_available; }
    int level() const { return m_level; }
    QString state() const { return m_state; }
    bool isCharging() const { return m_state == QLatin1String("charging"); }
    bool isPluggedIn() const { return m_pluggedIn; }
    QString health() const { return m_health; }
    int currentMa() const { return m_currentMa; }
    int voltageMv() const { return m_voltageMv; }
    int minutesLeft() const { return m_minutesLeft; }

    // reads everything now
    Q_INVOKABLE void refresh();

signals:
    void changed();

private:
    void openUevents();
    void readUevents();

    QTimer m_poll;
    QSocketNotifier *m_uevents = nullptr;
    int m_ueventFd = -1;

    bool m_available = false;
    int m_level = 0;
    QString m_state;
    bool m_pluggedIn = false;
    QString m_health;
    int m_currentMa = 0;
    int m_voltageMv = 0;
    int m_minutesLeft = -1;
    // smoothed current for the time estimate, mA
    double m_avgCurrentMa = 0;
    bool m_avgValid = false;
    int m_chargeNowMah = 0;
    int m_chargeFullMah = 0;
};

} // namespace ginna
