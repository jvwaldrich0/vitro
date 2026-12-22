#####  config classes ææææææ

set(vitrodecoration_config_SRCS
  ../vitroexceptionlist.cpp
    vitroconfigwidget.cpp
    vitrodetectwidget.cpp
    vitroexceptiondialog.cpp
    vitroexceptionlistwidget.cpp
    vitroexceptionmodel.cpp
    vitroitemmodel.cpp
)
ki18n_wrap_ui(vitrodecoration_config_SRCS
    ui/vitroconfigurationui.ui
    ui/vitrodetectwidget.ui
    ui/vitroexceptiondialog.ui
    ui/vitroexceptionlistwidget.ui
)

kcoreaddons_add_plugin(kcm_vitrodecoration SOURCES kcm_vitrodecoration.cpp ${vitrodecoration_config_SRCS} INSTALL_NAMESPACE "${KDECORATION_KCM_PLUGIN_DIR}")
kconfig_add_kcfg_files(kcm_vitrodecoration ../vitrosettings.kcfgc)
target_include_directories(kcm_vitrodecoration PRIVATE ${CMAKE_SOURCE_DIR}/kdecoration ${CMAKE_BINARY_DIR}/kdecoration/)
target_link_libraries(kcm_vitrodecoration
     PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::DBus
        KDecoration3::KDecoration
     PRIVATE
        KF6::CoreAddons
        KF6::ConfigWidgets
        KF6::GuiAddons
        KF6::I18n
        KF6::IconThemes
        KF6::WindowSystem
        KF6::KCMUtils
)
kcmutils_generate_desktop_file(kcm_vitrodecoration)
