// SPDX-License-Identifier: GPL-2.0-only
/*
 * ginna-shell: the Windows Phone style shell of the ginna distro.
 *
 * The shell is the Wayland compositor (QtWayland.Compositor, in QML). The C++ side only does
 * what QML cannot (apps/, launcher/) and is exposed as the Ginna.Shell QML module. The QML is
 * loaded from disk (platform::qmlDirectory()) so the UI can change without a rebuild.
 *
 *   ginna-shell            compositor on the phone (eglfs/KMS)
 *   ginna-shell --preview  UI only, in a 360x760 desktop window
 */
#include "platform/environment.h"
#include "platform/networkfactory.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QUrl>

using namespace ginna;

int main(int argc, char **argv)
{
    QGuiApplication::setApplicationName(QStringLiteral("ginna-shell"));
    QGuiApplication::setOrganizationName(QStringLiteral("ginna"));

    bool preview = false;
    for (int i = 1; i < argc; i++)
        preview = preview || qstrcmp(argv[i], "--preview") == 0;

    platform::applyCommonDefaults();
    if (!preview)
        platform::applyPhoneDefaults();

    QGuiApplication app(argc, argv);

    const QString qmlDir = platform::qmlDirectory();
    platform::loadFontsFrom(qmlDir + QStringLiteral("/../fonts"));

    platform::NetworkFactory networkFactory;   // outlives the engine
    QQmlApplicationEngine engine;
    engine.setNetworkAccessManagerFactory(&networkFactory);
    // our own QML modules, e.g. the keyboard style (QtQuick/VirtualKeyboard/Styles/ginna)
    engine.addImportPath(qmlDir + QStringLiteral("/import"));
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.load(QUrl::fromLocalFile(
        qmlDir + (preview ? QStringLiteral("/Preview.qml") : QStringLiteral("/Main.qml"))));
    return app.exec();
}
