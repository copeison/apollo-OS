// SPDX-License-Identifier: GPL-2.0-only
#include "security/signin.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPasswordDigestor>
#include <QPointer>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QThread>

#include <algorithm>
#include <memory>

namespace ginna {

namespace {

// PBKDF2-SHA256 work factor: a few hundred ms per check on the phone (Cortex-A53)
constexpr int defaultIterations = 60000;
constexpr int saltBytes = 16;
constexpr int hashBytes = 32;

// wrong tries allowed before each wait, and the wait
constexpr int freeTries = 5;
constexpr int waitSecondsPerLockout = 30;

const QString graceKey = QStringLiteral("signin/graceMinutes");

QString storePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/apollo/signin");
}

QByteArray derive(const QString &secret, const QByteArray &salt, int iterations)
{
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, secret.toUtf8(), salt,
                                              iterations, hashBytes);
}

// compares without stopping at the first difference
bool sameBytes(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size())
        return false;
    unsigned char diff = 0;
    for (qsizetype i = 0; i < a.size(); i++)
        diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}

} // namespace

SignIn::SignIn(QObject *parent) : QObject(parent)
{
    m_graceMinutes = QSettings().value(graceKey, 0).toInt();
    m_waitTick.setInterval(1000);
    connect(&m_waitTick, &QTimer::timeout, this, [this] {
        if (waitSeconds() == 0)
            m_waitTick.stop();
        emit waitSecondsChanged();
    });
    load();
}

void SignIn::load()
{
    QFile file(storePath());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject o = QJsonDocument::fromJson(file.readAll()).object();
    const QString mode = o.value(QStringLiteral("mode")).toString();
    if (mode != QLatin1String("pin") && mode != QLatin1String("password"))
        return;
    m_mode = mode;
    m_pinLength = o.value(QStringLiteral("length")).toInt();
    m_salt = QByteArray::fromHex(o.value(QStringLiteral("salt")).toString().toLatin1());
    m_iterations = o.value(QStringLiteral("iterations")).toInt();
    m_hash = QByteArray::fromHex(o.value(QStringLiteral("hash")).toString().toLatin1());
    if (m_salt.isEmpty() || m_iterations <= 0 || m_hash.size() != hashBytes) {
        // unreadable: keep the phone locked rather than open; only a valid change replaces it
        qWarning("signin: %s is damaged", qPrintable(storePath()));
        m_hash = QByteArray(hashBytes, '\0');
        m_iterations = defaultIterations;
        m_salt = QByteArray(saltBytes, '\0');
    }
}

bool SignIn::save(const Stored &stored)
{
    QDir().mkpath(QFileInfo(storePath()).path());
    if (stored.mode == QLatin1String("none")) {
        QFile::remove(storePath());
        return !QFile::exists(storePath());
    }

    QJsonObject o;
    o.insert(QStringLiteral("mode"), stored.mode);
    o.insert(QStringLiteral("length"), stored.pinLength);
    o.insert(QStringLiteral("salt"), QString::fromLatin1(stored.salt.toHex()));
    o.insert(QStringLiteral("iterations"), stored.iterations);
    o.insert(QStringLiteral("hash"), QString::fromLatin1(stored.hash.toHex()));

    QSaveFile file(storePath());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    file.write(QJsonDocument(o).toJson(QJsonDocument::Compact));
    return file.commit();
}

void SignIn::setGraceMinutes(int minutes)
{
    minutes = qMax(0, minutes);
    if (minutes == m_graceMinutes)
        return;
    m_graceMinutes = minutes;
    QSettings().setValue(graceKey, minutes);
    emit graceMinutesChanged();
}

int SignIn::waitSeconds() const
{
    if (!m_waitUntil.isValid())
        return 0;
    const qint64 ms = QDateTime::currentDateTimeUtc().msecsTo(m_waitUntil);
    return ms > 0 ? int((ms + 999) / 1000) : 0;
}

void SignIn::setBusy(bool busy)
{
    if (busy == m_busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void SignIn::recordResult(bool ok)
{
    if (ok) {
        m_failures = 0;
        return;
    }
    if (++m_failures >= freeTries) {
        m_waitUntil = QDateTime::currentDateTimeUtc().addSecs(waitSecondsPerLockout);
        m_failures = freeTries - 1;   // one more wrong try after the wait means another wait
        m_waitTick.start();
        emit waitSecondsChanged();
    }
}

void SignIn::runAsync(std::function<bool()> work, std::function<void(bool)> done)
{
    setBusy(true);
    QPointer<SignIn> self(this);
    QThread *thread = QThread::create([self, work, done] {
        const bool ok = work();
        QMetaObject::invokeMethod(qApp, [self, done, ok] {
            if (!self)
                return;
            self->setBusy(false);
            done(ok);
        }, Qt::QueuedConnection);
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void SignIn::verify(const QString &secret)
{
    if (m_busy)
        return;
    if (m_mode == QLatin1String("none")) {
        emit verified(true);
        return;
    }
    if (waitSeconds() > 0) {
        emit verified(false);
        return;
    }

    const QByteArray salt = m_salt, expected = m_hash;
    const int iterations = m_iterations;
    runAsync([secret, salt, iterations, expected] {
        return sameBytes(derive(secret, salt, iterations), expected);
    }, [this](bool ok) {
        recordResult(ok);
        emit verified(ok);
    });
}

void SignIn::change(const QString &newMode, const QString &newSecret, const QString &current)
{
    if (m_busy)
        return;
    if (newMode != QLatin1String("none") && newMode != QLatin1String("pin")
        && newMode != QLatin1String("password")) {
        emit changed(false);
        return;
    }
    if (newMode == QLatin1String("pin")
        && (newSecret.size() < 4 || !std::all_of(newSecret.begin(), newSecret.end(),
                                                 [](QChar c) { return c.isDigit(); }))) {
        emit changed(false);
        return;
    }
    if (newMode == QLatin1String("password") && newSecret.size() < 4) {
        emit changed(false);
        return;
    }
    if (m_mode != QLatin1String("none") && waitSeconds() > 0) {
        emit changed(false);
        return;
    }

    const bool hadSecret = m_mode != QLatin1String("none");
    const QByteArray salt = m_salt, expected = m_hash;
    const int iterations = m_iterations;
    auto result = std::make_shared<Stored>();
    result->mode = newMode;

    runAsync([=] {
        if (hadSecret && !sameBytes(derive(current, salt, iterations), expected))
            return false;
        if (newMode != QLatin1String("none")) {
            result->pinLength = newMode == QLatin1String("pin") ? int(newSecret.size()) : 0;
            result->salt.resize(saltBytes);
            QRandomGenerator::system()->generate(result->salt.begin(), result->salt.end());
            result->iterations = defaultIterations;
            result->hash = derive(newSecret, result->salt, result->iterations);
        }
        return true;
    }, [this, hadSecret, result](bool ok) {
        if (hadSecret)
            recordResult(ok);
        if (ok && !save(*result)) {
            qWarning("signin: cannot write %s", qPrintable(storePath()));
            ok = false;
        }
        if (ok) {
            m_mode = result->mode;
            m_pinLength = result->pinLength;
            m_salt = result->salt;
            m_iterations = result->iterations;
            m_hash = result->hash;
            emit modeChanged();
        }
        emit changed(ok);
    });
}

} // namespace ginna
