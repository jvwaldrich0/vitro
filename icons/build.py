#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Build the Vitro icon theme on top of Glyph.

Made to sit next to the Dynamic Island: solid one-color glyphs, without outlines,
frames or second tones, and flat folders and file types with the same symbols and the
island's system colors. Everything else (apps, logos) is inherited from the base theme.

usage: build.py <base theme dir> <output dir>
"""
import hashlib, json, os, re, sys
from pathlib import Path

from glyphs import OWN, SAME, SYMBOLIC_ONLY

base, out = Path(sys.argv[1]), Path(sys.argv[2])
symbols = json.loads((Path(__file__).parent / 'symbols.json').read_text())
STYLE = '<style id="current-color-scheme" type="text/css">.ColorScheme-Text { color:#dfe0e1; }</style>'


def glyph(name):
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" viewBox="0 0 24 24">'
            f'<defs>{STYLE}</defs><g class="ColorScheme-Text">{symbols[name]}</g></svg>')


def emblem(name, color, x, y, size):
    return f'<g transform="translate({x} {y}) scale({size / 24})">{symbols[name].replace("currentColor", color)}</g>'


# --- folders: the shape of macOS, flat and in the island's blue ---------------
def folder(symbol=None, opened=False):
    top = 26 if opened else 21
    mark = emblem(symbol, '#fff', 21, top + 5, 22) if symbol else ''
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64"><defs>
<linearGradient id="f" x1="0" x2="0" y1="{top}" y2="54" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#45a5ff"/><stop offset="1" stop-color="#0a84ff"/></linearGradient></defs>
<path d="M8 10h16.500a4 4 0 0 1 2.700 1l4.600 4H56a4 4 0 0 1 4 4v31a4 4 0 0 1-4 4H8a4 4 0 0 1-4-4V14a4 4 0 0 1 4-4z" fill="#0660c4"/>
<path d="M4 {top + 4}a4 4 0 0 1 4-4h48a4 4 0 0 1 4 4V50a4 4 0 0 1-4 4H8a4 4 0 0 1-4-4z" fill="url(#f)"/>
{mark}</svg>'''


FOLDERS = {
    'folder': None, 'inode-directory': None, 'folder-open': None, 'user-home': 'home', 'folder-home': 'home', 'user-desktop': 'desktop-windows',
    'folder-desktop': 'desktop-windows', 'folder-documents': 'description', 'folder-text': 'description', 'folder-download': 'download',
    'folder-music': 'music-note', 'folder-sound': 'music-note', 'folder-pictures': 'image', 'folder-images': 'image', 'folder-image': 'image',
    'folder-photos': 'image', 'folder-videos': 'movie', 'folder-video': 'movie', 'folder-publicshare': 'group', 'folder-templates': 'note-add',
    'folder-bookmark': 'bookmark', 'folder-favorites': 'star', 'folder-cloud': 'cloud', 'folder-network': 'public', 'folder-remote': 'dns',
    'folder-recent': 'history', 'folder-games': 'sports-esports', 'folder-development': 'code', 'folder-code': 'code', 'folder-projects': 'code',
    'folder-script': 'code', 'folder-html': 'code', 'folder-locked': 'lock', 'folder-encrypted': 'lock', 'folder-mail': 'mail', 'folder-print': 'print',
    'folder-tar': 'archive', 'folder-temp': 'history', 'folder-root': 'shield', 'folder-important': 'warning', 'folder-backup': 'history',
}

# --- file types: one flat system color each -----------------------------------
# each one replaces every name that has the same picture in the base theme
PAPER = '#f2f2f7'
TYPES = {
    'application-pdf': ('#ff453a', 'picture-as-pdf'), 'text-plain': (PAPER, 'article'), 'text-markdown': (PAPER, 'tag'), 'font-x-generic': (PAPER, 'title'),
    'text-html': ('#ff9f0a', 'html'), 'application-xml': ('#636366', 'code'), 'application-json': ('#636366', 'data-object'), 'text-x-script': ('#636366', 'code'),
    'application-zip': ('#ffb340', 'folder-zip'), 'application-x-tar': ('#ffb340', 'folder-zip'), 'application-x-rar': ('#ffb340', 'folder-zip'),
    'package-x-generic': ('#ffb340', 'deployed-code'), 'image-png': ('#bf5af2', 'image'), 'image-svg+xml': ('#bf5af2', 'brush'), 'video-mp4': ('#5e5ce6', 'play-arrow'),
    'audio-mpeg': ('#ff375f', 'music-note'), 'x-office-document': ('#0a84ff', 'article'), 'x-office-spreadsheet': ('#30b454', 'table-chart'),
    'x-office-presentation': ('#ff6b2c', 'slideshow'), 'application-x-iso': ('#8e8e93', 'album'), 'application-sql': ('#1fa7b8', 'database'),
}


def sheet(color, symbol):
    paper = color == PAPER
    ink, fold, shade = ('#48484a', '#000', '.2') if paper else ('#fff', '#fff', '.4')
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64" viewBox="0 0 64 64">
<path d="M15 4h24l15 15v37a4 4 0 0 1-4 4H15a4 4 0 0 1-4-4V8a4 4 0 0 1 4-4z" fill="{color}"/>
<path d="M39 4l15 15H41a2 2 0 0 1-2-2z" fill="{fold}" opacity="{shade}"/>
{emblem(symbol, ink, 18.5, 25, 28)}</svg>'''


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)


def keep_specific():
    """Link the base icons that this theme would hide.

    KDE shortens a name inside a theme (text-x-python, text-x, text) before asking the
    inherited one, and prefers a small glyph here over a large picture there.
    """
    index = (base / 'index.theme').read_text()
    pictures = {p.stem for kind in ('folders', 'types') for p in (out / kind).glob('*.svg')}
    names = pictures | {p.stem for p in out.glob('glyph/*/*.svg')}
    sections = []
    for section, body in re.findall(r'^\[([^\]\n]+/[^\]\n]+)\]\n(.*?)(?=^\[|\Z)', index, re.S | re.M):
        if section.startswith('glyph/') or '@' in section or not (base / section).is_dir():
            continue
        for path in (base / section).iterdir():
            parts = path.stem.split('-')
            hidden = any('-'.join(parts[:i]) in names for i in range(1, len(parts)))
            large = section.startswith('scalable/') and path.stem in names - pictures
            if not (large or (hidden and path.stem not in names)):
                continue
            link = out / 'kept' / section / path.name
            link.parent.mkdir(parents=True, exist_ok=True)
            link.symlink_to(Path(os.path.relpath(base, base.parent / 'x' / 'kept' / section)) / section / path.name)
        if (out / 'kept' / section).is_dir():
            sections.append((f'kept/{section}', body.strip()))
    return sections


def main():
    kinds = ['tray', 'small', 'places', 'devices', 'actions', 'status']
    sources = [p for kind in kinds for p in sorted((base / 'glyph' / kind).glob('*.svg'))]
    # names with the same picture in the base theme get the same symbol
    picture = lambda p: re.sub(r'<defs>.*?</defs>', '', p.read_text(), flags=re.S)
    pictures = {p: picture(p) for p in sources}
    chosen = {pictures[p]: SAME[p.stem] for p in sources if p.stem in SAME}
    for path, drawing in pictures.items():
        # battery and Wi-Fi levels are already solid in the base theme
        write(out / 'glyph' / path.parent.name / path.name, glyph(chosen[drawing]) if drawing in chosen else path.read_text())
    for kind, names in OWN.items():
        for name, symbol in names.items():
            for full in ([] if name in SYMBOLIC_ONLY else [name]) + [f'{name}-symbolic']:
                for old in out.glob(f'glyph/*/{full}.svg'):
                    old.unlink()
                write(out / 'glyph' / kind / f'{full}.svg', glyph(symbol))

    for name, symbol in FOLDERS.items():
        write(out / 'folders' / f'{name}.svg', folder(symbol, name == 'folder-open'))
    # other names of the same folders, and plain folders for the ones without an emblem
    for path in sorted((base / 'scalable/places').glob('folder*.svg')):
        target = out / 'folders' / path.name
        if target.exists() or re.search(r'color|black|blue|brown|cyan|green|grey|magenta|orange|red|violet|yellow', path.stem):
            continue
        near = max((n for n in FOLDERS if path.stem.replace('_', '-').startswith(n)), key=len, default='folder')
        write(target, (out / 'folders' / f'{near}.svg').read_text())
    for name in ('folder', 'folder-open', 'inode-directory'):
        # plain folders keep their colors in small sizes
        write(out / 'folders-small' / f'{name}.svg', (out / 'folders' / f'{name}.svg').read_text())

    digest = lambda p: hashlib.md5(p.read_bytes()).hexdigest()
    same = {}
    for path in (base / 'scalable/mimetypes').glob('*.svg'):
        same.setdefault(digest(path), []).append(path.name)
    for name, spec in TYPES.items():
        for alias in same[digest(base / 'scalable/mimetypes' / f'{name}.svg')]:
            write(out / 'types' / alias, sheet(*spec))

    # KDE looks for the exact size first: list the same vectors once per size
    sections = []
    for scale in (1, 2):
        suffix = '' if scale == 1 else '@2x'
        for size in (16, 22, 24, 32):
            link = out / f'{size}{suffix}'
            link.symlink_to('.')
            for kind in ['folders-small'] + [f'glyph/{k}' for k in kinds]:
                # from 32 px on places and devices are the colorful ones
                if size == 32 and kind.split('/')[-1] in ('folders-small', 'places', 'devices'):
                    continue
                context = {'folders-small': 'Places', 'places': 'Places', 'devices': 'Devices', 'actions': 'Actions'}.get(kind.split('/')[-1], 'Status')
                sections.append((f'{link.name}/{kind}', f'Size={size}\nScale={scale}\nContext={context}\nType=Fixed'))
        big = out / f'scalable{suffix}'
        big.symlink_to('.')
        for kind, context, low in (('folders', 'Places', 32), ('types', 'MimeTypes', 16)):
            sections.append((f'{big.name}/{kind}', f'Size=64\nScale={scale}\nMinSize={low}\nMaxSize=512\nContext={context}\nType=Scalable'))
    sections += keep_specific()
    head = (f'[Icon Theme]\nName=Vitro\nComment=Solid icons over {base.name}\nInherits={base.name},hicolor\nExample=folder\n'
            f'FollowsColorScheme=true\nDirectories={",".join(name for name, _ in sections)}\n')
    write(out / 'index.theme', head + ''.join(f'\n[{name}]\n{body}\n' for name, body in sections))
    write(out / 'NOTICE.txt', 'Symbols: Material Symbols by Google, Apache-2.0.\nBattery and Wi-Fi levels: from the base theme (see its NOTICE).\nFolders and file types: Vitro, GPL-3.0-or-later.\n')
    print(sum(1 for _ in out.glob('glyph/*/*.svg')), 'glyphs from', len(symbols), 'symbols')


main()
