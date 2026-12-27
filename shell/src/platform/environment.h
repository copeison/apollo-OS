// SPDX-License-Identifier: GPL-2.0-only
#pragma once

#include <QString>

namespace ginna::platform {

// Before QGuiApplication: defaults for running as the compositor on the phone (eglfs on KMS,
// scale 2, no cursor, dmabuf client buffers). Variables already set are kept.
void applyPhoneDefaults();

// Before QGuiApplication: settings needed in every mode.
void applyCommonDefaults();

// Directory with the QML (APOLLO_SHELL_QML, default /usr/share/apollo-shell/qml).
QString qmlDirectory();

// Register the .ttf files in `dir` with the application (desktop preview without Selawik).
void loadFontsFrom(const QString &dir);

} // namespace ginna::platform
