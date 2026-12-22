################# includes #################
include_directories(
    animations
    debug
    ${CMAKE_SOURCE_DIR}/libvitrocommon
    ${CMAKE_BINARY_DIR}/libvitrocommon
)

################# configuration #################
configure_file(config-vitro.h.cmake ${CMAKE_CURRENT_BINARY_DIR}/config-vitro.h)

########### next target ###############
set(vitro_PART_SRCS
    animations/vitroanimation.cpp
    animations/vitroanimations.cpp
    animations/vitroanimationdata.cpp
    animations/vitrobaseengine.cpp
    animations/vitrobusyindicatordata.cpp
    animations/vitrobusyindicatorengine.cpp
    animations/vitrodialdata.cpp
    animations/vitrodialengine.cpp
    animations/vitroenabledata.cpp
    animations/vitrogenericdata.cpp
    animations/vitroheaderviewdata.cpp
    animations/vitroheaderviewengine.cpp
    animations/vitroscrollbardata.cpp
    animations/vitroscrollbarengine.cpp
    animations/vitrospinboxengine.cpp
    animations/vitrospinboxdata.cpp
    animations/vitrostackedwidgetdata.cpp
    animations/vitrostackedwidgetengine.cpp
    animations/vitrotabbarengine.cpp
    animations/vitrotabbardata.cpp
    animations/vitrotoolboxengine.cpp
    animations/vitrotransitiondata.cpp
    animations/vitrotransitionwidget.cpp
    animations/vitrowidgetstateengine.cpp
    animations/vitrowidgetstatedata.cpp
    debug/vitrowidgetexplorer.cpp
    vitroaddeventfilter.cpp
    vitroblurhelper.cpp
    vitroframeshadow.cpp
    vitrohelper.cpp
    vitromdiwindowshadow.cpp
    vitromnemonics.cpp
    vitropropertynames.cpp
    vitroshadowhelper.cpp
    vitrosplitterproxy.cpp
    vitrostyle.cpp
    vitrostyleplugin.cpp
    vitrotileset.cpp
    vitrounifiedwindow.cpp
    vitrowindowmanager.cpp
    vitrotoolsareamanager.cpp
)

kconfig_add_kcfg_files(vitro_PART_SRCS ../kdecoration/vitrosettings.kcfgc)
kconfig_add_kcfg_files(vitro_PART_SRCS vitrostyleconfigdata.kcfgc)

add_library(vitro${QT_MAJOR_VERSION} MODULE ${vitro_PART_SRCS})

################# find Qt modules #################
if(QT_MAJOR_VERSION EQUAL 6)
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Quick QuickWidgets)
else()
    find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Quick QuickWidgets)
endif()

################# link Qt libraries #################
target_link_libraries(vitro${QT_MAJOR_VERSION}
    PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::DBus
    Qt${QT_MAJOR_VERSION}::Quick
)

if( VITRO_HAVE_QTQUICK )
    target_link_libraries(vitro${QT_MAJOR_VERSION}
        PRIVATE
            Qt${QT_MAJOR_VERSION}::QuickWidgets
            KF${QT_MAJOR_VERSION}::CoreAddons
    )
endif()

################# link KDE Frameworks #################
target_link_libraries(vitro${QT_MAJOR_VERSION}
    PRIVATE
    KF${QT_MAJOR_VERSION}::CoreAddons
    KF${QT_MAJOR_VERSION}::ConfigCore
    KF${QT_MAJOR_VERSION}::ConfigGui
    KF${QT_MAJOR_VERSION}::GuiAddons
    KF${QT_MAJOR_VERSION}::IconThemes
    KF${QT_MAJOR_VERSION}::WindowSystem
)

if(QT_MAJOR_VERSION STREQUAL "5")
    target_link_libraries(vitro${QT_MAJOR_VERSION} PRIVATE KF5::ConfigWidgets)
    if(VITRO_HAVE_QTQUICK)
        target_link_libraries(vitro${QT_MAJOR_VERSION} PRIVATE KF5::Kirigami2)
    endif()
else()
    target_link_libraries(vitro${QT_MAJOR_VERSION} PRIVATE KF6::ColorScheme)
    if(VITRO_HAVE_QTQUICK)
        target_link_libraries(vitro${QT_MAJOR_VERSION} PRIVATE KF6::KirigamiPlatform)
    endif()
endif()

################# link internal library #################
target_link_libraries(vitro${QT_MAJOR_VERSION} PRIVATE vitrocommon${QT_MAJOR_VERSION})

################# KDE style integration #################
if(KF${QT_MAJOR_VERSION}FrameworkIntegration_FOUND)
    target_link_libraries(vitro${QT_MAJOR_VERSION} PRIVATE KF${QT_MAJOR_VERSION}::Style)
endif()

if (WIN32)
    # As stated in https://docs.microsoft.com/en-us/cpp/c-runtime-library/math-constants M_PI only gets defined
    # when if _USE_MATH_DEFINES is defined
    target_compile_definitions(vitro${QT_MAJOR_VERSION} PRIVATE _USE_MATH_DEFINES _BSD_SOURCE)
endif()


########### install files ###############
if (FOR_FLATPAK)
    set(LIB_TARGET ${QT_PLUGINS_DIR}/styles/)
else()
    set(LIB_TARGET ${KDE_INSTALL_QTPLUGINDIR}/styles/)
endif()
install(TARGETS vitro${QT_MAJOR_VERSION} DESTINATION ${LIB_TARGET})

if (NOT FOR_FLATPAK)
    install(FILES vitro.themerc  DESTINATION  ${KDE_INSTALL_DATADIR}/kstyle/themes)
endif()

########### subdirectories ###############

if (QT_MAJOR_VERSION EQUAL "6" AND TARGET "KF6::KCMUtils" AND NOT FOR_FLATPAK)
    add_subdirectory(config)
endif()

########### tests ###############
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
