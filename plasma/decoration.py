#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write the title bar for windows that don't have the unified one, as Aurorae themes.

Same buttons, height and corners as the style draws (see vitrounifiedwindow.cpp). The bar
follows the color scheme; Aurorae can't do that for the title text, hence two themes.

On X11 Aurorae enlarges the sizes in the rc file with the font DPI, but draws the frame at
the size it has in the SVG. So the frame is written at that scale, and the rc file is not.

usage: decoration.py <aurorae themes dir> [scale]
"""
import json, sys
from pathlib import Path

from svg import Svg, paint

SHADOW, EDGE, TITLE = 32, 7, 20                 # 32 stays whole at 125%, 150% and 175%
SCALE = float(sys.argv[2]) if len(sys.argv) > 2 else 1
scaled = lambda size: int(size * SCALE + 0.5)
PAD, R = scaled(SHADOW), scaled(12)             # shadow, corner radius
BAR = 2 * scaled(EDGE) + scaled(TITLE)          # height; Aurorae rounds each part on its own
C = 16                                          # stretched middle
SIDE = PAD + R
BUTTON, GAP, LEFT = 13, 8, 18
COLORS = {'close': '#ff5f57', 'minimize': '#febc2e', 'maximize': '#28c840', 'restore': '#28c840'}
CROSS = 'M-2.6-2.6L2.6 2.6M2.6-2.6L-2.6 2.6'
MARKS = {'close': CROSS, 'minimize': 'M-3.2 0H3.2', 'maximize': 'M-3.2 0H3.2M0-3.2V3.2', 'restore': 'M-3.2 0H3.2'}


def bar(s, prefix, strength):
    line, fill = ('Text', 0.16), ('Background', 1)
    fade = [(t / 8, strength * (1 - t / 8) ** 2) for t in range(9)]
    stops = lambda start: ''.join(f'<stop offset="{start + (1 - start) * t:.4f}" stop-color="#000" stop-opacity="{a:.4f}"/>' for t, a in fade)
    g = prefix.strip('-')
    s.defs.append(f'<radialGradient id="{g}r" gradientUnits="userSpaceOnUse" cx="{SIDE}" cy="{SIDE}" fx="{SIDE}" fy="{SIDE}" r="{SIDE}">{stops(R / SIDE)}</radialGradient>'
                  f'<radialGradient id="{g}q" gradientUnits="userSpaceOnUse" cx="{PAD}" cy="{R}" fx="{PAD}" fy="{R}" r="{PAD}">{stops(0)}</radialGradient>'
                  f'<linearGradient id="{g}h" gradientUnits="userSpaceOnUse" x1="{PAD}" x2="0" y1="0" y2="0">{stops(0)}</linearGradient>'
                  f'<linearGradient id="{g}t" gradientUnits="userSpaceOnUse" x1="0" x2="0" y1="{PAD}" y2="0">{stops(0)}</linearGradient>'
                  f'<linearGradient id="{g}b" gradientUnits="userSpaceOnUse" x1="0" x2="0" y1="{R}" y2="{SIDE}">{stops(0)}</linearGradient>')
    shade = lambda x, y, w, h, i: f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="url(#{g}{i})"/>'
    box = lambda x, y, w, h, spec: f'<rect x="{x}" y="{y}" width="{w}" height="{h}" {paint(*spec)}/>'
    top, y, o = PAD + BAR, s.y, R + 1
    # every piece is as wide as the corners; the part over the window stays empty
    topleft = [f'<path d="M{SIDE} 0A{SIDE} {SIDE} 0 0 0 0 {SIDE}H{PAD}A{R} {R} 0 0 1 {SIDE} {PAD}Z" fill="url(#{g}r)"/>', shade(0, SIDE, PAD, top - SIDE, 'h'),
               f'<path d="M{SIDE} {SIDE}V{PAD}A{R} {R} 0 0 0 {PAD} {SIDE}Z" {paint(*fill)}/>', box(PAD, SIDE, R, top - SIDE, fill),
               f'<path d="M{SIDE} {PAD - 1}A{o} {o} 0 0 0 {PAD - 1} {SIDE}V{top}H{PAD}V{SIDE}A{R} {R} 0 0 1 {SIDE} {PAD}Z" {paint(*line)}/>']
    left = [shade(0, 0, PAD, C, 'h'), box(PAD - 1, 0, 1, C, line)]
    bottomleft = [shade(0, 0, PAD, R, 'h'), shade(PAD, R, R, PAD, 'b'), f'<path d="M0 {R}H{PAD}V{SIDE}A{PAD} {PAD} 0 0 1 0 {R}Z" fill="url(#{g}q)"/>',
                  box(PAD - 1, 0, 1, R + 1, line), box(PAD, R, R, 1, line)]
    flip = lambda shapes: [f'<g transform="translate({SIDE} 0) scale(-1 1)">{"".join(shapes)}</g>']
    far, low = SIDE + C, y + top + C
    s.piece(prefix + 'topleft', 0, y, SIDE, top, topleft)
    s.piece(prefix + 'top', SIDE, y, C, top, [shade(0, 0, C, PAD, 't'), box(0, PAD, C, BAR, fill), box(0, PAD - 1, C, 1, line)])
    s.piece(prefix + 'topright', far, y, SIDE, top, flip(topleft))
    s.piece(prefix + 'left', 0, y + top, SIDE, C, left)
    s.piece(prefix + 'center', SIDE, y + top, C, C, [])
    s.piece(prefix + 'right', far, y + top, SIDE, C, flip(left))
    s.piece(prefix + 'bottomleft', 0, low, SIDE, SIDE, bottomleft)
    s.piece(prefix + 'bottom', SIDE, low, C, SIDE, [shade(0, R, C, PAD, 'b'), box(0, R, C, 1, line)])
    s.piece(prefix + 'bottomright', far, low, SIDE, SIDE, flip(bottomleft))
    s.y = low + SIDE + 4


def button(name):
    s, mid = Svg(), BUTTON / 2
    mark = f'<path transform="translate({mid} {mid})" d="{MARKS[name]}" fill="none" stroke="#000" stroke-opacity=".6" stroke-width="1.3" stroke-linecap="round"/>'
    dot = lambda attrs: f'<circle cx="{mid}" cy="{mid}" r="{mid - 0.25}" {attrs}/>'
    color = dot(f'fill="{COLORS[name]}"')
    for i, (state, shapes) in enumerate((('active', [color]), ('hover', [color, mark]), ('pressed', [color, dot('fill="#000" fill-opacity=".18"'), mark]),
                                         ('inactive', [dot(paint('Text', 0.3))]), ('deactivated', [dot(paint('Text', 0.15))]))):
        s.piece(f'{state}-center', i * (BUTTON + 2), 0, BUTTON, BUTTON, shapes)
    s.y = BUTTON
    return s


for name, active, inactive in (('VitroDark', '245,245,247', '154,163,173'), ('VitroLight', '29,29,31', '110,110,115')):
    out = Path(sys.argv[1]) / name
    s = Svg()
    bar(s, 'decoration-', 0.45)
    bar(s, 'decoration-inactive-', 0.28)
    s.piece('decoration-maximized-center', 0, s.y, C, C, [f'<rect width="{C}" height="{C}" {paint("Background", 1)}/>'])
    s.y += C
    s.hint('hint-tile-center')
    s.save(out, 'decoration')
    for kind in COLORS:
        button(kind).save(out, kind)
    (out / f'{name}rc').write_text(f'''[General]
ActiveTextColor={active}
InactiveTextColor={inactive}
Animation=120
LeftButtons=XIA
RightButtons=
TitleAlignment=Center
TitleVerticalAlignment=Center
UseTextShadow=false
Shadow=true

[Layout]
BorderLeft=0
BorderRight=0
BorderBottom=0
ButtonWidth={BUTTON}
ButtonHeight={BUTTON}
ButtonSpacing={GAP}
ButtonMarginTop=4
ButtonMarginTopMaximized=4
PaddingTop={SHADOW}
PaddingBottom={SHADOW}
PaddingLeft={SHADOW}
PaddingRight={SHADOW}
TitleEdgeTop={EDGE}
TitleEdgeBottom={EDGE}
TitleEdgeLeft={LEFT}
TitleEdgeRight={LEFT}
TitleEdgeTopMaximized={EDGE}
TitleEdgeBottomMaximized={EDGE}
TitleEdgeLeftMaximized={LEFT}
TitleEdgeRightMaximized={LEFT}
TitleHeight={TITLE}
''')
    (out / 'metadata.json').write_text(json.dumps({'KPackageStructure': 'KWin/Aurorae', 'KPlugin': {
        'Id': name, 'Name': name.replace('Vitro', 'Vitro '), 'Description': 'Title bar that matches the unified window of Vitro',
        'Authors': [{'Name': 'Joao V. Waldrich', 'Email': 'contact@waldrich.lu'}], 'License': 'GPL-3.0-or-later'}}, indent=4) + '\n')
