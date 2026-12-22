#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Build the Vitro icon theme over the current one (made for Glyph) and use it, or undo it.
# The base theme isn't changed: Vitro inherits from it.
# usage: icons.sh [--remove]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
name=Vitro; icons=${XDG_DATA_HOME:-$HOME/.local/share}/icons; out=$icons/$name
current() { kreadconfig6 --file kdeglobals --group Icons --key Theme --default breeze; }
apply() { "$(command -v plasma-changeicons || echo /usr/lib/plasma-changeicons)" "$1"; }

if [[ ${1:-} == --remove ]]; then
    [[ -f $out/base ]] || { echo "not installed" >&2; exit 1; }
    [[ $(current) == "$name" ]] && apply "$(< "$out/base")"
    rm -rf "$out"
    exit
fi

base=$(current); [[ $base != "$name" ]] || base=$(< "$out/base")
[[ -d $icons/$base/glyph ]] || { echo "$base has no glyphs to build from: select a Glyph theme first" >&2; exit 1; }
tmp=$(mktemp -d "$icons/.$name.XXXX"); trap 'rm -rf "$tmp"' EXIT; chmod 755 "$tmp"
python3 -B "$here/icons/build.py" "$icons/$base" "$tmp"
echo "$base" > "$tmp/base"
rm -rf "$out"; mv "$tmp" "$out"; trap - EXIT
# rebuilt icons keep their paths: drop the cached pictures and make running apps reload
rm -f "${XDG_CACHE_HOME:-$HOME/.cache}/icon-cache.kcache"
[[ $(current) != "$name" ]] || apply "$base"
apply "$name"
echo "icons installed over $base; undo with $0 --remove"
