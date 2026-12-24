// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace ginna {

// Facts about the phone for Settings > About. QML: the SystemInfo singleton (import Ginna.Shell).
class SystemInfo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString deviceName READ deviceName CONSTANT)
    Q_PROPERTY(QString codename READ codename CONSTANT)
    Q_PROPERTY(QString osName READ osName CONSTANT)
    Q_PROPERTY(QString kernel READ kernel CONSTANT)
    Q_PROPERTY(QString processor READ processor CONSTANT)
    Q_PROPERTY(qint64 memoryBytes READ memoryBytes CONSTANT)

public:
    explicit SystemInfo(QObject *parent = nullptr);

    QString deviceName() const { return m_deviceName; }
    QString codename() const { return m_codename; }
    QString osName() const { return m_osName; }
    QString kernel() const { return m_kernel; }
    QString processor() const { return m_processor; }
    qint64 memoryBytes() const { return m_memoryBytes; }

    // the root file system: { total, free } in bytes (changes, so asked for each time)
    Q_INVOKABLE QVariantMap storage() const;

private:
    QString m_deviceName;
    QString m_codename;
    QString m_osName;
    QString m_kernel;
    QString m_processor;
    qint64 m_memoryBytes = 0;
};

} // namespace ginna
