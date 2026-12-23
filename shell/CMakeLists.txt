cmake_minimum_required(VERSION 3.21)
project(ginna-shell VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(ginna-shell src/main.cpp)

# C++ types for the QML (import Ginna.Shell). The QML itself is installed as files and loaded
# at run time (qml/), so it is not part of this module.
qt_add_qml_module(ginna-shell
    URI Ginna.Shell
    VERSION 1.0
    SOURCES
        src/apps/desktopentry.h src/apps/desktopentry.cpp
        src/apps/appmodel.h src/apps/appmodel.cpp
        src/launcher/launcher.h src/launcher/launcher.cpp
        src/session/session.h src/session/session.cpp
        src/platform/environment.h src/platform/environment.cpp
)

# src/ for our own includes ("apps/appmodel.h"); the type folders because qmltyperegistrar includes
# the QML type headers by file name
target_include_directories(ginna-shell PRIVATE src src/apps src/launcher src/session)
target_link_libraries(ginna-shell PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick)
target_compile_options(ginna-shell PRIVATE -Wall -Wextra)

include(GNUInstallDirs)
install(TARGETS ginna-shell RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY qml/ DESTINATION ${CMAKE_INSTALL_DATADIR}/ginna-shell/qml)
