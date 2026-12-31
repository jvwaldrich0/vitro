# SPDX-License-Identifier: GPL-3.0-or-later
# The Plasma wallpaper: a QML package, and a QML module for the work done in the background.
find_package(Qt6 6.8 REQUIRED COMPONENTS Quick)
find_package(KF6Config 6.33 REQUIRED)
find_package(PNG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WebP REQUIRED IMPORTED_TARGET libwebp)

set(SOURCES decode.cpp decode.h shrink.cpp shrink.h pictures.cpp pictures.h collections.cpp collections.h slideshow.cpp slideshow.h renderer.cpp renderer.h)
list(TRANSFORM SOURCES PREPEND plugin/)

set(MODULE lu/waldrich/wallpaper)
qt6_add_library(vitrowallpaperplugin MODULE)
qt6_add_qml_module(vitrowallpaperplugin
    URI lu.waldrich.wallpaper
    VERSION 1.0
    PLUGIN_TARGET vitrowallpaperplugin
    CLASS_NAME VitroWallpaperPlugin
    NO_GENERATE_PLUGIN_SOURCE
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/${MODULE}
    SOURCES ${SOURCES} plugin/plugin.cpp
)
set_target_properties(vitrowallpaperplugin PROPERTIES PREFIX lib) # Qt looks for nothing else
target_include_directories(vitrowallpaperplugin PRIVATE plugin)
target_link_libraries(vitrowallpaperplugin PRIVATE Qt6::Quick KF6::ConfigCore PNG::PNG PkgConfig::WebP)

install(TARGETS vitrowallpaperplugin DESTINATION ${KDE_INSTALL_QMLDIR}/${MODULE})
install(FILES ${CMAKE_BINARY_DIR}/qml/${MODULE}/qmldir DESTINATION ${KDE_INSTALL_QMLDIR}/${MODULE})
install(DIRECTORY package/ DESTINATION ${KDE_INSTALL_DATADIR}/plasma/wallpapers/lu.waldrich.wallpaper)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt6_add_executable(tst_wallpaper tests/tst_wallpaper.cpp ${SOURCES})
    set_target_properties(tst_wallpaper PROPERTIES AUTOMOC ON)
    target_include_directories(tst_wallpaper PRIVATE plugin)
    target_link_libraries(tst_wallpaper PRIVATE Qt6::Quick Qt6::Test KF6::ConfigCore PNG::PNG PkgConfig::WebP)
    add_test(NAME wallpaper COMMAND tst_wallpaper)
    set_tests_properties(wallpaper PROPERTIES TIMEOUT 120 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
