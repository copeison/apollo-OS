cmake_minimum_required(VERSION 3.21)
project(apollo-shell VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# GuiPrivate (QPlatformScreen::setPowerState, src/device/display.cpp) ties the binary to the exact
# Qt build: rebuild the shell after every Qt upgrade
set(QT_NO_PRIVATE_MODULE_WARNING ON)
# Multimedia: recording video from the camera (QVideoFrameInput, Qt 6.8)
find_package(Qt6 6.8 REQUIRED COMPONENTS Gui GuiPrivate Qml Quick DBus Network Multimedia)
qt_standard_project_setup(REQUIRES 6.5)

find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_SERVER REQUIRED IMPORTED_TARGET wayland-server)
# the volume: PipeWire through its PulseAudio API (pipewire-pulse)
pkg_check_modules(PULSE REQUIRED IMPORTED_TARGET libpulse)
# the cameras
pkg_check_modules(LIBCAMERA REQUIRED IMPORTED_TARGET libcamera)
# the Terminal's screen
pkg_check_modules(VTERM REQUIRED IMPORTED_TARGET vterm)
# the Music app's tags and covers
pkg_check_modules(TAGLIB REQUIRED IMPORTED_TARGET taglib>=2.0)

qt_add_executable(apollo-shell
    src/main.cpp
    # raises two global versions Qt advertises too low; wl_global_create must be in the
    # dynamic symbol table to take the place of libwayland-server's
    src/compositor/globalversions.cpp
)
target_link_libraries(apollo-shell PRIVATE PkgConfig::WAYLAND_SERVER PkgConfig::PULSE PkgConfig::LIBCAMERA
    PkgConfig::VTERM PkgConfig::TAGLIB util ${CMAKE_DL_LIBS})
target_link_options(apollo-shell PRIVATE "LINKER:--export-dynamic-symbol=wl_global_create")

# C++ types for the QML (import Ginna.Shell). The QML itself is installed as files and loaded
# at run time (qml/), so it is not part of this module.
qt_add_qml_module(apollo-shell
    URI Ginna.Shell
    VERSION 1.0
    SOURCES
        src/apps/desktopentry.h src/apps/desktopentry.cpp
        src/apps/appmodel.h src/apps/appmodel.cpp
        src/apps/builtinapps.h src/apps/builtinapps.cpp
        src/launcher/launcher.h src/launcher/launcher.cpp
        src/session/session.h src/session/session.cpp
        src/session/power.h src/session/power.cpp
        src/platform/environment.h src/platform/environment.cpp
        src/platform/networkfactory.h src/platform/networkfactory.cpp
        src/platform/screenshot.h src/platform/screenshot.cpp
        src/platform/migration.h src/platform/migration.cpp
        src/notifications/notification.h
        src/notifications/notificationserver.h src/notifications/notificationserver.cpp
        src/notifications/notificationmodel.h src/notifications/notificationmodel.cpp
        src/device/display.h src/device/display.cpp
        src/device/inputdevice.h src/device/inputdevice.cpp
        src/device/powerkey.h src/device/powerkey.cpp
        src/device/volumekeys.h src/device/volumekeys.cpp
        src/device/backlight.h src/device/backlight.cpp
        src/device/battery.h src/device/battery.cpp
        src/device/haptics.h src/device/haptics.cpp
        src/security/signin.h src/security/signin.cpp
        src/device/systeminfo.h src/device/systeminfo.cpp
        src/system/timesettings.h src/system/timesettings.cpp
        src/system/localesettings.h src/system/localesettings.cpp
        src/system/backgrounds.h src/system/backgrounds.cpp
        src/system/developeroptions.h src/system/developeroptions.cpp
        src/files/fileaccess.h src/files/fileaccess.cpp
        src/files/foldermodel.h src/files/foldermodel.cpp
        src/files/fileoperations.h src/files/fileoperations.cpp
        src/network/wifinetwork.h
        src/network/wifinetworkmodel.h src/network/wifinetworkmodel.cpp
        src/network/wifimanager.h src/network/wifimanager.cpp
        src/audio/volume.h src/audio/volume.cpp
        src/audio/keysounds.h src/audio/keysounds.cpp
        src/bluetooth/bluetoothdevice.h
        src/bluetooth/bluetoothdevicemodel.h src/bluetooth/bluetoothdevicemodel.cpp
        src/bluetooth/bluetoothagent.h src/bluetooth/bluetoothagent.cpp
        src/bluetooth/bluetoothmanager.h src/bluetooth/bluetoothmanager.cpp
        src/camera/cameracontroller.h src/camera/cameracontroller.cpp
        src/camera/cameraview.h src/camera/cameraview.cpp
        src/camera/focuscontroller.h src/camera/focuscontroller.cpp
        src/camera/videorecorder.h src/camera/videorecorder.cpp
        src/photos/medialibrary.h src/photos/medialibrary.cpp
        src/terminal/terminalsession.h src/terminal/terminalsession.cpp
        src/terminal/terminalview.h src/terminal/terminalview.cpp
        src/music/track.h src/music/track.cpp
        src/music/tagreader.h src/music/tagreader.cpp
        src/music/musicscanner.h src/music/musicscanner.cpp
        src/music/musiclibrary.h src/music/musiclibrary.cpp
        src/music/musicplayer.h src/music/musicplayer.cpp
        src/music/jellyfinclient.h src/music/jellyfinclient.cpp
        src/music/jellyfindownloads.h src/music/jellyfindownloads.cpp
)

# src/ for our own includes ("apps/appmodel.h"); the type folders because qmltyperegistrar includes
# the QML type headers by file name
target_include_directories(apollo-shell PRIVATE src src/apps src/launcher src/session
    src/notifications src/device src/system src/network src/audio src/security src/bluetooth
    src/camera src/photos src/files src/terminal src/music)
target_link_libraries(apollo-shell PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick Qt6::DBus Qt6::Network
    Qt6::Multimedia
    Qt6::GuiPrivate)  # QPlatformScreen::setPowerState (Display)
target_compile_options(apollo-shell PRIVATE -Wall -Wextra)

include(GNUInstallDirs)
install(TARGETS apollo-shell RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY qml/ DESTINATION ${CMAKE_INSTALL_DATADIR}/apollo-shell/qml)
