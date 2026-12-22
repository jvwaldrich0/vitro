add_definitions(-DTRANSLATION_DOMAIN="vitro_kwin_deco")

################# configuration #################
configure_file(config-vitro.h.cmake ${CMAKE_CURRENT_BINARY_DIR}/config-vitro.h )

################# includes #################
include_directories(${CMAKE_SOURCE_DIR}/libvitrocommon)
include_directories(${CMAKE_BINARY_DIR}/libvitrocommon)

################# newt target #################
### plugin classes
set(vitrodecoration_SRCS
    vitrobutton.cpp
    vitrodecoration.cpp
    vitroexceptionlist.cpp
    vitrosettingsprovider.cpp
)
### build library
kconfig_add_kcfg_files(vitrodecoration_SRCS vitrosettings.kcfgc)
add_library(vitrodecoration MODULE
    ${vitrodecoration_SRCS}
    ${vitrodecoration_config_SRCS}
    ${vitrodecoration_config_PART_FORMS_HEADERS})

set_target_properties(vitrodecoration PROPERTIES
    OUTPUT_NAME org.kde.vitro
)

target_link_libraries(vitrodecoration
     PRIVATE
        vitrocommon6
        KF6::CoreAddons
        KF6::ConfigWidgets
        KF6::GuiAddons
        KF6::I18n
        KF6::IconThemes
        KF6::WindowSystem
        KF6::KCMUtils
        Qt6::DBus
        KDecoration3::KDecoration
)
install(TARGETS vitrodecoration DESTINATION ${KDE_INSTALL_PLUGINDIR}/${KDECORATION_PLUGIN_DIR})
install(FILES config/vitrodecorationconfig.desktop DESTINATION  ${KDE_INSTALL_DATADIR}/kservices6)
add_subdirectory(config)
