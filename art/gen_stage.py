#!/usr/bin/env python3
"""Pocket Posse stage art: battle backdrop (tile-ised flat illustration),
title screen (Mode 3 bitmap), player/NPC sprites, orb, cursor."""
from PIL import Image, ImageDraw, ImageFont
import os

OUT = os.path.dirname(os.path.abspath(__file__))
FONT = os.path.join(OUT, 'PressStart2P.ttf')

def rgb555(c):
    r, g, b = c
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)

def emit(name, words, typ='unsigned int'):
    lines = [f"static const {typ} {name}[{len(words)}] = {{"]
    for i in range(0, len(words), 8):
        lines.append("    " + ', '.join(f"0x{w:08X}" for w in words[i:i + 8]) + ",")
    lines.append("};")
    return '\n'.join(lines)

def emit_u16(name, vals):
    lines = [f"static const unsigned short {name}[{len(vals)}] = {{"]
    for i in range(0, len(vals), 10):
        lines.append("    " + ', '.join(f"0x{v:04X}" for v in vals[i:i + 10]) + ",")
    lines.append("};")
    return '\n'.join(lines)

def emit_pal(name, colors):
    vals = [rgb555(c) for c in colors] + [0] * (16 - len(colors))
    return f"static const unsigned short {name}[16] = {{ " + ', '.join(f"0x{v:04X}" for v in vals[:16]) + " };"

def pack_tiles(im):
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

# ------------------------------------------------------------ battle backdrop
# palette: 0 sky top, 1 sky mid, 2 sky low, 3 sun cream, 4 mesa far, 5 mesa near,
# 6 mesa dark, 7 ground, 8 ground dark, 9 platform, 10 platform edge, 11 white,
# 12 cactus green, 13 cactus dark, 14 cloud, 15 shadow
BATTLEPAL = [(110, 170, 235), (160, 205, 245), (215, 235, 250), (250, 240, 190),
             (205, 130, 95), (178, 96, 66), (140, 70, 50), (222, 192, 128),
             (196, 160, 96), (232, 208, 150), (170, 132, 84), (255, 255, 255),
             (80, 160, 80), (52, 116, 56), (250, 250, 250), (150, 116, 72)]

def gen_battle_bg():
    im = Image.new('P', (240, 160), 0)
    pal = []
    for c in BATTLEPAL:
        pal += list(c)
    pal += [0] * (768 - len(pal))
    im.putpalette(pal)
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 239, 52), fill=0)
    d.rectangle((0, 53, 239, 84), fill=1)
    d.rectangle((0, 85, 239, 100), fill=2)
    d.ellipse((196, 10, 226, 40), fill=3)  # sun
    d.rectangle((8, 34, 60, 40), fill=14); d.rectangle((90, 22, 132, 27), fill=14)
    d.rectangle((150, 44, 196, 49), fill=14)
    # far mesas
    d.rectangle((0, 78, 70, 100), fill=4); d.rectangle((6, 72, 58, 78), fill=4)
    d.rectangle((168, 74, 239, 100), fill=4); d.rectangle((178, 68, 228, 74), fill=4)
    # near mesa left
    d.rectangle((0, 88, 44, 108), fill=5); d.rectangle((4, 82, 38, 88), fill=5)
    d.line((0, 100, 44, 100), fill=6)
    # ground
    d.rectangle((0, 101, 239, 159), fill=7)
    d.rectangle((0, 101, 239, 106), fill=8)
    # platforms (critter stands)
    d.ellipse((128, 96, 224, 118), fill=9); d.ellipse((128, 96, 224, 118), outline=10)
    d.ellipse((8, 122, 112, 146), fill=9); d.ellipse((8, 122, 112, 146), outline=10)
    # cactus right
    d.rectangle((222, 108, 227, 128), fill=12); d.rectangle((216, 114, 221, 122), fill=12)
    d.rectangle((228, 110, 233, 120), fill=12); d.line((224, 108, 224, 128), fill=13)
    # dedupe tiles
    tiles = {}
    order = []
    tmap = []
    px = im.load()
    for by in range(0, 160, 8):
        for bx in range(0, 240, 8):
            key = bytes(im.crop((bx, by, bx + 8, by + 8)).tobytes())
            if key not in tiles:
                tiles[key] = len(order)
                order.append(key)
            tmap.append(tiles[key])
    tile_im = Image.new('P', (8 * len(order), 8), 0)
    tile_im.putpalette(pal)
    for i, key in enumerate(order):
        t = Image.frombytes('P', (8, 8), key)
        tile_im.paste(t, (i * 8, 0))
    im.convert('RGB').save(os.path.join(OUT, 'battle_preview.png'))
    return tile_im, tmap, len(order)

# ------------------------------------------------------------ title (Mode 3)
def gen_title():
    W, H = 240, 160
    im = Image.new('RGB', (W, H), (0, 0, 0))
    d = ImageDraw.Draw(im)
    top = (46, 26, 84); mid = (198, 92, 66); low = (250, 178, 96)
    for y in range(0, 108):
        t = y / 108
        if t < 0.55:
            c = tuple(int(top[i] + (mid[i] - top[i]) * (t / 0.55)) for i in range(3))
        else:
            c = tuple(int(mid[i] + (low[i] - mid[i]) * ((t - 0.55) / 0.45)) for i in range(3))
        d.line((0, y, W, y), fill=c)
    d.ellipse((188, 66, 224, 102), fill=(252, 226, 150))  # low sun
    d.rectangle((0, 96, 66, 118), fill=(120, 58, 48)); d.rectangle((6, 90, 58, 96), fill=(120, 58, 48))
    d.rectangle((176, 100, 239, 120), fill=(104, 50, 44)); d.rectangle((184, 94, 232, 100), fill=(104, 50, 44))
    d.rectangle((0, 118, 239, 159), fill=(88, 52, 40))
    d.rectangle((0, 118, 239, 121), fill=(64, 38, 32))
    # critters along the bottom
    import gen_critters as gc
    fronts = [gc.DRAWERS[i](False)[1].convert('RGB') for i in range(3)]
    # make palette-0 transparent via mask from the P image
    for i, idx in enumerate((0, 1, 2)):
        pim = gc.DRAWERS[idx](False)[1]
        mask = pim.convert('L').point(lambda v: 255 if v != 0 else 0)
        rgb = pim.convert('RGB')
        im.paste(rgb, (18 + i * 76, 88), mask)
    # title text
    fbig = ImageFont.truetype(FONT, 16)
    txt = Image.new('RGBA', (240, 24), (0, 0, 0, 0))
    td = ImageDraw.Draw(txt)
    td.text((3, 3), 'POCKET', font=fbig, fill=(30, 16, 40, 255))
    td.text((1, 1), 'POCKET', font=fbig, fill=(250, 220, 90, 255))
    im.paste(txt, (52, 8), txt)
    txt2 = Image.new('RGBA', (240, 24), (0, 0, 0, 0))
    td2 = ImageDraw.Draw(txt2)
    td2.text((3, 3), 'POSSE', font=fbig, fill=(30, 16, 40, 255))
    td2.text((1, 1), 'POSSE', font=fbig, fill=(250, 150, 80, 255))
    im.paste(txt2, (70, 30), txt2)
    fsmall = ImageFont.truetype(FONT, 8)
    d.text((66, 148), '(C) 2026 JADE STATIC', font=fsmall, fill=(240, 230, 210))
    im.save(os.path.join(OUT, 'title_preview.png'))
    vals = []
    px = im.load()
    for y in range(H):
        for x in range(W):
            vals.append(rgb555(px[x, y]))
    return vals

# ------------------------------------------------------------ player sprites
# indices: 0 transp, 1 outline, 2 skin, 3 hat, 4 band, 5 shirt, 6 pants, 7 boots,
# 8 white, 9 pupil, 10 hair
PLAYERPAL = [(0, 0, 0), (38, 30, 44), (244, 196, 150), (140, 90, 50), (200, 60, 60),
             (40, 180, 130), (50, 60, 110), (100, 66, 36), (255, 255, 255),
             (20, 20, 30), (90, 60, 30)]
MA_PAL = [(0, 0, 0), (38, 30, 44), (244, 196, 150), (216, 210, 200), (250, 200, 90),
          (232, 120, 160), (110, 70, 90), (100, 66, 36), (255, 255, 255),
          (20, 20, 30), (200, 195, 185)]
PROF_PAL = [(0, 0, 0), (38, 30, 44), (226, 172, 128), (90, 140, 200), (250, 250, 250),
            (240, 240, 235), (70, 70, 80), (60, 50, 44), (255, 255, 255),
            (20, 20, 30), (120, 120, 125)]
PETE_PAL = [(0, 0, 0), (38, 30, 44), (226, 172, 128), (150, 110, 70), (250, 220, 90),
            (96, 122, 60), (70, 58, 44), (100, 66, 36), (255, 255, 255),
            (20, 20, 30), (216, 210, 200)]
BOSS_PAL = [(0, 0, 0), (38, 30, 44), (196, 140, 96), (40, 36, 44), (200, 60, 60),
            (28, 28, 36), (44, 40, 60), (30, 24, 28), (255, 255, 255),
            (20, 20, 30), (60, 54, 50)]

def person(direction, frame):
    im = Image.new('P', (16, 16), 0)
    d = ImageDraw.Draw(im)
    bob = 1 if frame == 2 else 0
    oy = -bob
    # legs (frames: 0 stand, 1 step-left, 2 step-right)
    if direction in ('down', 'up'):
        if frame == 0:
            d.rectangle((4, 12, 6, 14), fill=6); d.rectangle((9, 12, 11, 14), fill=6)
            d.rectangle((4, 14, 6, 15), fill=7); d.rectangle((9, 14, 11, 15), fill=7)
        elif frame == 1:
            d.rectangle((3, 12, 5, 15), fill=6); d.rectangle((3, 15, 5, 15), fill=7)
            d.rectangle((10, 12, 12, 13), fill=6); d.rectangle((10, 13, 12, 14), fill=7)
        else:
            d.rectangle((10, 12, 12, 15), fill=6); d.rectangle((10, 15, 12, 15), fill=7)
            d.rectangle((3, 12, 5, 13), fill=6); d.rectangle((3, 13, 5, 14), fill=7)
    else:  # side: legs stride
        if frame == 0:
            d.rectangle((5, 12, 7, 14), fill=6); d.rectangle((8, 12, 10, 14), fill=6)
            d.rectangle((5, 14, 7, 15), fill=7); d.rectangle((8, 14, 10, 15), fill=7)
        elif frame == 1:
            d.rectangle((3, 12, 5, 14), fill=6); d.rectangle((2, 14, 4, 15), fill=7)
            d.rectangle((9, 12, 11, 13), fill=6); d.rectangle((10, 13, 12, 14), fill=7)
        else:
            d.rectangle((10, 12, 12, 14), fill=6); d.rectangle((11, 14, 13, 15), fill=7)
            d.rectangle((4, 12, 6, 13), fill=6); d.rectangle((3, 13, 5, 14), fill=7)
    # torso
    d.rectangle((4, 8 + oy, 11, 12), fill=5)
    d.rectangle((3, 8 + oy, 4, 11), fill=5)   # arm L
    d.rectangle((11, 8 + oy, 12, 11), fill=5)  # arm R
    d.rectangle((3, 11, 4, 11), fill=2); d.rectangle((11, 11, 12, 11), fill=2)
    if direction == 'down':
        d.rectangle((4, 3 + oy, 11, 8 + oy), fill=2)  # face
        d.point((6, 6 + oy), fill=9); d.point((9, 6 + oy), fill=9)
        d.rectangle((4, 7 + oy, 11, 7 + oy), fill=10)  # chin shadow/hair bottom
        d.rectangle((4, 6 + oy, 4, 7 + oy), fill=10); d.rectangle((11, 6 + oy, 11, 7 + oy), fill=10)
    elif direction == 'up':
        d.rectangle((4, 3 + oy, 11, 8 + oy), fill=10)  # back of head = hair
    else:
        flip = direction == 'left'
        d.rectangle((5, 3 + oy, 10, 8 + oy), fill=2)
        ex = 5 if flip else 10
        d.point((ex, 6 + oy), fill=9)
        hx = (3, 8) if flip else (7, 12)
        d.rectangle((hx[0], 3 + oy, hx[1], 8 + oy), fill=10)
    # hat: brim + crown (all directions)
    d.rectangle((2, 2 + oy, 13, 3 + oy), fill=3)
    d.rectangle((5, 0 + oy, 10, 2 + oy), fill=3)
    d.rectangle((5, 2 + oy, 10, 2 + oy), fill=4)
    if direction == 'right':
        d.rectangle((11, 2 + oy, 13, 3 + oy), fill=3)
    if direction == 'left':
        d.rectangle((2, 2 + oy, 4, 3 + oy), fill=3)
    return im

def gen_player():
    frames = []
    for direction in ('down', 'up', 'left', 'right'):
        for frame in (0, 1, 2):
            frames.append(person(direction, frame))
    sheet = Image.new('P', (16 * len(frames), 16), 0)
    for i, f in enumerate(frames):
        sheet.paste(f, (i * 16, 0))
    sheet.convert('RGB').resize((16 * len(frames) * 4, 64), Image.NEAREST).save(
        os.path.join(OUT, 'player_preview.png'))
    return sheet

def gen_orb_cursor():
    orb = Image.new('P', (16, 16), 0)
    d = ImageDraw.Draw(orb)
    d.ellipse((2, 2, 13, 13), fill=5, outline=1)  # purple body (uses critter pal? own pal below)
    d.rectangle((2, 7, 13, 8), fill=4)            # gold band
    d.ellipse((6, 6, 9, 9), fill=4, outline=1)    # clasp
    d.point((4, 4), fill=8)
    cur = Image.new('P', (8, 8), 0)
    dc = ImageDraw.Draw(cur)
    dc.polygon([(1, 1), (7, 4), (1, 7), (3, 4)], fill=4, outline=1)
    sheet = Image.new('P', (32, 16), 0)
    sheet.paste(orb, (0, 0))
    sheet.paste(cur, (16, 0))
    return sheet

ORBPAL = [(0, 0, 0), (38, 30, 44), (0, 0, 0), (0, 0, 0), (250, 200, 60),
          (140, 90, 220), (0, 0, 0), (0, 0, 0), (255, 255, 255), (0, 0, 0), (0, 0, 0)]

def main():
    out = ["// generated by gen_stage.py - do not edit"]
    bg_im, bg_map, ntiles = gen_battle_bg()
    out.append(emit_pal('battle_pal', BATTLEPAL))
    out.append(emit('battle_tiles', pack_tiles(bg_im)))
    out.append(emit_u16('battle_map', bg_map))
    out.append(f"#define BATTLE_TILES_N {ntiles}")
    title_vals = gen_title()
    out.append(emit_u16('title_bitmap', title_vals))
    sheet = gen_player()
    out.append(emit_pal('player_pal', PLAYERPAL))
    out.append(emit_pal('ma_pal', MA_PAL))
    out.append(emit_pal('prof_pal', PROF_PAL))
    out.append(emit_pal('pete_pal', PETE_PAL))
    out.append(emit_pal('boss_pal', BOSS_PAL))
    out.append(emit('player_tiles', pack_tiles(sheet)))
    oc = gen_orb_cursor()
    out.append(emit_pal('orb_pal', ORBPAL))
    out.append(emit('orb_tiles', pack_tiles(oc)))
    with open(os.path.join(OUT, 'stage.h'), 'w') as f:
        f.write('\n\n'.join(out) + '\n')
    print('stage.h written; battle tiles:', ntiles)

if __name__ == '__main__':
    main()
