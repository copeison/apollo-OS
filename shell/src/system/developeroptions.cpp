// SPDX-License-Identifier: GPL-2.0-only
#include "system/developeroptions.h"

#include <QJSEngine>
#include <QSettings>

namespace ginna {

namespace {

const QString systemFilesKey = QStringLiteral("developer/systemFiles");
const QString terminalKey = QStringLiteral("developer/terminal");

} // namespace

DeveloperOptions::DeveloperOptions(QObject *parent) : QObject(parent)
{
    QSettings settings;
    m_systemFiles = settings.value(systemFilesKey, false).toBool();
    m_terminal = settings.value(terminalKey, false).toBool();
}

DeveloperOptions *DeveloperOptions::instance()
{
    static DeveloperOptions *options = new DeveloperOptions;
    return options;
}

DeveloperOptions *DeveloperOptions::create(QQmlEngine *, QJSEngine *)
{
    DeveloperOptions *options = instance();
    QJSEngine::setObjectOwnership(options, QJSEngine::CppOwnership);
    return options;
}

void DeveloperOptions::setSystemFiles(bool on)
{
    if (on == m_systemFiles)
        return;
    m_systemFiles = on;
    QSettings().setValue(systemFilesKey, on);
    emit systemFilesChanged();
}

void DeveloperOptions::setTerminal(bool on)
{
    if (on == m_terminal)
        return;
    m_terminal = on;
    QSettings().setValue(terminalKey, on);
    emit terminalChanged();
}

} // namespace ginna
