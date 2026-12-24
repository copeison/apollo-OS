// SPDX-License-Identifier: GPL-2.0-only
#include "system/timesettings.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QTimeZone>

#include <ctime>

namespace ginna {

namespace {

const QString service = QStringLiteral("org.freedesktop.timedate1");
const QString path = QStringLiteral("/org/freedesktop/timedate1");
const QString interface = QStringLiteral("org.freedesktop.timedate1");

QDBusInterface timedated()
{
    return QDBusInterface(service, path, interface, QDBusConnection::systemBus());
}

bool succeeded(const QDBusMessage &reply, const char *what)
{
    if (reply.type() == QDBusMessage::ErrorMessage) {
        qWarning("timedated %s: %s", what, qPrintable(reply.errorMessage()));
        return false;
    }
    return true;
}

} // namespace

TimeSettings::TimeSettings(QObject *parent) : QObject(parent)
{
    QDBusConnection::systemBus().connect(
        service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("PropertiesChanged"), this, SLOT(reload()));
    reload();
}

void TimeSettings::reload()
{
    QDBusInterface bus = timedated();
    const QString zone = bus.property("Timezone").toString();
    if (!zone.isEmpty() && zone != m_timezone) {
        // this process (and the apps it starts) use the new zone from now on: glibc reads
        // /etc/localtime only once unless TZ changes
        qputenv("TZ", ":" + zone.toUtf8());
        tzset();
    }
    m_timezone = zone;
    m_automatic = bus.property("NTP").toBool();
    m_canAutomatic = bus.property("CanNTP").toBool();
    emit changed();
}

void TimeSettings::setAutomatic(bool automatic)
{
    if (succeeded(timedated().call(QStringLiteral("SetNTP"), automatic, false), "SetNTP"))
        reload();
}

QStringList TimeSettings::timezones() const
{
    QDBusReply<QStringList> reply = timedated().call(QStringLiteral("ListTimezones"));
    return reply.isValid() ? reply.value() : QStringList();
}

QString TimeSettings::offsetLabel(const QString &zone) const
{
    const QTimeZone tz(zone.toUtf8());
    if (!tz.isValid())
        return {};
    const int seconds = tz.offsetFromUtc(QDateTime::currentDateTimeUtc());
    const int minutes = qAbs(seconds) / 60;
    return QStringLiteral("UTC%1%2:%3")
        .arg(seconds < 0 ? QLatin1Char('-') : QLatin1Char('+'))
        .arg(minutes / 60, 2, 10, QLatin1Char('0'))
        .arg(minutes % 60, 2, 10, QLatin1Char('0'));
}

bool TimeSettings::setTimezone(const QString &zone)
{
    if (!succeeded(timedated().call(QStringLiteral("SetTimezone"), zone, false), "SetTimezone"))
        return false;
    reload();
    return true;
}

bool TimeSettings::setTime(const QDateTime &time)
{
    const qint64 usec = time.toMSecsSinceEpoch() * 1000;
    if (!succeeded(timedated().call(QStringLiteral("SetTime"), usec, false, false), "SetTime"))
        return false;
    emit timeSet();
    return true;
}

} // namespace ginna
