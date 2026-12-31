#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Install Vitro for the current user and make it the application style, or undo it.
# Nothing is written outside the home directory; open apps keep their style until reopened.
# --dark and --light also switch the colors, Plasma theme, title bars, GTK and Konsole.
# usage: install.sh [--dark|--light|--remove]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); build=$here/build
plugins=$HOME/.local/lib/plugins; data=${XDG_DATA_HOME:-$HOME/.local/share}
config=${XDG_CONFIG_HOME:-$HOME/.config}; backup=${XDG_STATE_HOME:-$HOME/.local/state}/vitro/previous
qml=$HOME/.local/lib/qml/lu/waldrich/wallpaper; wallpaper=$data/plasma/wallpapers/lu.waldrich.wallpaper
scheme=${backup}-scheme; accent=${backup}-accent
get() { kreadconfig6 --file "$1" --group "$2" --key "$3"; }

if [[ ${1:-} == --remove ]]; then
    "$here/waldrich-look" undo || true
    "$here/desktop.sh" --remove
    # only undo settings that are still ours
    if [[ -f $backup ]]; then
        { read -r style; read -r bar; } < "$backup"
        [[ $(get kdeglobals KDE widgetStyle) == Vitro ]] && kwriteconfig6 --file kdeglobals --group KDE --key widgetStyle "${style:-Breeze}"
        if [[ $(get dolphinrc General ShowStatusBar) == FullWidth ]]; then
            if [[ $bar ]]; then kwriteconfig6 --file dolphinrc --group General --key ShowStatusBar "$bar"
            else kwriteconfig6 --file dolphinrc --group General --key ShowStatusBar --delete; fi
        fi
    fi
    if [[ -f $scheme && $(get kdeglobals General ColorScheme) == Vitro* ]]; then
        [[ ! -f $accent ]] || kwriteconfig6 --file kdeglobals --group General --key AccentColor "$(< "$accent")"
        plasma-apply-colorscheme "$(< "$scheme")" > /dev/null
    fi
    rm -f "$plugins/styles/vitro6.so" "$plugins/kstyle_config/vitrostyleconfig.so" "$data/kstyle/themes/vitro.themerc" \
        "$data"/color-schemes/Vitro{Dark,Light}.colors "$backup" "$scheme" "$accent" "$HOME/.local/bin/waldrich-look"
    rm -rf "$data/vitro" "$qml" "$wallpaper"
    ! grep -qs '^wallpaperplugin=lu.waldrich.wallpaper$' "$config/plasma-org.kde.plasma.desktop-appletsrc" ||
        echo "A desktop still uses Waldrich Collections: choose another wallpaper type in its settings."
    echo "Vitro removed. Reopen your apps."
    exit
fi

[[ :${QT_PLUGIN_PATH:-}: == *:$plugins:* ]] || { echo "add $plugins to QT_PLUGIN_PATH (in $config/plasma-workspace/env) and log in again first" >&2; exit 1; }
[[ -f $build/CMakeCache.txt ]] || cmake -S "$here" -B "$build" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DWITH_DECORATIONS=OFF > /dev/null
cmake --build "$build" -j"$(nproc)" > /dev/null

if [[ $(get kdeglobals KDE widgetStyle) != Vitro ]]; then
    mkdir -p "$(dirname "$backup")"
    printf '%s\n%s\n' "$(get kdeglobals KDE widgetStyle)" "$(get dolphinrc General ShowStatusBar)" > "$backup"
fi
# install replaces the file instead of writing into it, so running apps keep the old copy
install -Dm755 "$build/bin/vitro6.so" "$plugins/styles/vitro6.so"
install -Dm755 "$build/bin/kstyle_config/vitrostyleconfig.so" "$plugins/kstyle_config/vitrostyleconfig.so"
install -Dm644 "$here/kstyle/vitro.themerc" "$data/kstyle/themes/vitro.themerc"
install -Dm644 -t "$data/color-schemes" "$here"/colors/Vitro{Dark,Light}.colors
# waldrich-look, and what it needs from here
install -Dm755 "$here/waldrich-look" "$HOME/.local/bin/waldrich-look"
rm -rf "$data/vitro"
(cd "$here" && install -Dm644 -t "$data/vitro" VERSION && for d in colors gtk konsole plasma systemd; do install -Dm644 -t "$data/vitro/$d" "$d"/*.*; done)
install -m755 "$here/desktop.sh" "$data/vitro/desktop.sh"
if [[ -L $config/systemd/user/waldrich-look-wallpaper.path ]]; then # the accent follows the wallpaper: use the new unit
    systemctl --user daemon-reload && systemctl --user restart waldrich-look-wallpaper.path || true
fi
# the wallpaper: one more type to choose from, the one in use stays
install -Dm644 -t "$qml" "$build/qml/lu/waldrich/wallpaper"/{qmldir,libvitrowallpaperplugin.so}
rm -rf "$wallpaper"
mkdir -p "$wallpaper"
cp -r "$here/wallpaper/package/." "$wallpaper"
kwriteconfig6 --file kdeglobals --group KDE --key widgetStyle Vitro
kwriteconfig6 --file dolphinrc --group General --key ShowStatusBar FullWidth
case ${1:-} in --dark) colors=VitroDark ;; --light) colors=VitroLight ;; *) colors= ;; esac
if [[ $colors && -f $config/waldrich/appearance.json ]]; then
    # the colors belong to waldrich-look: change them there, then refresh the themes
    "$here/waldrich-look" set "mode=${1#--}"
    "$here/waldrich-look" apply
elif [[ $colors ]]; then
    now=$(get kdeglobals General ColorScheme)
    [[ $now == Vitro* ]] || { mkdir -p "$(dirname "$scheme")"; echo "${now:-BreezeLight}" > "$scheme"; }
    custom=$(get kdeglobals General AccentColor)
    if [[ $custom ]]; then mkdir -p "$(dirname "$accent")"; echo "$custom" > "$accent"; fi
    "$here/desktop.sh" scheme "$colors"
    "$here/desktop.sh" "${1#--}"
fi
echo "Vitro installed. Reopen your apps to see it; undo with $0 --remove"
