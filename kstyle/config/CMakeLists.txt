### configuration plugin
add_definitions(-DTRANSLATION_DOMAIN=\"vitro_style_config\")
set(kstyle_vitro_config_PART_SRCS vitrostyleconfig.cpp)

set(kstyle_vitro_config_PART_SRCS ${kstyle_vitro_config_PART_SRCS} vitrostyleconfigmodule.cpp)

kconfig_add_kcfg_files(kstyle_vitro_config_PART_SRCS ../vitrostyleconfigdata.kcfgc)
set(kstyle_vitro_config_PART_FORMS ui/vitrostyleconfig.ui)
ki18n_wrap_ui(kstyle_vitro_config_PART_FORMS_HEADERS ${kstyle_vitro_config_PART_FORMS})

kcoreaddons_add_plugin(vitrostyleconfig SOURCES
    ${kstyle_vitro_config_PART_SRCS}
    ${kstyle_vitro_config_PART_FORMS_HEADERS}
    INSTALL_NAMESPACE "kstyle_config"
)

target_link_libraries(vitrostyleconfig Qt6::Core Qt6::Gui Qt6::Widgets Qt6::DBus)
target_link_libraries(vitrostyleconfig KF6::CoreAddons KF6::ConfigCore KF6::ConfigWidgets KF6::I18n)
if(QT_MAJOR_VERSION STREQUAL "6")
    target_link_libraries(vitrostyleconfig KF6::KCMUtils)
endif()
kcmutils_generate_desktop_file(vitrostyleconfig)

set(vitro_settings_SOURCES main.cpp)
add_executable(vitro-settings ${vitro_settings_SOURCES} )
target_link_libraries(vitro-settings Qt6::Core Qt6::Gui Qt6::Widgets )
target_link_libraries(vitro-settings KF6::I18n KF6::KCMUtils KF6::CoreAddons)

set_target_properties(vitro-settings PROPERTIES OUTPUT_NAME vitro-settings${QT_MAJOR_VERSION})

install(TARGETS vitro-settings ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

# icon
ecm_install_icons(ICONS sc-apps-vitro-settings.svgz
    DESTINATION ${KDE_INSTALL_ICONDIR}
    THEME hicolor )


