"""Builds the Ohmwood logo SVGs (wordmark outlined from Sora SemiBold, OFL).
Usage: python make_logo.py <path/to/Sora[wght].ttf> <outdir>  (needs fonttools)
"""
import sys
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.boundsPen import BoundsPen

font_path, out = sys.argv[1], sys.argv[2]
font = instancer.instantiateVariableFont(TTFont(font_path), {"wght": 600})
gs = font.getGlyphSet(); cmap = font.getBestCmap(); upm = font["head"].unitsPerEm

ACCENT = "#68FF00"; TEXT = "#efe6d6"

def mark(x=0, y=0, s=1.0, color=ACCENT):
    # Omega built from tree rings: three concentric open arcs, the outer one with feet.
    cx, cy = 32, 30
    import math
    def arc(R):
        a, b = math.radians(122), math.radians(58)
        x1, y1 = cx + R*math.cos(a), cy + R*math.sin(a)
        x2, y2 = cx + R*math.cos(b), cy + R*math.sin(b)
        return x1, y1, x2, y2
    x1,y1,x2,y2 = arc(22)
    outer = f"M{x1-9:.2f} {y1:.2f}H{x1:.2f}A22 22 0 1 1 {x2:.2f} {y2:.2f}H{x2+9:.2f}"
    a1 = arc(14.5); a2 = arc(7)
    ring1 = f"M{a1[0]:.2f} {a1[1]:.2f}A14.5 14.5 0 1 1 {a1[2]:.2f} {a1[3]:.2f}"
    ring2 = f"M{a2[0]:.2f} {a2[1]:.2f}A7 7 0 1 1 {a2[2]:.2f} {a2[3]:.2f}"
    return (f'<g transform="translate({x} {y}) scale({s})" fill="none" stroke="{color}" stroke-linecap="round" stroke-linejoin="round">'
            f'<path d="{outer}" stroke-width="5"/>'
            f'<path d="{ring1}" stroke-width="3.6" opacity=".8"/>'
            f'<path d="{ring2}" stroke-width="3" opacity=".6"/>'
            f'<circle cx="{cx}" cy="{cy}" r="1.9" fill="{color}" stroke="none" opacity=".6"/></g>')

def word(text, x, baseline, size, color=TEXT, track=0.0):
    sc = size / upm; pen = SVGPathPen(gs); cur = 0.0
    hmtx = font["hmtx"]
    for ch in text:
        g = cmap[ord(ch)]
        tp = TransformPen(pen, (sc, 0, 0, -sc, x + cur, baseline))
        gs[g].draw(tp)
        cur += hmtx[g][0]*sc + track*size
    return f'<path fill="{color}" d="{pen.getCommands()}"/>', cur - track*size

# Full logo: mark + wordmark
wpath, wlen = word("ohmwood", 72, 46, 40, track=-0.01)
W = int(72 + wlen + 4)
full = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} 64" width="{W}" height="64">{mark()}{wpath}</svg>'
open(f"{out}/logo.svg","w").write(full)
# Mark only
open(f"{out}/mark.svg","w").write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="64" height="64">{mark()}</svg>')
# Favicon: mark on a dark rounded tile
open(f"{out}/favicon.svg","w").write(
  f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64"><rect width="64" height="64" rx="14" fill="#15181b"/>{mark(5,6,0.84)}</svg>')
print(W)
