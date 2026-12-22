#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Render the gallery in both schemes, isolated from the user's session and config.
# usage: shoot.sh <build dir> <wallpaper> <output dir>
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); build=$(realpath "$1"); wall=$(realpath "$2"); mkdir -p "$3"; out=$(realpath "$3")
# the KDE platform theme crashes in QMenuBar when offscreen, so it is left out
cfg=$(mktemp -d); trap 'rm -rf "$cfg"' EXIT
pids=()
for s in VitroDark VitroLight; do
  mkdir -p "$cfg/$s"
  env -u DISPLAY -u WAYLAND_DISPLAY XDG_CONFIG_HOME="$cfg/$s" QT_QPA_PLATFORM=offscreen \
    QT_PLUGIN_PATH="$build/plugins" QT_STYLE_OVERRIDE=Vitro \
    timeout 30 "$build/bin/vitro-gallery" "$here/../colors/$s.colors" "$wall" "$out/$s.png" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done
