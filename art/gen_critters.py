#!/usr/bin/env python3
"""Pocket Posse art: critters (front/back 64x64), player sprites, orb, cursor.
Draws in indexed colour with PIL shapes, converts to GBA 4bpp tiles + BGR555 palettes."""
from PIL import Image, ImageDraw
import os

OUT = os.path.dirname(os.path.abspath(__file__))
DARK = (38, 30, 44)  # outline colour, index 1 in every critter palette

def rgb555(c):
    r, g, b = c
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)

class Critter:
    def __init__(self, name, colors):
        # colors: list of RGB, index 0 transparent, 1 outline, 2.. body colours
        self.name = name
        self.colors = [(0, 0, 0), DARK] + colors

    def canvas(self):
        im = Image.new('P', (64, 64), 0)
        pal = []
        for c in self.colors:
            pal += list(c)
        pal += [0] * (768 - len(pal))
        im.putpalette(pal)
        return im, ImageDraw.Draw(im)

def E(d, box, fill, outline=None, w=1):
    d.ellipse(box, fill=fill, outline=outline, width=w)

def R(d, box, fill):
    d.rectangle(box, fill=fill)

def P(d, pts, fill):
    d.polygon(pts, fill=fill)

def L(d, pts, fill, w=2):
    d.line(pts, fill=fill, width=w)

# ---------------------------------------------------------------- critters
# palette indices (after 0=transp, 1=outline):
# 2 body, 3 body-dark/shadow, 4 belly/cream, 5 accent, 6 accent2, 7 white, 8 extra

def draw_embercalf(back=False):
    c = Critter('embercalf', [(232, 116, 44), (178, 74, 28), (250, 226, 178),
                              (244, 196, 48), (120, 72, 40), (255, 250, 240), (90, 52, 30)])
    im, d = c.canvas()
    # legs
    for x in (20, 38):
        R(d, (x, 48, x + 6, 58), 3); R(d, (x, 56, x + 6, 59), 8)
    # tail with flame
    L(d, [(46, 34), (54, 28)], 1, 3)
    E(d, (50, 16, 60, 30), 5); E(d, (52, 20, 58, 29), 4)
    # body
    E(d, (14, 26, 52, 54), 1); E(d, (16, 28, 50, 52), 2)
    E(d, (22, 38, 44, 52), 4)  # belly patch
    # head
    E(d, (8, 8, 38, 36), 1); E(d, (10, 10, 36, 34), 2)
    # ears + horns
    P(d, [(10, 14), (2, 8), (6, 20)], 1); P(d, [(11, 14), (5, 10), (8, 18)], 3)
    P(d, [(36, 14), (44, 8), (40, 20)], 1); P(d, [(35, 14), (41, 10), (38, 18)], 3)
    P(d, [(14, 10), (12, 2), (19, 7)], 4); P(d, [(32, 10), (34, 2), (27, 7)], 4)
    if not back:
        # snout
        E(d, (15, 24, 31, 35), 1); E(d, (16, 25, 30, 34), 4)
        E(d, (19, 29, 21, 31), 1); E(d, (25, 29, 27, 31), 1)
        # eyes
        E(d, (15, 17, 19, 23), 1); E(d, (27, 17, 31, 23), 1)
        E(d, (16, 18, 18, 20), 7); E(d, (28, 18, 30, 20), 7)
        # head flame tuft
        E(d, (20, 2, 27, 10), 5); E(d, (22, 4, 26, 9), 4)
    else:
        E(d, (18, 14, 28, 26), 3)  # back-of-head shading
        E(d, (24, 30, 40, 46), 3)  # back patch
    return c, im

def draw_puddlehound(back=False):
    c = Critter('puddlehound', [(74, 144, 226), (46, 96, 178), (226, 242, 252),
                                (120, 200, 250), (250, 250, 250), (255, 250, 240), (30, 50, 90)])
    im, d = c.canvas()
    for x in (22, 38):
        R(d, (x, 48, x + 6, 58), 3); R(d, (x, 56, x + 6, 59), 8)
    # tail curl
    L(d, [(48, 36), (56, 30), (54, 22)], 1, 3); L(d, [(48, 36), (55, 30)], 2, 2)
    E(d, (12, 26, 52, 54), 1); E(d, (14, 28, 50, 52), 2)
    E(d, (24, 38, 42, 52), 4)
    # head
    E(d, (10, 10, 40, 38), 1); E(d, (12, 12, 38, 36), 2)
    # floppy ears
    E(d, (6, 14, 16, 34), 1); E(d, (8, 16, 15, 32), 3)
    E(d, (34, 14, 44, 34), 1); E(d, (35, 16, 42, 32), 3)
    # droplet crest
    P(d, [(25, 0), (30, 9), (20, 9)], 5); E(d, (20, 6, 30, 14), 5)
    if not back:
        E(d, (17, 26, 33, 36), 1); E(d, (18, 27, 32, 35), 4)  # muzzle
        E(d, (23, 29, 27, 32), 1)  # nose
        E(d, (15, 19, 19, 25), 1); E(d, (31, 19, 35, 25), 1)
        E(d, (16, 20, 18, 22), 6); E(d, (32, 20, 34, 22), 6)
        E(d, (26, 33, 28, 36), 5)  # tongue hint -> droplet colour
    else:
        E(d, (18, 16, 32, 28), 3)
        E(d, (24, 32, 40, 46), 3)
    return c, im

def draw_brambekit(back=False):
    c = Critter('bramblekit', [(86, 178, 84), (52, 128, 56), (232, 246, 214),
                               (58, 160, 90), (250, 214, 90), (255, 250, 240), (66, 44, 30)])
    im, d = c.canvas()
    for x in (22, 38):
        R(d, (x, 48, x + 6, 57), 3); R(d, (x, 55, x + 6, 58), 1)
    # vine tail
    L(d, [(48, 38), (57, 34), (58, 26)], 4, 3)
    E(d, (55, 20, 62, 28), 4); E(d, (56, 22, 60, 26), 2)
    E(d, (14, 28, 50, 54), 1); E(d, (16, 30, 48, 52), 2)
    E(d, (24, 40, 40, 52), 4)
    # head
    E(d, (10, 12, 40, 40), 1); E(d, (12, 14, 38, 38), 2)
    # leaf ears
    P(d, [(13, 16), (6, 4), (18, 8)], 1); P(d, [(14, 14), (9, 7), (17, 9)], 4)
    P(d, [(37, 16), (44, 4), (32, 8)], 1); P(d, [(36, 14), (41, 7), (33, 9)], 4)
    # sprout
    L(d, [(25, 12), (25, 6)], 3, 2)
    E(d, (17, 0, 25, 7), 4); E(d, (25, 0, 33, 7), 4)
    if not back:
        E(d, (19, 30, 31, 38), 1); E(d, (20, 31, 30, 37), 4)
        E(d, (23, 33, 27, 35), 1)
        E(d, (15, 22, 20, 28), 1); E(d, (30, 22, 35, 28), 1)
        E(d, (16, 23, 18, 25), 6); E(d, (31, 23, 33, 25), 6)
        L(d, [(13, 27), (10, 26)], 1, 1); L(d, [(37, 27), (40, 26)], 1, 1)  # whiskers
    else:
        E(d, (19, 18, 31, 30), 3)
        P(d, [(24, 34), (32, 44), (16, 44)], 3)  # back leaf patch
    return c, im

def draw_dustbunny(back=False):
    c = Critter('dustbunny', [(196, 164, 120), (150, 118, 80), (246, 238, 220),
                              (240, 180, 190), (250, 250, 250), (255, 250, 240), (90, 66, 40)])
    im, d = c.canvas()
    # long ears first (behind head)
    E(d, (16, 0, 24, 24), 1); E(d, (17, 2, 23, 22), 2); E(d, (19, 6, 22, 18), 5)
    E(d, (28, 0, 36, 24), 1); E(d, (29, 2, 35, 22), 2); E(d, (31, 6, 34, 18), 5)
    for x in (22, 36):
        R(d, (x, 50, x + 7, 58), 3)
    E(d, (50, 40, 60, 50), 1); E(d, (51, 41, 59, 49), 6)  # fluffy tail
    E(d, (14, 30, 50, 56), 1); E(d, (16, 32, 48, 54), 2)
    E(d, (24, 42, 40, 54), 4)
    E(d, (12, 16, 40, 42), 1); E(d, (14, 18, 38, 40), 2)
    if not back:
        E(d, (20, 32, 32, 40), 1); E(d, (21, 33, 31, 39), 4)
        E(d, (24, 34, 28, 36), 5)  # nose
        R(d, (24, 37, 28, 41), 6); R(d, (25, 37, 26, 41), 1)  # buck tooth
        E(d, (17, 25, 21, 31), 1); E(d, (31, 25, 35, 31), 1)
        E(d, (18, 26, 20, 28), 6); E(d, (32, 26, 34, 28), 6)
    else:
        E(d, (20, 22, 32, 34), 3)
    return c, im

def draw_cactowl(back=False):
    c = Critter('cactowl', [(96, 176, 92), (60, 130, 62), (240, 236, 200),
                            (250, 130, 160), (250, 220, 90), (255, 250, 240), (40, 90, 44)])
    im, d = c.canvas()
    for x in (24, 36):
        R(d, (x, 52, x + 5, 59), 5); 
    E(d, (10, 10, 54, 56), 1); E(d, (12, 12, 52, 54), 2)  # round body/head in one
    E(d, (22, 34, 42, 52), 1); E(d, (23, 35, 41, 51), 4)  # belly
    # ear tufts
    P(d, [(14, 14), (10, 4), (22, 10)], 1); P(d, [(15, 13), (12, 7), (20, 10)], 3)
    P(d, [(50, 14), (54, 4), (42, 10)], 1); P(d, [(49, 13), (52, 7), (44, 10)], 3)
    # flower on top
    for dx, dy in ((0, -3), (-3, 0), (3, 0), (0, 2)):
        E(d, (29 + dx, 2 + dy, 35 + dx, 8 + dy), 5)
    E(d, (30, 4, 34, 8), 6)
    # spine dots
    for x, y in ((16, 22), (46, 24), (20, 44), (44, 42), (32, 16)):
        E(d, (x, y, x + 2, y + 2), 4)
    if not back:
        E(d, (19, 20, 29, 30), 1); E(d, (20, 21, 28, 29), 6)  # eye discs
        E(d, (35, 20, 45, 30), 1); E(d, (36, 21, 44, 29), 6)
        E(d, (22, 23, 26, 27), 1); E(d, (38, 23, 42, 27), 1)
        P(d, [(29, 30), (35, 30), (32, 35)], 5)  # beak
    else:
        E(d, (24, 18, 40, 34), 3)
        for x, y in ((20, 40), (40, 38), (30, 46)):
            E(d, (x, y, x + 2, y + 2), 4)
    return c, im

def draw_yipster(back=False):
    c = Critter('yipster', [(206, 164, 104), (160, 118, 70), (246, 236, 214),
                             (120, 84, 52), (250, 250, 250), (255, 250, 240), (70, 48, 30)])
    im, d = c.canvas()
    for x in (20, 38):
        R(d, (x, 48, x + 6, 58), 3); R(d, (x, 56, x + 6, 59), 1)
    # bushy tail
    E(d, (44, 26, 62, 46), 1); E(d, (46, 28, 60, 44), 3); E(d, (52, 28, 60, 36), 4)
    E(d, (12, 28, 48, 54), 1); E(d, (14, 30, 46, 52), 2)
    E(d, (22, 40, 38, 52), 4)
    # head
    E(d, (10, 12, 38, 38), 1); E(d, (12, 14, 36, 36), 2)
    # pointy ears
    P(d, [(13, 16), (10, 2), (21, 12)], 1); P(d, [(14, 14), (12, 6), (19, 12)], 5)
    P(d, [(35, 16), (38, 2), (27, 12)], 1); P(d, [(34, 14), (36, 6), (29, 12)], 5)
    if not back:
        # snout
        P(d, [(17, 28), (31, 28), (28, 38), (20, 38)], 1)
        P(d, [(18, 29), (30, 29), (27, 36), (21, 36)], 4)
        E(d, (21, 29, 27, 33), 1)  # nose
        E(d, (15, 20, 19, 26), 1); E(d, (29, 20, 33, 26), 1)
        E(d, (16, 21, 18, 23), 6); E(d, (30, 21, 32, 23), 6)
    else:
        E(d, (18, 18, 30, 30), 3)
        E(d, (22, 34, 38, 46), 3)
    return c, im

def draw_tumblin(back=False):
    c = Critter('tumblin', [(168, 128, 76), (128, 94, 52), (206, 172, 116),
                            (96, 70, 40), (120, 190, 90), (255, 250, 240), (60, 44, 26)])
    im, d = c.canvas()
    for x in (24, 36):
        R(d, (x, 52, x + 5, 59), 4)
    E(d, (8, 8, 56, 54), 1); E(d, (10, 10, 54, 52), 2)  # twig ball
    # twig strokes
    for pts in ([(14, 20), (30, 14), (48, 20)], [(12, 34), (28, 40), (50, 32)],
                [(18, 48), (32, 42), (46, 48)], [(24, 10), (26, 24), (20, 36)],
                [(40, 12), (38, 26), (44, 38)], [(14, 28), (26, 30), (38, 26)]):
        L(d, pts, 3, 2)
    for pts in ([(16, 16), (30, 22), (46, 14)], [(20, 44), (34, 36), (48, 42)]):
        L(d, pts, 4, 1)
    # leaf sprout
    L(d, [(32, 10), (32, 4)], 4, 2); E(d, (27, 0, 33, 6), 6); E(d, (31, 0, 37, 6), 6)
    if not back:
        E(d, (20, 26, 28, 34), 1); E(d, (21, 27, 27, 33), 6)
        E(d, (36, 26, 44, 34), 1); E(d, (37, 27, 43, 33), 6)
        E(d, (23, 29, 25, 31), 1); E(d, (39, 29, 41, 31), 1)
        L(d, [(28, 40), (36, 40)], 1, 2)  # flat mouth
    else:
        E(d, (24, 22, 40, 38), 3)
    return c, im

DRAWERS = [draw_embercalf, draw_puddlehound, draw_brambekit, draw_dustbunny,
           draw_cactowl, draw_yipster, draw_tumblin]

# ---------------------------------------------------------------- conversion
def tiles_4bpp(im):
    """Image (P mode) -> list of u32 words, 8x8 tiles in row-major block order."""
    w, h = im.size
    px = im.load()
    words = []
    for by in range(0, h, 8):
        for bx in range(0, w, 8):
            for y in range(8):
                for x in range(0, 8, 2):
                    lo = px[bx + x, by + y] & 0xF
                    hi = px[bx + x + 1, by + y] & 0xF
                    words.append(lo | (hi << 4) if False else 0)  # placeholder
    # redo properly: pack bytes then group into u32 little-endian
    data = bytearray()
    for by in range(0, h, 8):
        for bx in range(0, w, 8):
            for y in range(8):
                for x in range(0, 8, 2):
                    lo = px[bx + x, by + y] & 0xF
                    hi = px[bx + x + 1, by + y] & 0xF
                    data.append(lo | (hi << 4))
    words = []
    for i in range(0, len(data), 4):
        w32 = 0
        for j in range(4):
            w32 |= data[i + j] << (8 * j)
        words.append(w32)
    return words

def emit_array(name, words, typ='unsigned int'):
    lines = [f"static const {typ} {name}[{len(words)}] = {{"]
    for i in range(0, len(words), 8):
        chunk = ', '.join(f"0x{w:08X}" for w in words[i:i + 8])
        lines.append("    " + chunk + ",")
    lines.append("};")
    return '\n'.join(lines)

def emit_pal(name, colors):
    vals = [rgb555(c) for c in colors]
    vals += [0] * (16 - len(vals))
    return f"static const unsigned short {name}[16] = {{ " + \
        ', '.join(f"0x{v:04X}" for v in vals) + " };"

def main():
    out = ["// generated by gen_critters.py - do not edit"]
    previews = []
    for i, fn in enumerate(DRAWERS):
        for back in (False, True):
            crit, im = fn(back)
            suffix = 'back' if back else 'front'
            out.append(emit_pal(f"critter{i}_{suffix}_pal", crit.colors))
            out.append(emit_array(f"critter{i}_{suffix}_tiles", tiles_4bpp(im)))
            previews.append((f"{crit.name}_{suffix}", im.copy()))
    # contact sheet
    sheet = Image.new('RGB', (128 * 7, 128), (40, 40, 60))
    from PIL import Image as I
    fronts = [fn(False)[1] for fn in DRAWERS]
    for i, im in enumerate(fronts):
        big = im.convert('RGB').resize((128, 128), I.NEAREST)
        sheet.paste(big, (i * 128, 0))
    sheet.save(os.path.join(OUT, 'critters_preview.png'))
    backs = Image.new('RGB', (128 * 7, 128), (40, 40, 60))
    for i, fn in enumerate(DRAWERS):
        big = fn(True)[1].convert('RGB').resize((128, 128), I.NEAREST)
        backs.paste(big, (i * 128, 0))
    backs.save(os.path.join(OUT, 'critters_back_preview.png'))
    with open(os.path.join(OUT, 'critters.h'), 'w') as f:
        f.write('\n\n'.join(out) + '\n')
    print('critters.h written,', sum(len(o) for o in out), 'chars')

if __name__ == '__main__':
    main()
