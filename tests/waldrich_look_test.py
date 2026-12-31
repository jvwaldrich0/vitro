#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""waldrich-look in a throwaway home: real KConfig tools, stand-ins for Plasma and D-Bus."""
import importlib.util, json, os, subprocess, tempfile, unittest
from importlib.machinery import SourceFileLoader
from pathlib import Path

LOOK = Path(__file__).resolve().parent.parent / "waldrich-look"
loader = SourceFileLoader("waldrich_look", str(LOOK))
look = importlib.util.module_from_spec(importlib.util.spec_from_loader("waldrich_look", loader))
loader.exec_module(look)

# like the real one: does nothing for the scheme in use, and dulls the selection with an AccentColor
COLORSCHEME = f"""#!/usr/bin/env python3
import importlib.util, os, sys
from importlib.machinery import SourceFileLoader
loader = SourceFileLoader("look", {str(LOOK)!r})
look = importlib.util.module_from_spec(importlib.util.spec_from_loader("look", loader))
loader.exec_module(look)
path = look.CONFIG / "kdeglobals"
used = look.ini(path)
name = sys.argv[1]
if used.get("General", {{}}).get("ColorScheme") == name:
    sys.exit()
new = look.ini(look.scheme_file(name))
if not new:
    sys.exit("no such scheme")
for group in [g for g in used if g.startswith("Colors:")]:
    del used[group]
for group, keys in new.items():
    used.setdefault(group, {{}}).update({{k: v for k, v in keys.items() if look.is_color(group, k)}})
used["General"]["ColorScheme"] = name
if "AccentColor" in used["General"]:
    used["Colors:Selection"]["BackgroundNormal"] = "1,2,3"
path.write_text("".join(f"[{{g}}]\\n" + "".join(f"{{k}}={{v}}\\n" for k, v in keys.items()) + "\\n" for g, keys in used.items()))
"""
STAND_INS = {
    "plasma-apply-colorscheme": COLORSCHEME,
    "plasma-apply-desktoptheme": '#!/bin/sh\nkwriteconfig6 --file plasmarc --group Theme --key name "$1"\n',
    "dbus-send": """#!/bin/sh
echo "$@" >> "$HOME/signals"
case $* in *PlasmaShell.color) [ -f "$HOME/color" ] && echo "   uint32 $((0xff$(cat "$HOME/color")))" ;; esac
""",
    "systemctl": """#!/bin/sh
echo "$@" >> "$HOME/systemctl"
units=$XDG_CONFIG_HOME/systemd/user
case $2 in
    link) mkdir -p "$units"; ln -s "$3" "$units" ;;
    enable) ln -s "$4" "$units" ;;
    disable) rm "$units/$3" "$units/$4" ;;
esac
""",
    "qdbus6": "#!/bin/sh\n",
}
FONT = "Inter,11,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"
START = f"""[Colors:Selection]
BackgroundNormal=9,9,9

[Colors:Window]
BackgroundNormal=239,240,241

[General]
AccentColor=170,0,255
ColorScheme=Mine
font={FONT}

[KDE]
widgetStyle=Breeze
"""


class Test(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        for name in ("home", "config", "data/color-schemes", "bin", "run"):
            (self.root / name).mkdir(parents=True)
        for name, text in STAND_INS.items():
            (self.root / "bin" / name).write_text(text)
            (self.root / "bin" / name).chmod(0o755)
        self.config = self.root / "config"
        self.globals = self.config / "kdeglobals"
        self.globals.write_text(START)
        for name in ("Mine", "BreezeDark", "BreezeLight"):
            (self.root / f"data/color-schemes/{name}.colors").write_text("[Colors:Selection]\nBackgroundNormal=9,9,9\n[Colors:Window]\nBackgroundNormal=239,240,241\n[General]\nName=x\n")
        # a bus address that leads nowhere: no signal may reach the real session
        self.env = {"PATH": f"{self.root}/bin:/usr/bin:/bin", "HOME": f"{self.root}/home", "XDG_CONFIG_HOME": str(self.config),
                    "XDG_DATA_HOME": f"{self.root}/data", "XDG_STATE_HOME": f"{self.root}/state", "XDG_CACHE_HOME": f"{self.root}/cache",
                    "XDG_RUNTIME_DIR": f"{self.root}/run", "XDG_CONFIG_DIRS": f"{self.root}/system", "LANG": "C.UTF-8",
                    "DBUS_SESSION_BUS_ADDRESS": f"unix:path={self.root}/no-bus", "QT_QPA_PLATFORM": "offscreen", "PYTHONDONTWRITEBYTECODE": "1"}

    def look(self, *args, code=0):
        done = subprocess.run([str(LOOK), *args], env=self.env, capture_output=True, text=True)
        self.assertEqual(done.returncode, code, done.stdout + done.stderr)
        return done.stdout + done.stderr

    def read(self, group, key, file="kdeglobals"):
        return look.ini(self.config / file).get(group, {}).get(key)

    def write(self, group, key, value, file="kdeglobals"):
        subprocess.run(["kwriteconfig6", "--file", file, "--group", group, "--key", key, value], env=self.env, check=True)

    def files(self):
        return {str(p.relative_to(self.root)): p.read_bytes() for p in self.root.rglob("*") if p.is_file()}

    def definition(self):
        return json.loads((self.config / "waldrich/appearance.json").read_text())

    def test_nothing_is_written_before_first_use(self):
        before = self.files()
        self.assertIn("not applied", self.look("show"))
        self.assertFalse(json.loads(self.look("show", "--json"))["applied"])
        self.look("theme", "list")
        self.look("undo")
        self.look("set", "nonsense=1", code=1)
        self.assertIn("scheme VitroDark-Claude", self.look("set", "--dry-run", "mode=dark", "accent=Claude", "textSize=120"))
        self.look("apply", "--dry-run")
        after = self.files()
        self.assertEqual(before, after)

    def test_bad_values_are_refused(self):
        for bad in ("mode=blue", "accent=Pink", "accent=#12", "wallpaperColor=#112233", "textSize=20", "textSize=big", "interfaceSize=999", "highContrast=maybe", "version=1", "mode"):
            self.assertIn("waldrich-look:", self.look("set", bad, code=1), bad)
        self.assertFalse((self.config / "waldrich").exists())
        self.look("set", "accent=claude", "textSize=110%")
        self.assertEqual((self.definition()["accent"], self.definition()["textSize"]), ("Claude", 110))
        path = self.config / "waldrich/appearance.json"
        settings = self.globals.read_bytes()
        for text in ("{", "[]", '{"version": 2}', '{"textSize": true}', '{"wallpaperColor": "red"}', '{"mode": ["dark"]}'):
            path.write_text(text)
            self.assertIn("appearance.json", self.look("apply", code=1), text)
            self.assertEqual(path.read_text(), text)
        self.assertEqual(self.globals.read_bytes(), settings)

    def test_unknown_keys_are_kept(self):
        path = self.config / "waldrich/appearance.json"
        path.parent.mkdir()
        path.write_text('{"version": 1, "future": {"a": 1}}')
        self.look("set", "accent=Green")
        self.assertEqual(self.definition()["future"], {"a": 1})

    def test_apply_and_undo_round_trip(self):
        self.look("set", "mode=dark", "accent=Claude", "textSize=120", "interfaceSize=125", "reducedMotion=on", "highContrast=on")
        self.look("set", "highContrast=off", "accent=Blue", "mode=light")
        self.look("set", "accent=Claude", "mode=dark")
        self.assertEqual(self.read("General", "ColorScheme"), "VitroDark-Claude")
        self.assertIsNone(self.read("General", "AccentColor"))
        self.assertEqual(self.read("Colors:Selection", "BackgroundNormal"), "217,119,87")
        self.assertEqual(self.read("KDE", "AnimationDurationFactor"), "0")
        self.assertEqual(self.read("Style", "AnimationsEnabled", "vitrorc"), "false")
        self.assertEqual(self.read("Common", "ButtonHeight", "vitrorc"), "11")
        self.assertEqual(self.read("org.kde.kdecoration2", "theme", "kwinrc"), "__aurorae__svg__VitroDark")
        signals = (self.root / "home/signals").read_text()
        for name in ("org.kde.Vitro.Style.reparseConfiguration", "refreshFonts", "notifyChange int32:1"):
            self.assertIn(name, signals)
        self.look("undo")
        after, start = look.ini(self.globals), self.root / "start"
        start.write_text(START)
        # Plasma tints the selection for the accent that came back; the saved colors win
        self.assertEqual({g: k for g, k in after.items() if k}, look.ini(start))
        self.assertFalse(any(look.ini(self.config / "vitrorc").values()))
        self.assertFalse(any(look.ini(self.config / "kwinrc").values()))
        self.assertFalse((self.config / "waldrich/appearance.json").exists())
        self.assertEqual([p.name for p in (self.root / "data/color-schemes").glob("Vitro*-*")], [])
        self.assertIn("Nothing to undo", self.look("undo"))

    def test_switches_off_give_back_what_was_there(self):
        self.write("KDE", "AnimationDurationFactor", "0.5")
        self.look("set", "reducedMotion=true")
        self.assertEqual(self.read("KDE", "AnimationDurationFactor"), "0")
        self.look("set", "reducedMotion=false")
        self.assertEqual(self.read("KDE", "AnimationDurationFactor"), "0.5")
        self.assertIsNone(self.read("Style", "AnimationsEnabled", "vitrorc"))

    def test_motion_already_reduced(self):
        self.write("KDE", "AnimationDurationFactor", "0")
        self.look("apply")
        self.assertTrue(self.definition()["reducedMotion"])
        self.look("set", "reducedMotion=false")
        self.assertEqual(self.read("KDE", "AnimationDurationFactor"), "1")
        self.look("undo")
        self.assertEqual(self.read("KDE", "AnimationDurationFactor"), "0")

    def test_undo_leaves_changes_made_by_hand(self):
        self.look("set", "mode=dark", "accent=Purple", "textSize=130", "reducedMotion=on")
        self.write("General", "font", "Other,20,-1,5,400,0,0,0,0,0,0,0,0,0,0,1")
        self.write("KDE", "AnimationDurationFactor", "0.25")
        self.write("General", "ColorScheme", "BreezeDark")
        self.write("org.kde.kdecoration2", "theme", "Other", "kwinrc")
        self.look("undo")
        self.assertTrue(self.read("General", "font").startswith("Other,20,"))
        self.assertEqual(self.read("KDE", "AnimationDurationFactor"), "0.25")
        self.assertEqual(self.read("General", "ColorScheme"), "BreezeDark")
        self.assertEqual(self.read("org.kde.kdecoration2", "theme", "kwinrc"), "Other")
        self.assertIsNone(self.read("General", "fixed"))

    def konsole(self, scheme=None):
        profile = self.root / "data/konsole/me.profile"
        if scheme:
            profile.parent.mkdir(exist_ok=True)
            profile.write_text(f"[Appearance]\nColorScheme={scheme}\n")
            self.write("Desktop Entry", "DefaultProfile", "me.profile", "konsolerc")
        return look.ini(profile)["Appearance"]["ColorScheme"]

    def test_konsole_keeps_its_glass(self):
        self.konsole("VitroDarkGlass")
        for mode in ("Dark", "Light"):
            (self.root / f"data/konsole/Vitro{mode}Glass.colorscheme").touch()
        self.look("set", "mode=dark")
        self.assertEqual(self.konsole(), "VitroDarkGlass")
        self.look("set", "mode=light")
        self.assertEqual(self.konsole(), "VitroLightGlass")
        self.look("undo")
        self.assertEqual(self.konsole(), "VitroDarkGlass")
        # without the light glass, the plain scheme
        (self.root / "data/konsole/VitroLightGlass.colorscheme").unlink()
        self.look("set", "mode=light")
        self.assertEqual(self.konsole(), "VitroLight")
        self.look("undo")
        self.assertEqual(self.konsole(), "VitroDarkGlass")

    def test_undo_leaves_a_konsole_scheme_picked_by_hand(self):
        self.konsole("Mine")
        self.look("set", "mode=light")
        self.assertEqual(self.konsole(), "VitroLight")
        self.konsole("VitroDarkGlass")
        self.look("undo")
        self.assertEqual(self.konsole(), "VitroDarkGlass")

    def test_theme_files_in_use_are_left_alone(self):
        themes = [self.root / "data" / name for name in ("plasma/desktoptheme/vitro", "aurorae/themes/VitroDark", "aurorae/themes/VitroLight")]
        def inodes():
            return {str(p): p.stat().st_ino for theme in themes for p in theme.rglob("*") if p.is_file()}
        self.look("set", "mode=dark")
        cache = self.root / "cache/plasma_theme_vitro.kcache"
        cache.parent.mkdir(exist_ok=True)
        cache.touch()
        before = inodes()
        self.look("set", "mode=light")
        self.assertEqual(inodes(), before)
        self.assertTrue(cache.exists())
        # after an update: only what differs is replaced, and what is no longer part of the theme goes
        old, gone = themes[0] / "widgets/button.svg", themes[0] / "widgets/gone.svg"
        wanted = old.read_text()
        old.write_text("old")
        gone.touch()
        self.look("apply")
        self.assertEqual(old.read_text(), wanted)
        self.assertEqual({p for p, inode in inodes().items() if before.get(p) != inode}, {str(old)})
        self.assertFalse(gone.exists() or cache.exists())
        self.assertEqual(self.read("Theme", "name", "plasmarc"), "vitro")
        # another scale on X11: other title bars, the same Plasma theme
        (self.root / "bin/xrdb").write_text("#!/bin/sh\necho Xft.dpi: 192\n")
        (self.root / "bin/xrdb").chmod(0o755)
        self.env["XDG_SESSION_TYPE"] = "x11"
        before = inodes()
        self.look("apply")
        changed = {p for p, inode in inodes().items() if before[p] != inode}
        self.assertTrue(changed)
        self.assertFalse([p for p in changed if "aurorae" not in p])
        self.assertEqual(list((self.root / "data").glob(".vitro*")), [])

    def test_undo_restores_a_system_default(self):
        (self.root / "system").mkdir()
        (self.root / "system/kdeglobals").write_text("[General]\nfixed=Mono,9\n")
        self.look("set", "textSize=200")
        self.assertEqual(self.read("General", "fixed"), "Mono,18")
        self.look("undo")
        self.assertEqual(self.read("General", "fixed"), "Mono,9")

    def test_fonts_do_not_drift(self):
        for size in (115, 90, 133, 87, 200, 110):
            self.look("set", f"textSize={size}")
        self.assertEqual(self.read("General", "font"), FONT.replace(",11,", ",12.1,"))
        self.assertTrue(self.read("General", "smallestReadableFont").startswith("Noto Sans,8.8,"))
        self.look("set", "textSize=100")
        self.assertEqual(self.read("General", "font"), FONT)
        self.assertIsNone(self.read("General", "fixed"))
        # a font picked by hand is the new starting point, at the size it has on screen
        self.look("set", "textSize=120")
        self.write("General", "font", FONT.replace("Inter,11", "Other,18"))
        self.look("set", "accent=Green")
        self.assertTrue(self.read("General", "font").startswith("Other,18,"))
        self.look("set", "textSize=140")
        self.assertTrue(self.read("General", "font").startswith("Other,21,"))
        self.assertEqual(look.scale_font("Pixel,-1,20,5", 1.5), "Pixel,-1,30,5")

    def test_themes(self):
        self.look("set", "mode=dark", "accent=#AA5500", "textSize=110")
        self.look("theme", "save", "My look")
        self.look("theme", "save", "My look", code=1)
        self.look("set", "mode=light", "accent=Blue", "textSize=100")
        self.look("theme", "use", "My look")
        self.assertEqual(self.read("General", "ColorScheme"), "VitroDark-aa5500")
        self.assertEqual(self.definition()["textSize"], 110)
        self.assertEqual(self.look("theme", "list"), "My look\n")
        self.look("theme", "delete", "My look")
        self.assertEqual(self.look("theme", "list"), "")
        for args in (("use", "My look"), ("delete", "My look"), ("save", "../x"), ("save", ".x")):
            self.look("theme", *args, code=1)

    def test_text_on_a_color_picked_by_hand(self):
        def scheme(mode, accent, high=False):
            return look.scheme({"mode": mode, "accent": accent, "highContrast": high})
        for name, modes in look.ACCENTS.items():
            for mode, (color, _, _) in modes.items():
                for high in (False, True):
                    self.assertEqual(scheme(mode, color, high), scheme(mode, name, high), (name, mode, high))
        # another mode's Blue is still a color of its own, with white; below 3:1 the text is dark
        for mode, accent, text in (("light", "#0a84ff", "#ffffff"), ("dark", "#949494", "#ffffff"), ("dark", "#959595", "#1d1d1f"), ("dark", "#ffcc00", "#1d1d1f")):
            name, groups = scheme(mode, accent)
            self.assertIn(accent[1:], name)
            self.assertEqual(look.from_kde(groups["Colors:Selection"]["ForegroundNormal"]), text, (mode, accent))
        self.look("set", "mode=dark", "accent=#0A84FF")
        self.assertEqual(json.loads(self.look("show", "--json"))["colors"], {"accent": "#0a84ff", "onAccent": "#ffffff", "link": "#5aa9ff"})
        self.assertEqual(self.definition()["accent"], "#0a84ff")

    def test_accent_from_the_wallpaper(self):
        def wallpaper(color):
            (self.root / "home/color").write_text(color)
        def colors():
            return json.loads(self.look("show", "--json"))["colors"]
        units = self.config / "systemd/user"
        # off: Plasma is not asked and nothing is watched
        self.look("set", "mode=dark", "accent=Claude")
        self.look("wallpaper")
        self.assertEqual([p.name for p in (self.root / "home").iterdir()], [])
        # Plasma does not answer: Blue
        self.look("set", "accent=wallpaper")
        self.assertEqual(colors()["accent"], "#0a84ff")
        self.assertEqual(sorted(p.name for p in units.iterdir()), ["waldrich-look-wallpaper.path", "waldrich-look-wallpaper.service"])
        for unit in units.iterdir():
            self.assertTrue(unit.resolve().is_file(), unit)
        wallpaper("db6e46")
        self.look("wallpaper")
        orange = colors()["accent"]
        self.assertEqual(self.read("Colors:Selection", "BackgroundNormal"), look.to_kde(orange))
        self.assertEqual(self.definition()["accent"], "wallpaper")
        self.look("theme", "save", "Picture")
        self.assertNotIn("wallpaperColor", json.loads((self.config / "waldrich/themes/Picture.json").read_text()))
        # the same picture again: nothing is written
        before = self.files()
        self.look("wallpaper")
        after = self.files()
        self.assertEqual({p for p in after if before.get(p) != after[p]}, {"home/signals"})
        # a mode change keeps the color, seen in the new mode, without asking
        signals = (self.root / "home/signals").read_text().count("PlasmaShell.color")
        self.look("set", "mode=light")
        self.assertEqual((self.root / "home/signals").read_text().count("PlasmaShell.color"), signals)
        # Plasma gone for a moment: the color stays
        (self.root / "home/color").unlink()
        self.look("wallpaper")
        self.assertEqual(self.definition()["wallpaperColor"], "#db6e46")
        wallpaper("919191")
        self.look("wallpaper")
        self.assertEqual(self.read("General", "ColorScheme"), "VitroLight")
        self.look("set", "accent=Green")
        self.assertNotIn("wallpaperColor", self.definition())
        self.assertEqual(list(units.iterdir()), [])
        # a theme brings the option, not the color it had
        wallpaper("36afa0")
        self.look("theme", "use", "Picture")
        self.assertEqual(self.definition()["wallpaperColor"], "#36afa0")
        self.look("undo")
        self.assertEqual(list(units.iterdir()), [])
        self.assertEqual(self.read("General", "ColorScheme"), "Mine")

    def test_a_color_from_the_wallpaper_is_seen_well(self):
        for mode, grounds in (("dark", ("#1e1e21", "#161618")), ("light", ("#ececef", "#ffffff"))):
            for color in ("#000000", "#ffffff", "#808080", "#8792c3", "#201008", "#fff4c0", "#ffff00", "#0000ff", "#102060", "#36afa0"):
                accent = look.vivid(color, mode, grounds)
                accent = look.ACCENTS[accent][mode][0] if accent in look.ACCENTS else accent
                for ground in grounds:
                    self.assertGreaterEqual(look.contrast(accent, ground), 3, (mode, color, accent))
                self.assertGreaterEqual(max(look.rgb(accent)) - min(look.rgb(accent)), 90, (mode, color, accent))

    def test_contrast(self):
        color = look.from_kde
        for mode in ("dark", "light"):
            for accent in (*look.ACCENTS, "#000000", "#ffffff", "#ffff00", "#808080", "#0000ff", "#0a84ff", "#ff453a"):
                for high in (False, True):
                    groups = look.scheme({"mode": mode, "accent": accent, "highContrast": high})[1]
                    for name in [g for g in groups if g.startswith("Colors:")]:
                        group = groups[name]
                        texts = [k for k in group if k.startswith("Foreground")] if high else ["ForegroundNormal"]
                        # white on an accent may stay below 4.5, as on macOS
                        least = 7 if high else 3 if name == "Colors:Selection" else 4.5
                        for ground in ("BackgroundNormal", "BackgroundAlternate"):
                            for text in texts:
                                self.assertGreaterEqual(look.contrast(color(group[text]), color(group[ground])), least, (mode, accent, name, text))
                            if name != "Colors:Selection" and groups["General"]["ColorScheme"] != "VitroLight":  # used as it comes
                                self.assertGreaterEqual(look.contrast(color(group["ForegroundLink"]), color(group[ground])), 7 if high else 4.5, (mode, accent, name))
                            if high:
                                self.assertGreaterEqual(look.contrast(color(group["DecorationFocus"]), color(group[ground])), 4.5, (mode, accent, name))
                        if high and name != "Colors:Selection":  # the style draws borders this strong
                            border = look.mix(color(group["ForegroundNormal"]), color(group["BackgroundNormal"]), float(groups["KDE"]["frameContrast"]))
                            self.assertGreaterEqual(look.contrast(border, color(group["BackgroundNormal"])), 3, (mode, name))


if __name__ == "__main__":
    unittest.main()
