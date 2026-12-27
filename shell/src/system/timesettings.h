// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QDateTime>
#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// Date & time through systemd-timedated (org.freedesktop.timedate1 on the system bus): time zone,
// automatic time (NTP), setting the clock. polkit lets the phone user do this
// (rootfs/apollo-shell/50-apollo-settings.rules). QML: the TimeSettings singleton.
class TimeSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString timezone READ timezone NOTIFY changed)
    Q_PROPERTY(bool automatic READ automatic WRITE setAutomatic NOTIFY changed)
    Q_PROPERTY(bool canAutomatic READ canAutomatic NOTIFY changed)

public:
    explicit TimeSettings(QObject *parent = nullptr);

    QString timezone() const { return m_timezone; }
    bool automatic() const { return m_automatic; }
    void setAutomatic(bool automatic);
    bool canAutomatic() const { return m_canAutomatic; }

    // all zones timedated knows, e.g. "Europe/Berlin"
    Q_INVOKABLE QStringList timezones() const;
    // "UTC+01:00" for a zone, now
    Q_INVOKABLE QString offsetLabel(const QString &zone) const;
    Q_INVOKABLE bool setTimezone(const QString &zone);
    // set the clock (only while automatic is off)
    Q_INVOKABLE bool setTime(const QDateTime &time);

signals:
    void changed();
    // the clock moved (set by hand): the shell redraws times
    void timeSet();

private slots:
    void reload();

private:
    QString m_timezone;
    bool m_automatic = false;
    bool m_canAutomatic = false;
};

} // namespace ginna
