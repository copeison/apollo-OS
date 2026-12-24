// SPDX-License-Identifier: GPL-2.0-only
#include "system/localesettings.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QLocale>
#include <QProcess>
#include <QVariantMap>

#include <algorithm>

namespace ginna {

namespace {

const QString service = QStringLiteral("org.freedesktop.locale1");
const QString path = QStringLiteral("/org/freedesktop/locale1");
const QString interface = QStringLiteral("org.freedesktop.locale1");

QDBusInterface localed()
{
    return QDBusInterface(service, path, interface, QDBusConnection::systemBus());
}

// "de_DE.utf8" (locale -a) -> "de_DE.UTF-8"
QString normalized(QString name)
{
    const int dot = name.indexOf(QLatin1Char('.'));
    if (dot >= 0)
        name = name.left(dot) + QStringLiteral(".UTF-8");
    return name;
}

// the UTF-8 locales that are generated
QVariantList generatedLocales()
{
    QProcess process;
    process.start(QStringLiteral("locale"), {QStringLiteral("-a")});
    process.waitForFinished(3000);
    QVariantList result;
    for (const QByteArray &line : process.readAllStandardOutput().split('\n')) {
        const QString entry = QString::fromUtf8(line.trimmed());
        if (!entry.contains(QLatin1Char('_')) || !entry.toLower().contains(QLatin1String("utf8")))
            continue;
        const QLocale locale(entry.left(entry.indexOf(QLatin1Char('.'))));
        result.append(QVariantMap{
            {QStringLiteral("name"), normalized(entry)},
            {QStringLiteral("label"),
             locale.nativeLanguageName() + QStringLiteral(" (") + locale.nativeTerritoryName() +
                 QLatin1Char(')')},
            {QStringLiteral("english"), QLocale::languageToString(locale.language()) +
                                            QStringLiteral(" (") +
                                            QLocale::territoryToString(locale.territory()) +
                                            QLatin1Char(')')},
        });
    }
    std::sort(result.begin(), result.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("english")).toString() <
               b.toMap().value(QStringLiteral("english")).toString();
    });
    return result;
}

} // namespace

LocaleSettings::LocaleSettings(QObject *parent)
    : QObject(parent), m_available(generatedLocales())
{
    QDBusConnection::systemBus().connect(
        service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("PropertiesChanged"), this, SLOT(reload()));
    reload();
}

void LocaleSettings::reload()
{
    const QStringList settings = localed().property("Locale").toStringList();
    QString lang;
    for (const QString &setting : settings) {
        if (setting.startsWith(QLatin1String("LANG=")))
            lang = setting.mid(5);
    }
    if (lang != m_locale) {
        m_locale = lang;
        // apps started from now on get it
        if (!lang.isEmpty())
            qputenv("LANG", lang.toUtf8());
        emit changed();
    }
}

bool LocaleSettings::setLocale(const QString &name)
{
    const QDBusMessage reply = localed().call(QStringLiteral("SetLocale"),
                                              QStringList{QStringLiteral("LANG=") + name}, false);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        qWarning("localed SetLocale: %s", qPrintable(reply.errorMessage()));
        return false;
    }
    reload();
    return true;
}

} // namespace ginna
