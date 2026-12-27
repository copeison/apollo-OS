// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace ginna {

// What unlocks the phone: nothing, a PIN or a password. Only a salted PBKDF2-SHA256 hash is kept
// (~/.config/apollo/signin, mode 0600), separate from the Linux account's password. Checks run off
// the UI thread; after too many wrong tries the next one has to wait. QML: the SignIn singleton
// (import Ginna.Shell).
class SignIn : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // "none", "pin" or "password"
    Q_PROPERTY(QString mode READ mode NOTIFY modeChanged)
    Q_PROPERTY(int pinLength READ pinLength NOTIFY modeChanged)
    // minutes the phone may be locked before unlocking needs the PIN/password; 0 = every time
    Q_PROPERTY(int graceMinutes READ graceMinutes WRITE setGraceMinutes NOTIFY graceMinutesChanged)
    // seconds until the next try is allowed (after too many wrong ones), else 0
    Q_PROPERTY(int waitSeconds READ waitSeconds NOTIFY waitSecondsChanged)
    // a check or a change is running
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)

public:
    explicit SignIn(QObject *parent = nullptr);

    QString mode() const { return m_mode; }
    int pinLength() const { return m_pinLength; }
    int graceMinutes() const { return m_graceMinutes; }
    void setGraceMinutes(int minutes);
    int waitSeconds() const;
    bool isBusy() const { return m_busy; }

    // checks `secret`; answers with verified(ok)
    Q_INVOKABLE void verify(const QString &secret);
    // changes what unlocks the phone (newMode "none" removes it); `current` must match the
    // present PIN/password if there is one. Answers with changed(ok).
    Q_INVOKABLE void change(const QString &newMode, const QString &newSecret,
                            const QString &current);

signals:
    void modeChanged();
    void graceMinutesChanged();
    void waitSecondsChanged();
    void busyChanged();
    void verified(bool ok);
    void changed(bool ok);

private:
    struct Stored {
        QString mode = QStringLiteral("none");
        int pinLength = 0;
        QByteArray salt;
        int iterations = 0;
        QByteArray hash;
    };

    void load();
    bool save(const Stored &stored);
    void setBusy(bool busy);
    void recordResult(bool ok);
    // runs `work` on another thread, then `done` with its result on this one
    void runAsync(std::function<bool()> work, std::function<void(bool)> done);

    QString m_mode = QStringLiteral("none");
    int m_pinLength = 0;
    QByteArray m_salt;
    int m_iterations = 0;
    QByteArray m_hash;

    int m_graceMinutes = 0;
    bool m_busy = false;
    int m_failures = 0;
    QDateTime m_waitUntil;
    QTimer m_waitTick;
};

} // namespace ginna
