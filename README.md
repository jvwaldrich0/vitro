<div align="center">

# Vitro

**A Qt application style for KDE Plasma 6, inspired by liquid glass and the macOS Finder.**

![KDE Plasma 6](https://img.shields.io/badge/KDE_Plasma-6-1D99F3?logo=kde&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?logo=qt&logoColor=white)
[![GPL-3.0-or-later](https://img.shields.io/badge/license-GPL--3.0--or--later-green)](LICENSE)

<img src="docs/dolphin-dark.webp" alt="Dolphin with a translucent sidebar that reaches the top of the window, over graphite contents" width="820">

</div>

Vitro restyles your Qt apps as dark or light glass, with a window format of its own:

- **A unified window** in Dolphin, Konsole and System Settings: no separate title bar, window buttons drawn into the window, rounded corners. In Dolphin the sidebar reaches the top edge.
- **A glass sidebar**, translucent over KWin's blur and tinted so a bright wallpaper doesn't turn it grey.
- **A calmer Dolphin**: no striped rows, discreet focus and hover, a full-width footer, accent-coloured icons in Places.
- **Two color schemes**, Vitro Dark (layered graphite) and Vitro Light.
- **The rest of the desktop**: a Plasma theme for popups and panels, title bars for every other app, GTK 3 and GTK 4 colors, and Konsole schemes.
- **An icon theme builder** with solid glyphs and flat blue folders (see [Icons](#icons)).

It was made to sit next to [Waldrich Island](https://github.com/jvwaldrich0/waldrich-island) and shares its accent colours.

<div align="center">
<img src="docs/settings-dark.webp" alt="System Settings with Vitro Dark" width="49%">
<img src="docs/settings-light.webp" alt="System Settings with Vitro Light" width="49%">
<img src="docs/plasma-dark.webp" alt="The Plasma calendar and panel with Vitro" width="49%">
<img src="docs/gtk-dark.webp" alt="Thunar, a GTK 3 app, with the Vitro title bar and colors" width="49%">
</div>

## Status

Early, and developed on one machine: Arch Linux, Plasma 6.7, Qt 6.12, X11 at 125% scale. It is meant for Wayland too, but the unified window hasn't been verified there yet. Reports are welcome.

Known issues:

- In Vitro Light, the selected item in Dolphin's Places has dark text on blue.
- In Vitro Light, some GTK 3 apps show pale icons in their sidebars.

## Install

You need CMake, Extra CMake Modules, a C++20 compiler, Gettext, Qt 6 and KDE Frameworks 6 (ColorScheme, Config, CoreAddons, FrameworkIntegration, GuiAddons, I18n, IconThemes, KCMUtils, KIO, Kirigami, WindowSystem) with their development files, plus libpng and libwebp for the wallpaper.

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

Reopen your apps to see it. `--dark` and `--light` also switch the Plasma theme, title bars, GTK colors and the color scheme of your Konsole profile. `./install.sh --remove` puts back what you had. On X11 the title bars are drawn for the display scale in use, so run it again after changing the scale.

### Change the look

`waldrich-look` changes the look while your apps run:

```sh
waldrich-look set mode=light accent=Purple textSize=115    # also "#rrggbb", interfaceSize, reducedMotion, highContrast
waldrich-look theme save Evening                           # then: theme use Evening
waldrich-look undo                                         # back to the settings from before the first use
```

- Nothing changes before the first `set`, `apply` or `theme use`; `--dry-run` shows what would. The first use applies the whole look, Vitro colors and desktop theme included.
- `interfaceSize` changes the height of buttons, menu items and tabs in the Vitro style: live in Qt Widgets apps, after reopening in Qt Quick ones. Icons, Plasma and GTK apps keep their size, and the display scale is never touched.
- `accent=wallpaper` takes the accent from the picture on the main screen, as Plasma sees it, and Blue when that is grey. It follows a new wallpaper after a few seconds, through a systemd user unit that exists only with this option on. It also follows the slideshow of [Waldrich Collections](#wallpapers); Plasma's own slideshow is followed only when you run `waldrich-look wallpaper`.
- Programs can follow the look: watch the folder `~/.config/waldrich` and, when `appearance.json` changes, run `waldrich-look show --json`. It has every setting, `applied`, and the accent as `colors`. The file is replaced in one step; `undo` removes it.

GTK 3 apps need [adw-gtk3](https://github.com/lassekongo83/adw-gtk3) installed. Without it they keep their theme.

For the glass, keep the **Blur** desktop effect on. Sidebar opacity and the other options are in System Settings, under the application style's settings.

To try it on one app without installing, after a build:

```sh
./try.sh dark dolphin
```

### Wallpapers

`install.sh` also adds a wallpaper type to Plasma, **Waldrich Collections**, and leaves the wallpaper you have. Choose it in *Desktop and Wallpaper*, for each screen; after an update, log in again to use the new version.

- Add a folder and it becomes a collection, with the pictures and videos in its subfolders. Files are never copied, moved or deleted, and removing a collection only takes it off the list. New and deleted files show up by themselves.
- Show one picture, or a slideshow of a collection: in order or shuffled, with *Next Wallpaper* in the desktop's menu. Broken files are skipped.
- Folders with thousands of pictures stay smooth: thumbnails are made only for what you look at and kept in the cache other KDE apps use.
- Videos play muted and over and over. They pause while a maximized or full-screen window covers the screen, while it is locked and, unless you turn that off, on battery; with reduced motion only a still frame shows. This needs `qt6-multimedia`, and `ffmpegthumbs` for their thumbnails; without the first, videos are left out and the rest works.
- Pictures are read in the background at the size of the screen. The fade is optional and off with reduced motion.

Checked in a nested Plasma 6.8 Wayland session, with two screens and scales of 100%, 125% and 150%. Not checked in an X11 session or on the lock screen.

It needs Qt 6.8 and KDE Frameworks 6.33; configure with `-DWITH_WALLPAPER=OFF` to leave it out.

### Decoration plugin

The title bars are SVG themes for KWin's Aurorae. The tree also has a compiled window decoration and a floating title bar effect. They compile, but `install.sh` leaves them out and they haven't been tested.

## Icons

`icons.sh` builds an icon theme over the one in use: solid one-colour glyphs, flat folders and file types, with everything else inherited. It needs a base theme with a `glyph/` folder in the layout of Glyph, which isn't published yet, so for now it won't run on other themes.

## Credits and license

Vitro is released under the [GNU General Public License](LICENSE), version 3 or later.

- Vitro builds on code from [Darkly](https://github.com/Bali10050/Darkly) 0.6.1 by Bali10050 and contributors, which comes from Lightly and KDE's Breeze, modified since December 2026. Those files keep their copyright and license notices (GPL-2.0-or-later or MIT). See [AUTHORS](AUTHORS).
- The glyphs in `icons/symbols.json` are [Material Symbols](https://github.com/google/material-design-icons) by Google, under [Apache-2.0](icons/LICENSE-material-symbols.txt).
- Wallpaper in the screenshots: Alain Gehri, on Unsplash.
