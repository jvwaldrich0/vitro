<div align="center">

# Vitro

**A Qt application style for KDE Plasma 6, inspired by liquid glass and the macOS Finder.**

![KDE Plasma 6](https://img.shields.io/badge/KDE_Plasma-6-1D99F3?logo=kde&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?logo=qt&logoColor=white)
[![GPL-2.0-or-later](https://img.shields.io/badge/license-GPL--2.0--or--later-green)](COPYING)

<img src="docs/dolphin-dark.webp" alt="Dolphin with a translucent sidebar that reaches the top of the window, over graphite contents" width="820">

</div>

Vitro is a fork of [Darkly](https://github.com/Bali10050/Darkly). It keeps Darkly's widgets and settings and adds:

- **A unified window** in Dolphin, Konsole and System Settings: no separate title bar, window buttons drawn into the window, rounded corners. In Dolphin the sidebar reaches the top edge.
- **A glass sidebar**, translucent over KWin's blur and tinted so a bright wallpaper doesn't turn it grey.
- **A calmer Dolphin**: no striped rows, discreet focus and hover, a full-width footer, accent-coloured icons in Places.
- **Two color schemes**, Vitro Dark (layered graphite) and Vitro Light.
- **An icon theme builder** with solid glyphs and flat blue folders (see [Icons](#icons)).

It was made to sit next to [Dynamic Island](https://github.com/jvwaldrich0/dynamic-island) and shares its accent colours.

<div align="center">
<img src="docs/settings-dark.webp" alt="System Settings with Vitro Dark" width="49%">
<img src="docs/settings-light.webp" alt="System Settings with Vitro Light" width="49%">
</div>

## Status

Early, and developed on one machine: Arch Linux, Plasma 6.7, Qt 6.12, X11 at 125% scale. It is meant for Wayland too, but the unified window hasn't been verified there yet. Reports are welcome.

Known issues:

- In Vitro Light, the selected item in Dolphin's Places has dark text on blue.
- Popups of the Plasma shell and GTK apps follow their own themes, not Vitro.

## Install

You need CMake, Extra CMake Modules, a C++20 compiler, Gettext, Qt 6 and KDE Frameworks 6 (ColorScheme, Config, CoreAddons, FrameworkIntegration, GuiAddons, I18n, IconThemes, KCMUtils, Kirigami, WindowSystem) with their development files.

Everything goes into your home directory, so Qt has to look for plugins there. Do this once, then log out and back in:

```sh
mkdir -p ~/.config/plasma-workspace/env
echo 'export QT_PLUGIN_PATH="$HOME/.local/lib/plugins${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"' > ~/.config/plasma-workspace/env/vitro.sh
```

Then:

```sh
git clone https://github.com/jvwaldrich0/vitro.git
cd vitro
./install.sh --dark    # or --light, or no option to keep your colors
```

Reopen your apps to see it. `./install.sh --remove` goes back to the style and colors you had.

For the glass, keep the **Blur** desktop effect on. Sidebar opacity and the other options are in System Settings, under the application style's settings.

To try it on one app without installing, after a build:

```sh
./try.sh dark dolphin
```

### Window decoration

The decoration, floating title bar effect and Plasma theme inherited from Darkly are in the tree, renamed. They compile, but `install.sh` leaves them out and Vitro hasn't been tested with them.

## Icons

`icons.sh` builds an icon theme over the one in use: solid one-colour glyphs, flat folders and file types, with everything else inherited. It needs a base theme with a `glyph/` folder in the layout of Glyph, which isn't published yet, so for now it won't run on other themes.

## Credits and license

Vitro is [GPL-2.0-or-later](COPYING), like the code it comes from. The first commit is an unmodified copy of Darkly 0.6.1, so everything after it is what Vitro changed.

- [Darkly](https://github.com/Bali10050/Darkly) by Bali10050 and contributors, itself built on Lightly and KDE's Breeze. See [AUTHORS](AUTHORS) and the file headers.
- The glyphs in `icons/symbols.json` are [Material Symbols](https://github.com/google/material-design-icons) by Google, under [Apache-2.0](icons/LICENSE-material-symbols.txt).
- Wallpaper in the screenshots: Alain Gehri, on Unsplash.
