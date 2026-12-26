#!/usr/bin/env python3
"""Pocket Posse world art: font tiles, overworld tiles + town map, battle backdrop,
title bitmap (Mode 3), player/NPC sprites. Outputs gfx.h and map.h."""
from PIL import Image, ImageDraw, ImageFont
import os, random

OUT = os.path.dirname(os.path.abspath(__file__))
FONT = os.path.join(OUT, 'PressStart2P.ttf')
random.seed(20261225)

def rgb555(c):
    r, g, b = c
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)

def pack_tiles(im):
    """P-mode image -> u32 words, 8x8 tiles row-major."""
    w, h = im.size
    px = im.load()
    data = bytearray()
    for by in range(0, h, 8):
        for bx in range(0, w, 8):
            for y in range(8):
                for x in range(0, 8, 2):
                    data.append((px[bx + x, by + y] & 0xF) | ((px[bx + x + 1, by + y] & 0xF) << 4))
    words = []
    for i in range(0, len(data), 4):
        w32 = 0
        for j in range(4):
            w32 |= data[i + j] << (8 * j)
        words.append(w32)
    return words

def emit(name, words, typ='unsigned int'):
    lines = [f"static const {typ} {name}[{len(words)}] = {{"]
    for i in range(0, len(words), 8):
        lines.append("    " + ', '.join(f"0x{w:08X}" for w in words[i:i + 8]) + ",")
    lines.append("};")
    return '\n'.join(lines)

def emit_pal(name, colors):
    vals = [rgb555(c) for c in colors] + [0] * (16 - len(colors))
    return f"static const unsigned short {name}[16] = {{ " + ', '.join(f"0x{v:04X}" for v in vals[:16]) + " };"

# ------------------------------------------------------------------ font
# text palette indices: 0 transp, 1 white(text), 2 panel, 3 jade, 4 yellow, 5 red, 6 blue, 7 grey
TEXTPAL = [(0, 0, 0), (250, 250, 250), (28, 28, 44), (52, 199, 123), (250, 220, 90),
           (230, 90, 80), (110, 170, 250), (150, 150, 160)]

def gen_font():
    f = ImageFont.truetype(FONT, 8)
    tiles = Image.new('P', (8 * 16, 8 * 8), 0)  # 128 tiles in a 16x8 grid of tiles
    d = ImageDraw.Draw(tiles)
    chars = [chr(c) for c in range(32, 96)]  # space.._
    for i, ch in enumerate(chars):
        x = (i % 16) * 8
        y = (i // 16) * 8
        d.text((x, y), ch, font=f, fill=1)
    # OBJ version keeps index-0 backgrounds (sprites); BG version gets panel
    # backgrounds (index 2) so glyphs sit opaquely on the message panel.
    obj_tiles = tiles.copy()
    px = tiles.load()
    for yy in range(tiles.size[1]):
        for xx in range(tiles.size[0]):
            if px[xx, yy] == 0:
                px[xx, yy] = 2
    # box tiles start at tile 128: fill, edges, corners (drawn in a second strip)
    box = Image.new('P', (8 * 16, 8), 0)
    bd = ImageDraw.Draw(box)
    def bt(idx, fn, base=2):
        sub = Image.new('P', (8, 8), base)
        sd = ImageDraw.Draw(sub)
        fn(sd)
        box.paste(sub, (idx * 8, 0))
    bt(0, lambda sd: None)  # fill = solid panel (all index 2 already)
    bt(1, lambda sd: sd.rectangle((0, 0, 7, 0), fill=1))   # top edge
    bt(2, lambda sd: sd.rectangle((0, 7, 7, 7), fill=1))   # bottom edge
    bt(3, lambda sd: sd.rectangle((0, 0, 0, 7), fill=1))   # left edge
    bt(4, lambda sd: sd.rectangle((7, 0, 7, 7), fill=1))   # right edge
    bt(5, lambda sd: (sd.rectangle((0, 0, 7, 0), fill=1), sd.rectangle((0, 0, 0, 7), fill=1)))
    bt(6, lambda sd: (sd.rectangle((0, 0, 7, 0), fill=1), sd.rectangle((7, 0, 7, 7), fill=1)))
    bt(7, lambda sd: (sd.rectangle((0, 7, 7, 7), fill=1), sd.rectangle((0, 0, 0, 7), fill=1)))
    bt(8, lambda sd: (sd.rectangle((0, 7, 7, 7), fill=1), sd.rectangle((7, 0, 7, 7), fill=1)))
    # tile 137: solid white-ish (for flashes), 138: solid jade
    bt(9, lambda sd: sd.rectangle((0, 0, 7, 7), fill=1))
    bt(10, lambda sd: sd.rectangle((0, 0, 7, 7), fill=3))
    # tile 139: fully transparent (all index 0) - the text-layer clear tile
    bt(11, lambda sd: None, base=0)
    full = Image.new('P', (8 * 16, 8 * 9), 0)
    full.paste(tiles, (0, 0))
    full.paste(box, (0, 64))
    return full, obj_tiles  # tiles 0..127 glyphs (only 0..63 used), 128..139 box/clear

# ------------------------------------------------------------------ overworld tiles
BGPAL = [(24, 60, 28), (96, 176, 80), (64, 140, 60), (140, 210, 110), (216, 188, 130),
         (150, 110, 70), (188, 74, 58), (244, 230, 196), (120, 80, 48), (64, 120, 220),
         (120, 180, 250), (40, 110, 50), (80, 170, 70), (250, 150, 190), (250, 220, 90),
         (170, 170, 175)]

def tile8(fn):
    im = Image.new('P', (8, 8), 0)
    d = ImageDraw.Draw(im)
    fn(d, im.load())
    return im

def speckle(d, base, dots, n=6):
    d.rectangle((0, 0, 7, 7), fill=base)
    for _ in range(n):
        d.point((random.randint(0, 7), random.randint(0, 7)), fill=random.choice(dots))

def gen_ow_tiles():
    T = []
    T.append(tile8(lambda d, p: speckle(d, 1, [2, 3], 4)))                    # 0 grass
    T.append(tile8(lambda d, p: (speckle(d, 1, [2], 3),
                                 d.point((2, 2), fill=13), d.point((5, 5), fill=14),
                                 d.point((6, 1), fill=13))))                  # 1 flower grass
    def tall(d, p, off):
        d.rectangle((0, 0, 7, 7), fill=1)
        for x in range(8):
            h = 4 + ((x + off) % 3)
            d.line((x, 8, x, 8 - h), fill=11 if x % 2 else 2)
            d.point((x, 8 - h), fill=3)
    T.append(tile8(lambda d, p: tall(d, p, 0)))                                # 2 tallgrass A
    T.append(tile8(lambda d, p: tall(d, p, 1)))                                # 3 tallgrass B
    T.append(tile8(lambda d, p: speckle(d, 4, [5, 7], 5)))                    # 4 path
    T.append(tile8(lambda d, p: speckle(d, 5, [8, 4], 5)))                    # 5 dirt
    def canopy(d, p, seed):
        d.rectangle((0, 0, 7, 7), fill=11)
        for _ in range(10):
            d.point((random.randint(0, 7), random.randint(0, 7)), fill=12)
        for _ in range(3):
            d.point((random.randint(0, 7), random.randint(0, 7)), fill=2)
    T.append(tile8(lambda d, p: canopy(d, p, 1)))                             # 6 tree TL
    T.append(tile8(lambda d, p: canopy(d, p, 2)))                             # 7 tree TR
    def trunk(d, p, left):
        d.rectangle((0, 0, 7, 7), fill=11)
        for _ in range(6):
            d.point((random.randint(0, 7), random.randint(0, 3)), fill=12)
        d.rectangle((0, 4, 7, 7), fill=1)
        if left:
            d.rectangle((3, 3, 5, 7), fill=8)
        else:
            d.rectangle((2, 3, 4, 7), fill=8)
    T.append(tile8(lambda d, p: trunk(d, p, True)))                           # 8 tree BL
    T.append(tile8(lambda d, p: trunk(d, p, False)))                          # 9 tree BR
    def roof(d, p, kind):
        d.rectangle((0, 0, 7, 7), fill=6)
        for y in (2, 5):
            d.line((0, y, 7, y), fill=5)
        if kind == 'L':
            d.line((0, 0, 0, 7), fill=5)
        if kind == 'R':
            d.line((7, 0, 7, 7), fill=5)
    T.append(tile8(lambda d, p: roof(d, p, 'L')))                             # 10 roof L
    T.append(tile8(lambda d, p: roof(d, p, 'M')))                             # 11 roof M
    T.append(tile8(lambda d, p: roof(d, p, 'R')))                             # 12 roof R
    def wall(d, p, kind):
        d.rectangle((0, 0, 7, 7), fill=7)
        d.line((0, 7, 7, 7), fill=8)
        if kind == 'L':
            d.line((0, 0, 0, 7), fill=8)
        if kind == 'R':
            d.line((7, 0, 7, 7), fill=8)
    T.append(tile8(lambda d, p: wall(d, p, 'L')))                             # 13 wall L
    T.append(tile8(lambda d, p: wall(d, p, 'M')))                             # 14 wall M
    T.append(tile8(lambda d, p: wall(d, p, 'R')))                             # 15 wall R
    def door(d, p):
        d.rectangle((0, 0, 7, 7), fill=8)
        d.rectangle((1, 1, 6, 7), fill=5)
        d.point((5, 4), fill=14)
    T.append(tile8(door))                                                     # 16 door
    def window(d, p):
        d.rectangle((0, 0, 7, 7), fill=7)
        d.rectangle((1, 1, 6, 5), fill=9)
        d.rectangle((3, 1, 3, 5), fill=8)
        d.line((0, 7, 7, 7), fill=8)
        d.point((2, 2), fill=10)
    T.append(tile8(window))                                                   # 17 window
    def fenceh(d, p):
        d.rectangle((0, 0, 7, 7), fill=1)
        d.rectangle((0, 2, 7, 3), fill=8)
        d.rectangle((0, 5, 7, 6), fill=8)
        d.rectangle((3, 1, 4, 7), fill=5)
    T.append(tile8(fenceh))                                                   # 18 fence H
    def fencev(d, p):
        d.rectangle((0, 0, 7, 7), fill=1)
        d.rectangle((2, 0, 3, 7), fill=8)
        d.rectangle((5, 0, 6, 7), fill=8)
        d.rectangle((1, 3, 7, 4), fill=5)
    T.append(tile8(fencev))                                                   # 19 fence V
    def water(d, p, spark):
        d.rectangle((0, 0, 7, 7), fill=9)
        d.line((1, 2, 4, 2), fill=10)
        d.line((3, 5, 6, 5), fill=10)
        if spark:
            d.point((6, 1), fill=7); d.point((1, 6), fill=7)
    T.append(tile8(lambda d, p: water(d, p, False)))                          # 20 water
    T.append(tile8(lambda d, p: water(d, p, True)))                           # 21 water spark
    def sign(d, p):
        d.rectangle((0, 0, 7, 7), fill=1)
        d.rectangle((3, 3, 4, 7), fill=8)
        d.rectangle((1, 0, 6, 3), fill=8)
        d.rectangle((2, 1, 5, 2), fill=7)
    T.append(tile8(sign))                                                     # 22 sign
    T.append(tile8(lambda d, p: speckle(d, 4, [7, 5], 4)))                    # 23 sand
    def cactus(d, p):
        d.rectangle((0, 0, 7, 7), fill=4)
        d.rectangle((3, 1, 4, 7), fill=11)
        d.rectangle((1, 2, 2, 4), fill=11); d.rectangle((5, 3, 6, 5), fill=11)
        d.rectangle((3, 1, 3, 7), fill=12); d.point((4, 0), fill=13)
    T.append(tile8(cactus))                                                   # 24 cactus
    def cavemouth(d, p):
        # NOTE: palette index 0 is the GBA backdrop colour, never a dark pixel;
        # the opening uses index 11 (dark green) to read as deep shadow.
        d.rectangle((0, 0, 7, 7), fill=5)
        for _ in range(6):
            d.point((random.randint(0, 7), random.randint(0, 7)), fill=8)
        d.rectangle((2, 2, 5, 7), fill=11)
        d.rectangle((3, 1, 4, 2), fill=11)
    T.append(tile8(cavemouth))                                                # 25 cave mouth
    def drygrass(d, p, off):
        d.rectangle((0, 0, 7, 7), fill=4)
        for x in range(8):
            h = 3 + ((x + off) % 3)
            d.line((x, 8, x, 8 - h), fill=5 if x % 2 else 14)
            d.point((x, 8 - h), fill=7)
    T.append(tile8(lambda d, p: drygrass(d, p, 0)))                           # 26 dry grass A
    T.append(tile8(lambda d, p: drygrass(d, p, 1)))                           # 27 dry grass B
    def cavewall(d, p):
        d.rectangle((0, 0, 7, 7), fill=5)
        for _ in range(7):
            d.point((random.randint(0, 7), random.randint(0, 7)), fill=8)
        d.line((0, 3, 7, 3), fill=8); d.line((4, 0, 4, 3), fill=8)
        d.line((2, 4, 2, 7), fill=8)
    T.append(tile8(cavewall))                                                 # 28 cave wall
    def cavefloor(d, p):
        d.rectangle((0, 0, 7, 7), fill=8)
        for _ in range(5):
            d.point((random.randint(0, 7), random.randint(0, 7)), fill=5)
        d.point((1, 6), fill=15); d.point((6, 1), fill=15)
    T.append(tile8(cavefloor))                                                # 29 cave floor
    def rock(d, p):
        d.rectangle((0, 0, 7, 7), fill=4)
        d.rectangle((1, 3, 6, 6), fill=15); d.rectangle((2, 2, 5, 3), fill=15)
        d.line((1, 6, 6, 6), fill=5); d.point((3, 3), fill=7)
    T.append(tile8(rock))                                                     # 30 rock
    sheet = Image.new('P', (8 * len(T), 8), 0)
    for i, t in enumerate(T):
        sheet.paste(t, (i * 8, 0))
    return sheet

# ------------------------------------------------------------------ town map
# Town is generated at its original 48x34 size (bit-identical to v1), then the
# map is extended east to 64 wide with the desert route, ranch and Echo Cave.
MAPW, MAPH = 64, 34
TW = 48  # original town width
NTILES = 31
SOLID = {6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 24, 25, 28, 30}
HOUSE = [[10, 11, 11, 11, 12],
         [10, 11, 11, 11, 12],
         [13, 17, 14, 17, 15],
         [13, 14, 16, 14, 15]]

def gen_map():
    m = [[0] * TW for _ in range(MAPH)]
    # flower speckles
    for _ in range(60):
        x, y = random.randint(1, TW - 2), random.randint(1, MAPH - 2)
        m[y][x] = 1
    # main paths: vertical x=23..24, horizontal y=16..17
    for y in range(MAPH):
        for x in (23, 24):
            m[y][x] = 4
    for x in range(TW):
        for y in (16, 17):
            m[y][x] = 4
    # tall grass: SW field x 2..14, y 20..30 ; E patch x 36..45, y 20..27
    for y in range(20, 31):
        for x in range(2, 15):
            m[y][x] = 2 if (x + y) % 2 == 0 else 3
    for y in range(20, 28):
        for x in range(36, 46):
            m[y][x] = 2 if (x + y) % 2 == 0 else 3
    # pond SE x 34..45, y 29..32
    for y in range(29, 33):
        for x in range(34, 46):
            m[y][x] = 20 if (x * y) % 3 else 21
    # sand around pond
    for x in range(33, 47):
        if m[28][x] not in (2, 3):
            m[28][x] = 23
    # houses: player house NW (3,3), lab NE (38,3), rest house center-north (21,9)
    def house(hx, hy):
        for dy, row in enumerate(HOUSE):
            for dx, t in enumerate(row):
                m[hy + dy][hx + dx] = t
    house(3, 3)
    house(38, 3)
    house(21, 9)
    # dirt aprons in front of doors
    for hx, hy in ((5, 7), (40, 7), (23, 13)):
        m[hy][hx] = 5
    # trees: border + clusters
    def tree(tx, ty):
        m[ty][tx] = 6; m[ty][tx + 1] = 7; m[ty + 1][tx] = 8; m[ty + 1][tx + 1] = 9
    for x in range(0, TW - 1, 2):
        tree(x, 0)
        tree(x, MAPH - 2)
    for y in range(2, MAPH - 3, 2):
        tree(0, y)
        tree(TW - 2, y)
    for tx, ty in ((16, 4), (30, 20), (17, 24), (28, 6), (8, 12)):
        tree(tx, ty)
    # fences: yard by player house
    for x in range(2, 10):
        if m[9][x] == 0:
            m[9][x] = 18
    # signs: rest house (22,14), pond (33,28), grass field (15,24)
    m[14][22] = 22
    m[28][32] = 22
    m[24][15] = 22
    # ---------------------------------------------------------- east extension
    # desert route + Ross Ranch + Echo Cave, x 48..63 on a sand base
    full = [row[:] + [23] * (MAPW - TW) for row in m]
    def tree2(tx, ty):
        full[ty][tx] = 6; full[ty][tx + 1] = 7
        full[ty + 1][tx] = 8; full[ty + 1][tx + 1] = 9
    for x in range(TW, MAPW - 1, 2):
        tree2(x, 0)
        tree2(x, MAPH - 2)
    for y in range(2, MAPH - 3, 2):
        tree2(MAPW - 2, y)
    # open the town's east border where the main path leaves town
    for yy in (16, 17):
        full[yy][46] = 4; full[yy][47] = 4
    # desert path: east along y 16..17, then a spur north to the ranch door
    for x in range(TW, 61):
        full[16][x] = 4; full[17][x] = 4
    for y in range(9, 16):
        full[y][57] = 4; full[y][58] = 4
    # ranch house at (56,5), dirt apron at its door (58,9)
    for dy, row in enumerate(HOUSE):
        for dx, t in enumerate(row):
            full[5 + dy][56 + dx] = t
    full[9][58] = 5
    # dry grass fields: north patch x 49..55 y 6..11, south patch x 51..56 y 20..24
    for y in range(6, 12):
        for x in range(49, 56):
            full[y][x] = 26 if (x + y) % 2 == 0 else 27
    for y in range(20, 25):
        for x in range(51, 57):
            full[y][x] = 26 if (x + y) % 2 == 0 else 27
    # cacti and rocks
    for tx, ty in ((49, 4), (61, 4), (53, 13), (60, 13), (61, 20), (55, 19), (49, 31), (59, 22)):
        full[ty][tx] = 24
    for tx, ty in ((51, 15), (59, 18), (48, 8)):
        full[ty][tx] = 30
    # dirt speckle on plain sand (own RNG stream so the town stays untouched)
    rng2 = random.Random(777)
    for _ in range(50):
        x, y = rng2.randint(TW, MAPW - 2), rng2.randint(2, MAPH - 3)
        if full[y][x] == 23:
            full[y][x] = 5
    # Echo Cave: walled room x 50..61, y 25..31, entrance gap at (50,28)
    for x in range(50, 62):
        full[25][x] = 28; full[31][x] = 28
    for y in range(25, 32):
        full[y][50] = 28; full[y][61] = 28
    for y in range(26, 31):
        for x in range(51, 61):
            full[y][x] = 29
    full[27][50] = 25; full[29][50] = 25  # cave-mouth tiles flank the gap
    full[28][50] = 29                    # the gap itself
    full[27][54] = 28; full[29][57] = 28  # interior pillars
    # new signs: ranch road (49,15), cave approach (48,31) - kept clear of the
    # entrance corridor at (48..49, 16..28) so the gap stays reachable
    full[15][49] = 22
    full[31][48] = 22
    return full

def main():
    out = ["// generated by gen_world.py - do not edit"]
    font_im, font_obj_im = gen_font()
    out.append(emit_pal('text_pal', TEXTPAL))
    out.append(emit('font_tiles', pack_tiles(font_im)))
    out.append(emit('font_obj_tiles', pack_tiles(font_obj_im)))
    ow = gen_ow_tiles()
    out.append(emit_pal('bg_pal', BGPAL))
    out.append(emit('ow_tiles', pack_tiles(ow)))
    with open(os.path.join(OUT, 'gfx.h'), 'w') as f:
        f.write('\n\n'.join(out) + '\n')
    m = gen_map()
    flat = [t for row in m for t in row]
    lines = [f"// town map {MAPW}x{MAPH}",
             f"#define MAP_W {MAPW}", f"#define MAP_H {MAPH}",
             f"static const unsigned char town_map[{len(flat)}] = {{"]
    for i in range(0, len(flat), 24):
        lines.append("    " + ', '.join(str(v) for v in flat[i:i + 24]) + ",")
    lines.append("};")
    solid = [1 if t in SOLID else 0 for t in range(NTILES)]
    lines.append(f"static const unsigned char tile_solid[{NTILES}] = {{ " +
                 ', '.join(str(v) for v in solid) + " };")
    grass = [1 if t in (2, 3, 26, 27) else 0 for t in range(NTILES)]
    lines.append(f"static const unsigned char tile_grass[{NTILES}] = {{ " +
                 ', '.join(str(v) for v in grass) + " };")
    with open(os.path.join(OUT, 'map.h'), 'w') as f:
        f.write('\n'.join(lines) + '\n')
    print('gfx.h + map.h written')

if __name__ == '__main__':
    main()
