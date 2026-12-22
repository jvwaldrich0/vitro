#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Open one app with Vitro, without installing anything or touching ~/.config.
# Set VITRO_ICONS to try another icon theme.
# usage: try.sh dark|light <app> [args...]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); plugins=$here/build/plugins
case ${1:-} in dark) scheme=VitroDark ;; light) scheme=VitroLight ;; *) echo "usage: $0 dark|light <app> [args...]" >&2; exit 2 ;; esac
shift; [[ $# -gt 0 ]] || { echo "missing app" >&2; exit 2; }
[[ -e $plugins/styles/vitro6.so ]] || { echo "build Vitro first (see README.md)" >&2; exit 1; }
icons=${VITRO_ICONS:-$(kreadconfig6 --file kdeglobals --group Icons --key Theme --default breeze)}
cfg=$(mktemp -d); trap 'rm -rf "$cfg"' EXIT
{ cat "$here/colors/$scheme.colors"; printf '\n[KDE]\nwidgetStyle=Vitro\n[Icons]\nTheme=%s\n' "$icons"; } > "$cfg/kdeglobals"
# apps also keep window layouts and history outside ~/.config: isolate those too, and
# keep the user's icons, themes and places readable
for f in dolphinrc konsolerc; do [[ -f $HOME/.config/$f ]] && cp "$HOME/.config/$f" "$cfg/"; done
kwriteconfig6 --file "$cfg/dolphinrc" --group General --key ShowStatusBar FullWidth
data=${XDG_DATA_HOME:-$HOME/.local/share}; mkdir -p "$cfg/data" "$cfg/state"
[[ -f $data/user-places.xbel ]] && cp "$data/user-places.xbel" "$cfg/data/"
export XDG_DATA_HOME=$cfg/data XDG_STATE_HOME=$cfg/state XDG_DATA_DIRS=$data:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}
XDG_CONFIG_HOME=$cfg QT_PLUGIN_PATH=$plugins${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH} QT_STYLE_OVERRIDE=Vitro "$@"
