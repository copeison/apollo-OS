// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// Region & language through systemd-localed (org.freedesktop.locale1): the system LANG, chosen
// from the locales that are generated (rootfs/locales.txt, ginna-firstboot). Apps started after a
// change get it (LANG in the shell's environment); the shell's own texts are English.
// QML: the LocaleSettings singleton.
class LocaleSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // e.g. "en_US.UTF-8"
    Q_PROPERTY(QString locale READ locale NOTIFY changed)
    // [{ name: "de_DE.UTF-8", label: "Deutsch (Deutschland)", english: "German (Germany)" }]
    Q_PROPERTY(QVariantList available READ available CONSTANT)

public:
    explicit LocaleSettings(QObject *parent = nullptr);

    QString locale() const { return m_locale; }
    QVariantList available() const { return m_available; }

    Q_INVOKABLE bool setLocale(const QString &name);

signals:
    void changed();

private slots:
    void reload();

private:
    QString m_locale;
    QVariantList m_available;
};

} // namespace ginna
