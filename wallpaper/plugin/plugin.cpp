// SPDX-License-Identifier: GPL-3.0-or-later
#include "renderer.h"

#include <QQmlEngineExtensionPlugin>

extern void qml_register_types_lu_waldrich_wallpaper();

class VitroWallpaperPlugin : public QQmlEngineExtensionPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlEngineExtensionInterface_iid)
public:
    explicit VitroWallpaperPlugin(QObject *parent = nullptr)
        : QQmlEngineExtensionPlugin(parent)
    {
        volatile auto registration = &qml_register_types_lu_waldrich_wallpaper; // or the linker drops it
        Q_UNUSED(registration)
    }

    void initializeEngine(QQmlEngine *engine, const char *) override
    {
        engine->addImageProvider(QLatin1StringView("lu.waldrich.wallpaper"), new Provider);
    }
};

#include "plugin.moc"
