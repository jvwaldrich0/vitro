#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Use Vitro outside the Qt style too: Plasma theme, title bars, GTK colors and Konsole.
# install.sh calls it. The settings it replaces are kept and put back by --remove.
# usage: desktop.sh dark|light|--remove, or desktop.sh scheme <color scheme>
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
data=${XDG_DATA_HOME:-$HOME/.local/share}; config=${XDG_CONFIG_HOME:-$HOME/.config}
installed=${XDG_STATE_HOME:-$HOME/.local/state}/vitro/desktop
state=${VITRO_DESKTOP_STATE:-$installed} # waldrich-look keeps its own
get() { kreadconfig6 --file "$1" --group "$2" --key "$3" "${@:4}"; }
put() { if [[ $4 ]]; then kwriteconfig6 --file "$1" --group "$2" --key "$3" "$4"; else kwriteconfig6 --file "$1" --group "$2" --key "$3" --delete; fi; }
# keep the first value found; "=" marks the end, and "==" is a key that was there but empty
keep() { [[ -f $state/$1 ]] || printf '%s\n%s\n%s\n%s=\n' "$2" "$3" "$4" "$(v=$(get "$2" "$3" "$4" --default absent); case $v in absent) ;; '') echo = ;; *) echo "$v" ;; esac)" > "$state/$1"; }
swap() { keep "$1" "$2" "$3" "$4"; put "$2" "$3" "$4" "$5"; }
restore() { # name, value prefix that is still ours
    [[ -f $state/$1 ]] || return 0
    { read -r file; read -r group; read -r key; IFS= read -r old; } < "$state/$1"
    [[ $(get "$file" "$group" "$key") == $2 ]] || return 0
    if [[ $old == == ]]; then kwriteconfig6 --file "$file" --group "$group" --key "$key" ''; else put "$file" "$group" "$key" "${old%=}"; fi
}
bus() { timeout 5 qdbus6 "$@" 2> /dev/null || true; }
# move a built theme over the one in use, file by file and only what differs: Plasma, the dock and
# KWin read it live, and go on without a file they find missing. Fails if all was the same
place() { # built folder, its place
    local file files changed=
    files=$(cd "$1" && find . -type f)
    [[ ! -d $2 ]] || while IFS= read -r file; do
        grep -qxF -- "$file" <<< "$files" || { rm -f "$2/$file"; changed=1; }
    done < <(cd "$2" && find . -type f)
    while IFS= read -r file; do
        ! cmp -s "$1/$file" "$2/$file" || continue
        mkdir -p "$(dirname "$2/$file")"; mv -f "$1/$file" "$2/$file"; changed=1
    done <<< "$files"
    [[ $changed ]]
}
plasma_theme() { plasma-apply-desktoptheme "$1" > /dev/null 2>&1 || true; }
deco=org.kde.kdecoration2

if [[ ${1:-} == scheme ]]; then
    # a custom accent color would replace the blue of the scheme, and dull it
    [[ -z $(get kdeglobals General AccentColor) ]] || kwriteconfig6 --file kdeglobals --group General --key AccentColor --delete
    # applying the scheme already in use does nothing, even if its file changed
    [[ $(get kdeglobals General ColorScheme) != "$2" ]] || plasma-apply-colorscheme BreezeDark > /dev/null
    plasma-apply-colorscheme "$2" > /dev/null
    exit
fi

if [[ ${1:-} == --remove ]]; then
    [[ -d $state ]] || exit 0
    if [[ $(get plasmarc Theme name) == vitro ]]; then plasma_theme "$(< "$state/plasma")"; fi
    if [[ $(get kwinrc $deco theme) == __aurorae__svg__Vitro* ]]; then
        restore deco-left XIA; restore deco-size None; restore deco-auto false; restore deco-right ''; restore deco-library org.kde.kwin.aurorae.v2; restore deco-theme '__aurorae__svg__Vitro*'
        bus org.kde.KWin /KWin reconfigure
    fi
    if [[ -f $state/gtk3 && $(bus org.kde.GtkConfig /GtkConfig gtkTheme) == adw-gtk3* ]]; then bus org.kde.GtkConfig /GtkConfig setGtkTheme "$(< "$state/gtk3")"; fi
    restore konsole "$(cat "$state/konsole-set" 2> /dev/null || echo 'Vitro*')"
    # install.sh still uses the files: only the settings were waldrich-look's
    if [[ $state != "$installed" && -d $installed ]]; then rm -rf "$state"; exit; fi
    for v in 3 4; do
        rm -f "$config/gtk-$v.0/vitro.css"
        [[ ! -f $config/gtk-$v.0/gtk.css ]] || sed -i "/^@import 'vitro.css';$/d" "$config/gtk-$v.0/gtk.css"
    done
    rm -rf "$data/plasma/desktoptheme/vitro" "$data"/aurorae/themes/Vitro{Dark,Light} "$data"/konsole/Vitro{Dark,Light}.colorscheme "$state"
    exit
fi

case ${1:-} in dark) mode=Dark gtk=adw-gtk3-dark ;; light) mode=Light gtk=adw-gtk3 ;; *) echo "usage: $0 dark|light|--remove" >&2; exit 2 ;; esac
mkdir -p "$state" "$data"
built=$(mktemp -d "$data/.vitro.XXXXXX"); trap 'rm -rf "$built"' EXIT # moving is one step only inside one file system

now=$(get plasmarc Theme name)
PYTHONDONTWRITEBYTECODE=1 python3 "$here/plasma/theme.py" "$built/plasma"
if place "$built/plasma" "$data/plasma/desktoptheme/vitro"; then
    rm -f "${XDG_CACHE_HOME:-$HOME/.cache}"/plasma_theme_vitro*
    # Plasma and the dock read new files only when the theme changes: leave it for a moment
    if [[ $now == vitro ]]; then plasma_theme default; sleep 1; fi
fi
# the title bars are drawn for one scale on X11: run this again after changing it
dpi=; [[ ${XDG_SESSION_TYPE:-} != x11 ]] || dpi=$(xrdb -query 2> /dev/null | awk '$1 == "Xft.dpi:" { print $2 }') || dpi=
PYTHONDONTWRITEBYTECODE=1 python3 "$here/plasma/decoration.py" "$built" "$(awk -v dpi="${dpi:-96}" 'BEGIN { print dpi / 96 }')"
bars=
for name in Vitro{Dark,Light}; do if place "$built/$name" "$data/aurorae/themes/$name"; then bars=new; fi; done
[[ -f $state/plasma ]] || echo "${now:-default}" > "$state/plasma"
plasma_theme vitro

swap deco-library kwinrc $deco library org.kde.kwin.aurorae.v2
keep deco-theme kwinrc $deco theme
# KWin keeps the sizes of the theme in use, even if its files changed: leave it for a moment
if [[ $bars && $(get kwinrc $deco theme) == "__aurorae__svg__Vitro$mode" ]]; then
    [[ $mode == Dark ]] && other=Light || other=Dark
    kwriteconfig6 --file kwinrc --group $deco --key theme "__aurorae__svg__Vitro$other"
    bus org.kde.KWin /KWin reconfigure; sleep 1
fi
swap deco-theme kwinrc $deco theme "__aurorae__svg__Vitro$mode"
swap deco-left kwinrc $deco ButtonsOnLeft XIA
swap deco-size kwinrc $deco BorderSize None
swap deco-auto kwinrc $deco BorderSizeAuto false
# an empty list, not a missing key: that would bring the default buttons back
keep deco-right kwinrc $deco ButtonsOnRight
kwriteconfig6 --file kwinrc --group $deco --key ButtonsOnRight ''
bus org.kde.KWin /KWin reconfigure

for v in 3 4; do
    install -Dm644 "$here/gtk/vitro.css" "$config/gtk-$v.0/vitro.css"
    css=$config/gtk-$v.0/gtk.css
    [[ -s $css && $(tail -c1 "$css") ]] && echo >> "$css"
    # imports only count before any other rule
    grep -qs "^@import 'vitro.css';" "$css" || { [[ -f $css ]] || echo "@import 'colors.css';" > "$css"; sed -i "0,/^@import 'colors.css';/s//&\n@import 'vitro.css';/" "$css"; }
done
if [[ -d /usr/share/themes/$gtk || -d $data/themes/$gtk || -d $HOME/.themes/$gtk ]]; then
    [[ -f $state/gtk3 ]] || bus org.kde.GtkConfig /GtkConfig gtkTheme > "$state/gtk3"
    bus org.kde.GtkConfig /GtkConfig setGtkTheme "$gtk"
else
    echo "GTK 3 apps keep their theme: install adw-gtk3 to match them too"
fi

install -Dm644 -t "$data/konsole" "$here"/konsole/Vitro{Dark,Light}.colorscheme
profile=$data/konsole/$(get konsolerc 'Desktop Entry' DefaultProfile)
if [[ -f $profile ]]; then
    konsole=Vitro$mode
    # vitro-themes has glass versions: stay on glass when the other one is there
    if [[ $(get "$profile" Appearance ColorScheme) == Vitro*Glass && -f $data/konsole/${konsole}Glass.colorscheme ]]; then konsole+=Glass; fi
    swap konsole "$profile" Appearance ColorScheme "$konsole"
    echo "$konsole" > "$state/konsole-set" # so --remove can tell a scheme picked by hand
else echo "Konsole has no profile of its own: pick Vitro $mode in its appearance settings"; fi
