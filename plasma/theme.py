#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write the Vitro Plasma theme.

Every color comes from the color scheme, so one theme serves light and dark. Anything not
drawn here (icons, clocks, meters) falls back to Breeze, which follows the scheme too.

usage: theme.py <output dir>
"""
import json, sys
from pathlib import Path

from svg import Svg, paint

out = Path(sys.argv[1])

RADIUS = 14         # popups
CONTROL = 8         # buttons, fields and highlighted items
GLASS = 0.90        # with KWin's blur behind; lower turns grey over a bright wallpaper
SHADOW = 30


def surface(opacity, r=RADIUS, margin=8, shadow=SHADOW, panel=False):
    s = Svg()
    s.frame('', r, ('Background', opacity), ('Text', 0.14))
    s.frame('mask-', r, ('Text', 1))
    s.shadow(r, shadow, 0.38)
    s.margins('', 'margin', *[margin] * 4)
    if panel:
        s.margins('thick-', 'margin', *[margin + 4] * 4)
        s.piece('thick-center', 120, 0, 16, 16, [])
    s.hint('hint-tile-center')
    return s


for folder, opacity in (('', GLASS), ('translucent/', GLASS), ('solid/', 1), ('opaque/', 1)):
    surface(opacity).save(out, f'{folder}dialogs/background', f'{folder}widgets/background')
    surface(opacity, r=9, margin=6, shadow=16).save(out, f'{folder}widgets/tooltip')
    surface(opacity, margin=4, panel=True).save(out, f'{folder}widgets/panel-background')

# title and footer of a popup: only a hairline, the glass is the same surface
s = Svg()
for prefix, line_y in (('header-', 7), ('footer-', 0)):
    far, y0 = 24, s.y
    for row, v in enumerate(('top', '', 'bottom')):
        for col, h in enumerate(('left', '', 'right')):
            name = (v + h) or 'center'
            w, height = (8, 16, 8)[col], (8, 16, 8)[row]
            edge = v == ('bottom' if prefix == 'header-' else 'top')
            s.piece(prefix + name, (0, 8, far)[col], y0 + (0, 8, far)[row], w, height,
                    [f'<rect y="{line_y}" width="{w}" height="1" {paint("Text", 0.12)}/>'] if edge else [])
    s.y += 36
s.margins('', 'margin', 6, 6, 6, 6)
s.hint('hint-stretch-borders')
s.save(out, 'widgets/plasmoidheading')

s = Svg()
for prefix, fill in (('normal-', None), ('hover-', ('Text', 0.09)), ('selected-', ('Highlight', 0.38)), ('selected+hover-', ('Highlight', 0.48))):
    s.frame(prefix, CONTROL, fill)
s.hint('hint-tile-center')
s.save(out, 'widgets/viewitem')

s = Svg()
for prefix, fill, line in (('normal-', ('ButtonBackground', 0.9), ('Text', 0.14)), ('hover-', ('Text', 0.10), ('Text', 0.10)),
                           ('pressed-', ('Highlight', 0.85), None), ('focus-', None, ('Highlight', 1)),
                           ('focus-background-', ('ButtonBackground', 0.9), ('Highlight', 1)),
                           ('toolbutton-hover-', ('Text', 0.09), None), ('toolbutton-pressed-', ('Text', 0.16), None),
                           ('toolbutton-focus-', None, ('Highlight', 1)), ('shadow-', None, None),
                           ('mask-normal-', ('Text', 1), None)):
    s.frame(prefix, CONTROL, fill, line, 1)
    if 'mask' not in prefix and prefix != 'shadow-':
        s.margins(prefix, 'margin', 5, 6, 5, 6)
s.margins('shadow-', 'margin', 1, 1, 1, 1)
s.hint('hint-tile-center')
s.save(out, 'widgets/button')

s = Svg()
for prefix, fill, line, width in (('base-', ('ViewBackground', 0.75), ('Text', 0.16), 1), ('hover-', None, ('Text', 0.30), 1),
                                  ('focus-', None, ('Highlight', 1), 2), ('focusframe-', None, ('Highlight', 1), 2)):
    s.frame(prefix, CONTROL, fill, line, width)
    s.margins(prefix, 'margin', 5, 6, 5, 6)
s.hint('hint-tile-center')
s.hint('hint-focus-over-base')
s.save(out, 'widgets/lineedit')

(out / 'metadata.json').write_text(json.dumps({
    'KPlugin': {'Id': 'vitro', 'Name': 'Vitro', 'Description': 'Graphite or light glass that follows the color scheme',
                'Authors': [{'Name': 'Joao V. Waldrich', 'Email': 'contact@waldrich.lu'}], 'License': 'GPL-3.0-or-later',
                'Version': (Path(__file__).parent.parent / 'VERSION').read_text().strip(), 'Website': 'https://github.com/jvwaldrich0/vitro'},
    'X-Plasma-API': '5.0'}, indent=4) + '\n')
# the blur is enough: the contrast effect would wash out the graphite
(out / 'plasmarc').write_text('[ContrastEffect]\nenabled=false\n\n[AdaptiveTransparency]\nenabled=true\n')
