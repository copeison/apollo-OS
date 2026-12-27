// SPDX-License-Identifier: GPL-2.0-only
#include "platform/environment.h"

#include <QDirIterator>
#include <QFontDatabase>

namespace ginna::platform {

namespace {

void setDefault(const char *name, const QByteArray &value)
{
    if (qEnvironmentVariableIsEmpty(name))
        qputenv(name, value);
}

} // namespace

void applyPhoneDefaults()
{
    // straight on KMS: the 720x1520 panel at 2x, i.e. 360x760 logical
    setDefault("QT_QPA_PLATFORM", "eglfs");
    setDefault("QT_QPA_EGLFS_INTEGRATION", "eglfs_kms");
    setDefault("QT_SCALE_FACTOR", "2");
    // touch only: no mouse cursor
    setDefault("QT_QPA_EGLFS_HIDECURSOR", "1");
    // clients share GPU buffers by dmabuf: Mesa no longer has EGL_WL_bind_wayland_display
    setDefault("QT_WAYLAND_CLIENT_BUFFER_INTEGRATION", "linux-dmabuf-unstable-v1");
}

void applyCommonDefaults()
{
    // the status bar reads /sys (wlan0 state) through XMLHttpRequest
    setDefault("QML_XHR_ALLOW_FILE_READ", "1");
    // the on-screen keyboard: the shell's text fields, and through text-input the apps' ones
    setDefault("QT_IM_MODULE", "qtvirtualkeyboard");
}

QString qmlDirectory()
{
    return qEnvironmentVariable("APOLLO_SHELL_QML", QStringLiteral("/usr/share/apollo-shell/qml"));
}

void loadFontsFrom(const QString &dir)
{
    QDirIterator it(dir, {QStringLiteral("*.ttf")}, QDir::Files);
    while (it.hasNext())
        QFontDatabase::addApplicationFont(it.next());
}

} // namespace ginna::platform
