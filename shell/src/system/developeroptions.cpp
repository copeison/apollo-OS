// SPDX-License-Identifier: GPL-2.0-only
#include "system/developeroptions.h"

#include <QJSEngine>
#include <QSettings>

namespace ginna {

namespace {

const QString systemFilesKey = QStringLiteral("developer/systemFiles");

} // namespace

DeveloperOptions::DeveloperOptions(QObject *parent) : QObject(parent)
{
    m_systemFiles = QSettings().value(systemFilesKey, false).toBool();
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

} // namespace ginna
