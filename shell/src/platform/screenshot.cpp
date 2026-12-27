// SPDX-License-Identifier: GPL-2.0-only
#include "platform/screenshot.h"

#include <QDebug>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QQuickWindow>
#include <QSocketNotifier>

#include <csignal>
#include <fcntl.h>
#include <unistd.h>

namespace ginna::platform {

namespace {

int signalPipe[2] = {-1, -1};

void onSignal(int)
{
    const char byte = 1;
    // nothing to do if the pipe is full: a screenshot is coming already
    [[maybe_unused]] const ssize_t written = ::write(signalPipe[1], &byte, 1);
}

void saveScreenshot()
{
    for (QWindow *window : QGuiApplication::topLevelWindows()) {
        auto *quick = qobject_cast<QQuickWindow *>(window);
        if (!quick || !quick->isVisible())
            continue;
        const QImage image = quick->grabWindow();
        const QString path = QStringLiteral("/tmp/apollo-shell.png");
        QFile file(path);
        if (image.isNull() || !file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            qWarning() << "screenshot: can't save" << path;
            return;
        }
        file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
        image.save(&file, "PNG");
        qInfo() << "screenshot:" << path;
        return;
    }
}

} // namespace

void installScreenshotSignal()
{
    if (::pipe2(signalPipe, O_CLOEXEC | O_NONBLOCK) < 0)
        return;
    auto *notifier = new QSocketNotifier(signalPipe[0], QSocketNotifier::Read, qApp);
    QObject::connect(notifier, &QSocketNotifier::activated, qApp, [] {
        char buffer[16];
        while (::read(signalPipe[0], buffer, sizeof buffer) > 0) {
        }
        saveScreenshot();
    });
    struct sigaction action = {};
    action.sa_handler = onSignal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART;
    sigaction(SIGUSR1, &action, nullptr);
}

} // namespace ginna::platform
