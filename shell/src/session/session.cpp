// SPDX-License-Identifier: GPL-2.0-only
#include "session/session.h"

#include <QCoreApplication>

namespace ginna {

Session::Session(QObject *parent)
    : QObject(parent), m_previewMode(previewRequested()),
      m_snapshotPath(qEnvironmentVariable("GINNA_SHELL_SNAPSHOT"))
{}

bool Session::previewRequested()
{
    return QCoreApplication::arguments().contains(QStringLiteral("--preview"));
}

} // namespace ginna
