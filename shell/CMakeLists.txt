cmake_minimum_required(VERSION 3.21)
project(ginna-shell LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Gui Qml Quick)

add_executable(ginna-shell src/main.cpp)
target_link_libraries(ginna-shell PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick)
target_compile_options(ginna-shell PRIVATE -Wall -Wextra)

include(GNUInstallDirs)
install(TARGETS ginna-shell RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY qml/ DESTINATION ${CMAKE_INSTALL_DATADIR}/ginna-shell/qml)
