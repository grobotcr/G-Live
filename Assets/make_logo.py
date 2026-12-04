"""Build the native SVG mark; requires fontTools and an installed bold font."""
from pathlib import Path
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
import subprocess

out = Path(__file__).parent
font_path = subprocess.check_output(['fc-match', '-f', '%{file}', 'DejaVu Sans:weight=bold'], text=True)
font = TTFont(font_path)
glyphs = font.getGlyphSet()
cmap = font.getBestCmap()
units = font['head'].unitsPerEm

def lettering(text, x, baseline, size, max_width=None):
    scale = size / units
    advance = sum(glyphs[cmap[ord(c)]].width for c in text)
    if max_width:
        scale = min(scale, max_width / advance)
    pen = SVGPathPen(glyphs)
    for c in text:
        glyphs[cmap[ord(c)]].draw(TransformPen(pen, (scale, 0, 0, -scale, x, baseline)))
        x += glyphs[cmap[ord(c)]].width * scale
    return pen.getCommands()

elements = [
    '<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="280" viewBox="0 0 600 140">',
    '<rect x="2" y="2" width="596" height="136" rx="15" fill="#202321" stroke="#c4b591" stroke-width="2"/>',
    '<rect x="9" y="9" width="582" height="122" rx="10" fill="none" stroke="#4d5049"/>',
]
for x, y in [(30, 18), (570, 18), (30, 122), (570, 122)]:
    elements += [f'<circle cx="{x}" cy="{y}" r="3" fill="#787c72"/>', f'<path d="M{x-2},{y}h4" stroke="#202321"/>']
for x, cap in [(45, 65), (73, 89), (101, 48)]:
    elements += [f'<rect x="{x-8}" y="25" width="16" height="7" rx="2" fill="#dfa84f"/>',
                 f'<rect x="{x-3}" y="40" width="6" height="68" rx="3" fill="#0f1210"/>']
    for tick in range(44, 108, 8):
        elements += [f'<path d="M{x-12},{tick}h5 M{x+7},{tick}h5" stroke="#777e70" stroke-width="1"/>']
    elements += [f'<rect x="{x-10}" y="{cap}" width="20" height="14" rx="2" fill="#e8dfca" stroke="#a79e87"/>',
                 f'<path d="M{x-7},{cap+7}h14" stroke="#292d28" stroke-width="2"/>']
elements += ['<path d="M125 22 H551" stroke="#585e51" stroke-width="1"/>']
for i in range(19):
    color = '#89936b' if i < 11 else ('#dfa84f' if i < 16 else '#b8664c')
    elements += [f'<rect x="{133+i*22}" y="15" width="15" height="6" rx="1" fill="{color}"/>']
word = lettering('G-LIVE', 135, 94, 86, 417)
elements += [f'<path d="{word}" transform="translate(16,3) skewX(-8)" fill="#0c100d"/>',
             f'<path d="{word}" transform="translate(13,0) skewX(-8)" fill="#f1e7ce"/>',
             '<path d="M134 102 H551" stroke="#dfa84f" stroke-width="4"/>',
             f'<path d="{lettering("LIVE MIXING SUITE", 136, 121, 14)}" fill="#c4b591"/>',
             '<path d="M448 114h103" stroke="#626b57" stroke-width="2"/>', '</svg>']
(out / 'g-live-logo.svg').write_text('\n'.join(elements), encoding='utf-8')
print(out / 'g-live-logo.svg')
