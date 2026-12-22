# SPDX-License-Identifier: GPL-3.0-or-later
"""Draws the SVGs of the Plasma theme and the window decoration."""

STYLE = ('<style type="text/css" id="current-color-scheme">'
         '.ColorScheme-Text{color:#f5f5f7}.ColorScheme-Background{color:#1e1e21}'
         '.ColorScheme-ViewBackground{color:#161618}.ColorScheme-ButtonBackground{color:#2e2e32}'
         '.ColorScheme-Highlight{color:#0a84ff}</style>')


def paint(cls, opacity):
    return f'class="ColorScheme-{cls}" style="fill:currentColor;fill-opacity:{opacity}"'


class Svg:
    """Collects the named pieces of a Plasma SVG, stacked so they never overlap."""

    def __init__(self):
        self.body, self.defs, self.y = [], [STYLE], 0

    def piece(self, name, x, y, width, height, shapes):
        # the invisible box makes the piece exactly this size
        self.body.append(f'<g id="{name}" transform="translate({x} {y})">'
                         f'<rect width="{width}" height="{height}" style="fill:#000;fill-opacity:0"/>{"".join(shapes)}</g>')

    def hint(self, name, width=1, height=1):
        self.body.append(f'<rect id="{name}" x="200" y="{self.y}" width="{width}" height="{height}" style="fill:#f60"/>')
        self.y += height + 1

    def margins(self, prefix, kind, top, right, bottom, left):
        for side, size in zip(('top', 'right', 'bottom', 'left'), (top, right, bottom, left)):
            self.hint(f'{prefix}hint-{side}-{kind}', *((8, size) if side in ('top', 'bottom') else (size, 8)))

    def frame(self, prefix, r, fill=None, line=None, width=1):
        """A rounded box in nine pieces. fill and line are (color class, opacity)."""
        c, i, y0 = 16, r - width, self.y
        far = r + c
        side = lambda x, y, w, h, spec: f'<rect x="{x}" y="{y}" width="{w}" height="{h}" {paint(*spec)}/>'
        pie = f'M{r} {r}V0A{r} {r} 0 0 0 0 {r}Z'
        ring = f'M{r} 0A{r} {r} 0 0 0 0 {r}H{width}A{i} {i} 0 0 1 {r} {width}Z'
        for v, h, x, y, turn in (('top', 'left', 0, 0, 0), ('top', 'right', far, 0, 90),
                                 ('bottom', 'right', far, far, 180), ('bottom', 'left', 0, far, 270)):
            shapes = [f'<path transform="rotate({turn} {r / 2} {r / 2})" d="{d}" {paint(*spec)}/>'
                      for d, spec in ((pie, fill), (ring, line)) if spec]
            self.piece(f'{prefix}{v}{h}', x, y0 + y, r, r, shapes)
        for name, x, y, w, h, edge in (('top', r, 0, c, r, (0, 0, c, width)), ('bottom', r, far, c, r, (0, r - width, c, width)),
                                       ('left', 0, r, r, c, (0, 0, width, c)), ('right', far, r, r, c, (r - width, 0, width, c))):
            shapes = ([side(0, 0, w, h, fill)] if fill else []) + ([side(*edge, line)] if line else [])
            self.piece(f'{prefix}{name}', x, y0 + y, w, h, shapes)
        self.piece(f'{prefix}center', r, y0 + r, c, c, [side(0, 0, c, c, fill)] if fill else [])
        self.y += 2 * r + c + 4

    def shadow(self, r, size, strength):
        """A soft shadow around the box; nothing is painted under it, since it is translucent."""
        c, corner, y0 = 16, r + size, self.y
        far = corner + c
        fade = [(t / 8, strength * (1 - t / 8) ** 2) for t in range(9)]
        stops = lambda start: ''.join(f'<stop offset="{start + (1 - start) * t:.4f}" stop-color="#000" stop-opacity="{a:.4f}"/>' for t, a in fade)
        self.defs.append(f'<radialGradient id="sc" gradientUnits="userSpaceOnUse" cx="{corner}" cy="{corner}" fx="{corner}" fy="{corner}" r="{corner}">{stops(r / corner)}</radialGradient>'
                         f'<linearGradient id="ss" gradientUnits="userSpaceOnUse" x1="0" x2="0" y1="{size}" y2="0">{stops(0)}</linearGradient>')
        d = f'M{corner} 0A{corner} {corner} 0 0 0 0 {corner}H{size}A{r} {r} 0 0 1 {corner} {size}Z'
        for name, x, y, turn in (('topleft', 0, 0, 0), ('topright', far, 0, 90), ('bottomright', far, far, 180), ('bottomleft', 0, far, 270)):
            self.piece(f'shadow-{name}', x, y0 + y, corner, corner, [f'<path transform="rotate({turn} {corner / 2} {corner / 2})" d="{d}" fill="url(#sc)"/>'])
        bar = f'<rect width="{c}" height="{size}" fill="url(#ss)"/>'
        self.piece('shadow-top', corner, y0, c, size, [bar])
        self.piece('shadow-bottom', corner, y0 + far + r, c, size, [f'<g transform="rotate(180 {c / 2} {size / 2})">{bar}</g>'])
        self.piece('shadow-left', 0, y0 + corner, size, c, [f'<g transform="translate(0 {c}) rotate(270)">{bar}</g>'])
        self.piece('shadow-right', far + r, y0 + corner, size, c, [f'<g transform="translate({size} 0) rotate(90)">{bar}</g>'])
        self.piece('shadow-center', corner, y0 + corner, c, c, [])
        self.y += 2 * corner + c + 4
        self.margins('shadow-', 'margin', size, size, size, size)

    def save(self, out, *names):
        svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="260" height="{self.y + 10}" viewBox="0 0 260 {self.y + 10}">'
               f'<defs>{"".join(self.defs)}</defs>{"".join(self.body)}</svg>\n')
        for name in names:
            path = out / f'{name}.svg'
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(svg)
