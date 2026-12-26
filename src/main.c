// POCKET POSSE - an original parody monster-catcher for GBA.
// All critters, art, names and code are original homebrew work.
#include "gba.h"
#include "../art/critters.h"
#include "../art/gfx.h"
#include "../art/map.h"
#include "../art/stage.h"

// Referenced so emulators detect the save hardware type.
static const char save_id[] __attribute__((used)) = "SRAM_V110";

// ------------------------------------------------------------------ data
enum { T_NORMAL, T_FIRE, T_WATER, T_GRASS };
enum { EFF_NONE, EFF_BURN, EFF_POISON, EFF_DROWSE };
enum { ST_NONE, ST_BURN, ST_POISON, ST_DROWSE };
typedef struct { const char* name; u8 power; u8 type; u8 eff; u8 eff_chance; } Move;
typedef struct {
    const char* name; u8 type;
    u8 hp, atk, def, spd;
    Move moves[4];
    u8 evo;   // species index this one evolves into, or 0xFF
    const char* blurb1; const char* blurb2;
} Species;

#define NSPEC 18
#define EVO_LEVEL 14
#define MV(n, p, t) { n, p, t, EFF_NONE, 0 }
#define MVE(n, p, t, e, c) { n, p, t, e, c }
#define NOMOVE { "", 0, T_NORMAL, EFF_NONE, 0 }

static const Species SPECIES[NSPEC] = {
    { "EMBERCALF",  T_FIRE,   48, 55, 46, 42,
      { MV("HOOF STOMP", 40, T_NORMAL), MVE("EMBER SNORT", 45, T_FIRE, EFF_BURN, 30),
        MVE("COAL KICK", 55, T_FIRE, EFF_BURN, 20), NOMOVE }, 7,
      "A CALF WITH A FLAME TAIL.", "IT SNORTS EMBERS WHEN HAPPY." },
    { "PUDDLEHOUND", T_WATER, 50, 50, 50, 48,
      { MV("BOP", 40, T_NORMAL), MV("SPLASH JET", 45, T_WATER),
        MVE("RAIN NAP", 40, T_WATER, EFF_DROWSE, 30), MV("AQUA FANG", 55, T_WATER) }, 8,
      "A PUP WITH A DROPLET CREST.", "IT HEARS RAIN BEFORE IT FALLS." },
    { "BRAMBLEKIT", T_GRASS,  46, 52, 48, 55,
      { MV("PAW SWIPE", 40, T_NORMAL), MVE("THORN SLAP", 45, T_GRASS, EFF_POISON, 30),
        MVE("SPORE DRIFT", 40, T_GRASS, EFF_POISON, 40), MV("VINE LASH", 55, T_GRASS) }, 9,
      "A KITTEN WITH LEAF EARS.", "IT NAPS IN SUNBEAMS TO GROW." },
    { "DUSTBUNNY",  T_NORMAL, 44, 48, 44, 60,
      { MV("THUMP", 40, T_NORMAL), MV("DUST KICK", 45, T_NORMAL),
        MVE("DUST YAWN", 40, T_NORMAL, EFF_DROWSE, 35), MV("DOUBLE THUMP", 55, T_NORMAL) }, 0xFF,
      "A BUNNY THE COLOUR OF DUST.", "ITS KICKS RAISE WHOLE STORMS." },
    { "CACTOWL",    T_GRASS,  54, 50, 56, 30,
      { MV("PECK", 40, T_NORMAL), MVE("CACTUS TAP", 45, T_GRASS, EFF_POISON, 20),
        MVE("NEEDLE RAIN", 55, T_GRASS, EFF_POISON, 30), MVE("NIGHT HOOT", 40, T_NORMAL, EFF_DROWSE, 30) }, 0xFF,
      "AN OWL THAT GREW SPINES.", "IT BLOOMS ONCE EVERY SPRING." },
    { "YIPSTER",    T_NORMAL, 46, 56, 42, 62,
      { MV("NIP", 40, T_NORMAL), MV("DUST DASH", 45, T_NORMAL),
        MVE("MOON YIP", 40, T_NORMAL, EFF_DROWSE, 25), MV("COYOTE RUSH", 55, T_NORMAL) }, 0xFF,
      "A COYOTE PUP, ALL EARS.", "IT YIPS AT THE MOON ON TIME." },
    { "TUMBLIN",    T_GRASS,  52, 46, 54, 36,
      { MV("ROLL", 40, T_NORMAL), MV("TWIG TOSS", 45, T_GRASS),
        MV("TUMBLE RUSH", 55, T_NORMAL), MVE("SPORE ROLL", 45, T_GRASS, EFF_POISON, 25) }, 0xFF,
      "A TUMBLEWEED THAT WOKE UP.", "IT ROLLS WHERE THE WIND SAYS." },
    { "EMBERBULL",  T_FIRE,   62, 70, 58, 50,
      { MV("BULL RUSH", 55, T_NORMAL), MVE("FLAME HOOF", 60, T_FIRE, EFF_BURN, 30),
        MVE("SEAR SNORT", 50, T_FIRE, EFF_BURN, 40), MV("STAMPEDE", 70, T_NORMAL) }, 0xFF,
      "ITS HORNS CURVE LIKE EMBERS.", "A CHARGE YOU HEAR FOR MILES." },
    { "FLOODHOUND", T_WATER,  64, 64, 62, 56,
      { MV("CHOMP", 55, T_NORMAL), MV("SURGE BITE", 60, T_WATER),
        MVE("TIDAL NAP", 45, T_WATER, EFF_DROWSE, 35), MV("DELUGE", 70, T_WATER) }, 0xFF,
      "ITS TAIL CURLS LIKE A WAVE.", "IT OUTRUNS THE RAIN ITSELF." },
    { "THORNLYNX",  T_GRASS,  58, 68, 58, 70,
      { MV("CLAW", 55, T_NORMAL), MVE("THORN MAUL", 60, T_GRASS, EFF_POISON, 30),
        MVE("BRIAR RUSH", 50, T_GRASS, EFF_POISON, 40), MV("AMBUSH", 70, T_NORMAL) }, 0xFF,
      "A LYNX WITH THORN EARS.", "IT STRIKES BEFORE THE WIND." },
    { "SANDJACK",   T_NORMAL, 50, 58, 46, 72,
      { MV("QUICK KICK", 45, T_NORMAL), MVE("SAND FLING", 45, T_NORMAL, EFF_DROWSE, 25),
        MV("JACK LUNGE", 60, T_NORMAL), MV("EAR SLAP", 40, T_NORMAL) }, 0xFF,
      "EARS LIKE TWO SAILS.", "IT HEARS A COIN DROP AT DUSK." },
    { "DUSTVULTURE", T_NORMAL, 56, 60, 50, 58,
      { MV("TALON", 50, T_NORMAL), MV("GUST SLAP", 55, T_NORMAL),
        MVE("DUST DEVIL", 60, T_NORMAL, EFF_DROWSE, 20), MV("SCAVENGE", 45, T_NORMAL) }, 0xFF,
      "IT CIRCLES THE DESERT ROADS.", "PATIENT AS THE NOON SUN." },
    { "RATTLECOIL", T_GRASS,  54, 62, 52, 48,
      { MVE("COIL BITE", 50, T_NORMAL, EFF_POISON, 30), MVE("RATTLE SHAKE", 45, T_NORMAL, EFF_DROWSE, 30),
        MVE("THORN FANG", 60, T_GRASS, EFF_POISON, 40), MV("CONSTRICT", 55, T_NORMAL) }, 0xFF,
      "A SNAKE WITH A CACTUS CREST.", "ITS RATTLE WARNS YOU ONCE." },
    { "CLIFFKID",   T_NORMAL, 58, 56, 64, 44,
      { MV("HEADBUTT", 55, T_NORMAL), MV("ROCK CHIP", 50, T_NORMAL),
        MV("KID CHARGE", 60, T_NORMAL), MV("SURE STEP", 40, T_NORMAL) }, 0xFF,
      "A GOAT WITH GRANITE HORNS.", "IT CLIMBS WHAT OTHERS FLEE." },
    { "ECHOBAT",    T_NORMAL, 46, 56, 42, 78,
      { MV("WING SLAP", 45, T_NORMAL), MV("ECHO BITE", 50, T_NORMAL),
        MVE("SCREECH", 40, T_NORMAL, EFF_DROWSE, 40), MV("DIVE BOMB", 60, T_NORMAL) }, 0xFF,
      "ITS EARS MAP THE DARK.", "IT SINGS TO THE CAVE WALLS." },
    { "GLOAMMOLE",  T_NORMAL, 60, 58, 60, 30,
      { MV("DIG CLAW", 50, T_NORMAL), MV("GEM TOSS", 55, T_NORMAL),
        MVE("DARK NAP", 40, T_NORMAL, EFF_DROWSE, 40), MV("TUNNEL RUSH", 60, T_NORMAL) }, 0xFF,
      "A GEM GROWS ON ITS BROW.", "IT DIGS TOWARD THE DARK." },
    { "CINDERMOTH", T_FIRE,   48, 60, 44, 66,
      { MVE("EMBER WING", 50, T_FIRE, EFF_BURN, 30), MVE("CINDER DUST", 45, T_FIRE, EFF_BURN, 40),
        MVE("MOTH DANCE", 40, T_NORMAL, EFF_DROWSE, 25), MV("PYRE FLIT", 60, T_FIRE) }, 0xFF,
      "ITS WINGS SHED LIVE EMBERS.", "IT ORBITS ANY FLAME IT FINDS." },
    { "PRAIRIEDOG", T_NORMAL, 52, 54, 50, 52,
      { MV("BURROW BOP", 45, T_NORMAL), MVE("ALARM YIP", 40, T_NORMAL, EFF_DROWSE, 30),
        MV("DIRT FLING", 50, T_NORMAL), MV("POP-UP JAB", 55, T_NORMAL) }, 0xFF,
      "A SENTINEL OF THE GRASS.", "IT YIPS AT EVERY SHADOW." },
};
// encounter tables by zone
static const u8 TOWN_TABLE[5]   = { 3, 4, 5, 6, 17 };
static const u8 DESERT_TABLE[5] = { 10, 11, 12, 13, 17 };
static const u8 CAVE_TABLE[3]   = { 14, 15, 16 };

// critter art lookup
static const unsigned int* const CRIT_TILES[NSPEC * 2] = {
    critter0_front_tiles, critter0_back_tiles, critter1_front_tiles, critter1_back_tiles,
    critter2_front_tiles, critter2_back_tiles, critter3_front_tiles, critter3_back_tiles,
    critter4_front_tiles, critter4_back_tiles, critter5_front_tiles, critter5_back_tiles,
    critter6_front_tiles, critter6_back_tiles, critter7_front_tiles, critter7_back_tiles,
    critter8_front_tiles, critter8_back_tiles, critter9_front_tiles, critter9_back_tiles,
    critter10_front_tiles, critter10_back_tiles, critter11_front_tiles, critter11_back_tiles,
    critter12_front_tiles, critter12_back_tiles, critter13_front_tiles, critter13_back_tiles,
    critter14_front_tiles, critter14_back_tiles, critter15_front_tiles, critter15_back_tiles,
    critter16_front_tiles, critter16_back_tiles, critter17_front_tiles, critter17_back_tiles,
};
static const unsigned short* const CRIT_PALS[NSPEC * 2] = {
    critter0_front_pal, critter0_back_pal, critter1_front_pal, critter1_back_pal,
    critter2_front_pal, critter2_back_pal, critter3_front_pal, critter3_back_pal,
    critter4_front_pal, critter4_back_pal, critter5_front_pal, critter5_back_pal,
    critter6_front_pal, critter6_back_pal, critter7_front_pal, critter7_back_pal,
    critter8_front_pal, critter8_back_pal, critter9_front_pal, critter9_back_pal,
    critter10_front_pal, critter10_back_pal, critter11_front_pal, critter11_back_pal,
    critter12_front_pal, critter12_back_pal, critter13_front_pal, critter13_back_pal,
    critter14_front_pal, critter14_back_pal, critter15_front_pal, critter15_back_pal,
    critter16_front_pal, critter16_back_pal, critter17_front_pal, critter17_back_pal,
};
static const unsigned int* critter_tiles(int sp, int back) { return CRIT_TILES[sp * 2 + back]; }
static const unsigned short* critter_pal(int sp, int back) { return CRIT_PALS[sp * 2 + back]; }
static int mon_nmoves(int sp) {
    int n = 0;
    for (int i = 0; i < 4; i++) if (SPECIES[sp].moves[i].power > 0) n++;
    return n;
}

// ------------------------------------------------------------------ rng
static u32 rng_state = 0x20261225;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 rng_range(u32 n) { return rng() % n; }

// ------------------------------------------------------------------ input
static u16 keys_now, keys_prev;
static void keys_poll(void) {
    keys_prev = keys_now;
    keys_now = ~REG_KEYINPUT & 0x3FF;
}
static int key_hit(u16 k) { return (keys_now & k) && !(keys_prev & k); }
static int key_held(u16 k) { return keys_now & k; }

// ------------------------------------------------------------------ video
#define TEXT_MAP  ((u16*)0x0600F800)   // BG0 screenblock 31
#define BTL_MAP   ((u16*)0x0600F000)   // BG1 screenblock 30
#define WORLD_MAP ((u16*)0x0600C000)   // BG2 screenblocks 24-27
#define TILE_OBJ_BASE ((u32*)0x06010000)

#define OT_ENEMY 0      // 64 tiles
#define OT_MINE  64     // 64 tiles
#define OT_THIRD 128    // 64 tiles
#define OT_PLAYER 192   // 48 tiles
#define OT_ORB   240    // 4 tiles
#define OT_CURSOR 244   // 1 tile

static OAMEntry oam[128];
static void oam_hide_all(void) {
    for (int i = 0; i < 128; i++) { oam[i].attr0 = 0x0200; oam[i].attr1 = 0; oam[i].attr2 = 0; oam[i].fill = 0; }
}
static void oam_push(void) {
    u32* dst = MEM_OAM; u32* src = (u32*)oam;
    for (int i = 0; i < 256; i++) dst[i] = src[i];
}
static void sprite_p(int idx, int x, int y, int size, int tile, int pal, int hflip, int prio);
static void sprite(int idx, int x, int y, int size, int tile, int pal, int hflip) {
    sprite_p(idx, x, y, size, tile, pal, hflip, 0);
}
static void sprite_p(int idx, int x, int y, int size, int tile, int pal, int hflip, int prio) {
    oam[idx].attr0 = (y & 0xFF) | (0 << 13);            // normal, 4bpp
    oam[idx].attr1 = (x & 0x1FF) | (size << 14) | (hflip ? (1 << 12) : 0);
    oam[idx].attr2 = tile | ((prio & 3) << 10) | (pal << 12);
    oam[idx].fill = 0;
}
// sprite sizes for square sprites: 0=8x8 1=16x16 2=32x32 3=64x64

static void load_palettes(void) {
    cpu_copy16(MEM_BG_PAL + 0, text_pal, 16);
    MEM_BG_PAL[0] = 0x76AD;  // backdrop = sky blue (battle sky band is palette index 0 = transparent)
    cpu_copy16(MEM_BG_PAL + 16, bg_pal, 16);
    cpu_copy16(MEM_BG_PAL + 32, battle_pal, 16);
    cpu_copy16(MEM_OBJ_PAL + 1 * 16, pete_pal, 16);
    cpu_copy16(MEM_OBJ_PAL + 2 * 16, boss_pal, 16);
    cpu_copy16(MEM_OBJ_PAL + 3 * 16, player_pal, 16);
    cpu_copy16(MEM_OBJ_PAL + 4 * 16, ma_pal, 16);
    cpu_copy16(MEM_OBJ_PAL + 5 * 16, prof_pal, 16);
    cpu_copy16(MEM_OBJ_PAL + 6 * 16, orb_pal, 16);
    cpu_copy16(MEM_OBJ_PAL + 7 * 16, text_pal, 16);
}
static void load_static_tiles(void) {
    dma_copy32((void*)0x06000000, font_tiles, sizeof(font_tiles) / 4);          // CB0
    dma_copy32((void*)0x06004000, battle_tiles, sizeof(battle_tiles) / 4);      // CB1
    dma_copy32((void*)0x06008000, ow_tiles, sizeof(ow_tiles) / 4);              // CB2
    // battle backdrop tilemap (palette bank 2)
    for (int i = 0; i < 600; i++) BTL_MAP[i] = battle_map[i] | (2 << 12);
    // player sprite tiles need reordering: sheet is 24 blocks wide
    u32* obj = TILE_OBJ_BASE;
    for (int f = 0; f < 12; f++) {
        int srcs[4] = { 2 * f, 2 * f + 1, 24 + 2 * f, 24 + 2 * f + 1 };
        for (int k = 0; k < 4; k++)
            for (int w = 0; w < 8; w++)
                obj[(OT_PLAYER + f * 4 + k) * 8 + w] = player_tiles[srcs[k] * 8 + w];
    }
    // orb (16x16) + cursor out of the orb sheet
    int orb_src[4] = { 0, 1, 4, 5 };
    for (int k = 0; k < 4; k++)
        for (int w = 0; w < 8; w++)
            obj[(OT_ORB + k) * 8 + w] = orb_tiles[orb_src[k] * 8 + w];
    for (int w = 0; w < 8; w++) obj[OT_CURSOR * 8 + w] = orb_tiles[2 * 8 + w];
    // font glyphs for sprite text on the title screen (OBJ tiles 512+, above the Mode 3 bitmap)
    for (int w = 0; w < (int)(sizeof(font_obj_tiles) / 4); w++) obj[512 * 8 + w] = font_obj_tiles[w];
}
static void load_critter_obj(int slot_tile, int sp, int back, int palbank) {
    const unsigned int* t = critter_tiles(sp, back);
    u32* obj = TILE_OBJ_BASE;
    for (int w = 0; w < 512; w++) obj[slot_tile * 8 + w] = t[w];
    cpu_copy16(MEM_OBJ_PAL + palbank * 16, critter_pal(sp, back), 16);
}

// ------------------------------------------------------------------ text
static void text_clear(void) { cpu_fill16(TEXT_MAP, 139, 1024); }
static void tput(int x, int y, int tile) {
    if (x >= 0 && x < 32 && y >= 0 && y < 32) TEXT_MAP[y * 32 + x] = (u16)tile;
}
static void draw_char(int x, int y, char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c < 32 || c > 95) c = ' ';
    tput(x, y, c - 32);
}
static void draw_str(int x, int y, const char* s) {
    while (*s) { draw_char(x, y, *s); x++; s++; }
}
static void draw_int(int x, int y, int v) {
    char buf[8]; int n = 0;
    if (v == 0) { draw_char(x, y, '0'); return; }
    while (v > 0) { buf[n++] = '0' + (v % 10); v /= 10; }
    for (int i = n - 1; i >= 0; i--) draw_char(x++, y, buf[i]);
}
static void draw_box(int x, int y, int w, int h) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            int t = 128;
            if (j == 0 && i == 0) t = 133; else if (j == 0 && i == w - 1) t = 134;
            else if (j == h - 1 && i == 0) t = 135; else if (j == h - 1 && i == w - 1) t = 136;
            else if (j == 0) t = 129; else if (j == h - 1) t = 130;
            else if (i == 0) t = 131; else if (i == w - 1) t = 132;
            tput(x + i, y + j, t);
        }
}
// message box with up to 3 lines; waits for A between pages handled by caller state
static const char* msg_lines[3];
static void show_msg(const char* a, const char* b, const char* c) {
    msg_lines[0] = a; msg_lines[1] = b; msg_lines[2] = c;
    draw_box(0, 13, 30, 7);
    if (a) draw_str(2, 14, a);
    if (b) draw_str(2, 16, b);
    if (c) draw_str(2, 18, c);
}
static void hp_bar(int x, int y, int hp, int maxhp) {
    int filled = maxhp > 0 ? (hp * 10) / maxhp : 0;
    if (hp > 0 && filled == 0) filled = 1;
    draw_str(x, y, "HP");
    for (int i = 0; i < 10; i++) tput(x + 3 + i, y, i < filled ? 138 : 137);
}

// ------------------------------------------------------------------ party
typedef struct { u8 species, level; u16 xp, hp; u8 status; } Member;
static Member party[6];
static int party_n = 0;
static int orbs = 5;
static u8 guide_seen[NSPEC];
static u8 guide_caught[NSPEC];
static int has_badge = 0;

static int mon_maxhp(const Member* m) { return SPECIES[m->species].hp + m->level * 3 + 10; }
static int mon_atk(const Member* m) { return SPECIES[m->species].atk + m->level * 2; }
static int mon_def(const Member* m) { return SPECIES[m->species].def + m->level * 2; }
static int mon_spd(const Member* m) { return SPECIES[m->species].spd + m->level * 2; }
static int xp_next(int level) { return level * level * 4 + 8; }

// ------------------------------------------------------------------ save
// v3 layout: 0-3 magic, 4 party_n, 5 orbs, 6 version, 8..43 member records
// (6 bytes each), 48..51 player pos, 52 badge flag, 53..55 guide seen
// bitmask, 56..58 guide caught bitmask. v2 blobs fail the version check and
// simply start a fresh game (no crash).
#define SAVE_MAGIC0 0x50
#define SAVE_VERSION 3
static void save_game(int px, int py);
static int solid_at_px(int x, int y);
static int load_game(int* px, int* py) {
    if (MEM_SRAM[0] != SAVE_MAGIC0 || MEM_SRAM[1] != 'P' || MEM_SRAM[2] != 'O' || MEM_SRAM[3] != 'S')
        return 0;
    if (MEM_SRAM[6] != SAVE_VERSION) return 0;  // save format version
    party_n = MEM_SRAM[4];
    if (party_n < 1 || party_n > 6) return 0;
    orbs = MEM_SRAM[5];
    if (orbs > 99) orbs = 99;
    int alive = 0;
    for (int i = 0; i < 6; i++) {
        party[i].species = MEM_SRAM[8 + i * 6 + 0];
        party[i].level = MEM_SRAM[8 + i * 6 + 1];
        party[i].xp = MEM_SRAM[8 + i * 6 + 2] | (MEM_SRAM[8 + i * 6 + 3] << 8);
        party[i].hp = MEM_SRAM[8 + i * 6 + 4] | (MEM_SRAM[8 + i * 6 + 5] << 8);
        party[i].status = ST_NONE;
        if (i < party_n) {
            if (party[i].species >= NSPEC || party[i].level < 1 || party[i].level > 100)
                return 0;
            int mh = mon_maxhp(&party[i]);
            if (party[i].hp > mh) party[i].hp = mh;
            if (party[i].hp > 0) alive++;
        }
    }
    if (!alive) return 0;  // a real save always has someone standing (blackout heals)
    int x = MEM_SRAM[48] | (MEM_SRAM[49] << 8);
    int y = MEM_SRAM[50] | (MEM_SRAM[51] << 8);
    if (x > MAP_W * 8 - 16 || y > MAP_H * 8 - 16) return 0;
    // Terrain check (Copilot audit fix 2): never spawn inside a wall or on
    // an NPC tile; a corrupt position falls back to the town spawn with the
    // party intact. Reachable positions always pass: movement itself gates
    // on these same two feet points.
    if (solid_at_px(x + 3, y + 13) || solid_at_px(x + 12, y + 13)) { x = 23 * 8; y = 15 * 8; }
    *px = x;
    *py = y;
    has_badge = MEM_SRAM[52] ? 1 : 0;
    for (int sp = 0; sp < NSPEC; sp++) {
        guide_seen[sp]   = (MEM_SRAM[53 + sp / 8] >> (sp % 8)) & 1;
        guide_caught[sp] = (MEM_SRAM[56 + sp / 8] >> (sp % 8)) & 1;
    }
    return 1;
}
static void save_game(int px, int py) {
    MEM_SRAM[0] = SAVE_MAGIC0; MEM_SRAM[1] = 'P'; MEM_SRAM[2] = 'O'; MEM_SRAM[3] = 'S';
    MEM_SRAM[4] = (u8)party_n; MEM_SRAM[5] = (u8)orbs; MEM_SRAM[6] = SAVE_VERSION;
    for (int i = 0; i < 6; i++) {
        MEM_SRAM[8 + i * 6 + 0] = party[i].species;
        MEM_SRAM[8 + i * 6 + 1] = party[i].level;
        MEM_SRAM[8 + i * 6 + 2] = party[i].xp & 0xFF;
        MEM_SRAM[8 + i * 6 + 3] = (party[i].xp >> 8) & 0xFF;
        MEM_SRAM[8 + i * 6 + 4] = party[i].hp & 0xFF;
        MEM_SRAM[8 + i * 6 + 5] = (party[i].hp >> 8) & 0xFF;
    }
    MEM_SRAM[48] = px & 0xFF; MEM_SRAM[49] = (px >> 8) & 0xFF;
    MEM_SRAM[50] = py & 0xFF; MEM_SRAM[51] = (py >> 8) & 0xFF;
    MEM_SRAM[52] = (u8)has_badge;
    for (int b = 0; b < 3; b++) { MEM_SRAM[53 + b] = 0; MEM_SRAM[56 + b] = 0; }
    for (int sp = 0; sp < NSPEC; sp++) {
        if (guide_seen[sp])   MEM_SRAM[53 + sp / 8] |= (u8)(1 << (sp % 8));
        if (guide_caught[sp]) MEM_SRAM[56 + sp / 8] |= (u8)(1 << (sp % 8));
    }
}

// ------------------------------------------------------------------ overworld
static int pl_x = 23 * 8, pl_y = 15 * 8;   // pixel position (top-left of 16x16 sprite)
static int pl_dir = 0;                      // 0 down 1 up 2 left 3 right
static int pl_frame = 0, pl_anim = 0;
static int cam_x = 0, cam_y = 0;

typedef struct { int tx, ty, pal; const char* line1; const char* line2; int healer; int boss; } NPC;
#define NPCS_N 4
static const NPC NPCS[NPCS_N] = {
    { 24, 14, 4, "HOWDY, HON. YOUR CRITTERS", "LOOK TUCKERED OUT.", 1, 0 },
    { 40, 8, 5, "MIND THE TALL GRASS,", "PARTNER. THINGS POUNCE.", 0, 0 },
    { 52, 14, 1, "PETE'S THE NAME. GOLD?", "NAH. JUST GOOD ROCKS.", 0, 0 },
    { 58, 10, 2, "WELL, WELL. A GREENHORN", "RIDES UP TO MY RANCH.", 0, 1 },
};
static int npc_at_tile(int tx, int ty) {
    for (int i = 0; i < NPCS_N; i++) if (NPCS[i].tx == tx && NPCS[i].ty == ty) return i;
    return -1;
}
static int tile_at(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) return 6;  // tree = solid
    return town_map[ty * MAP_W + tx];
}
static int solid_at_px(int x, int y) {
    int tx = x / 8, ty = y / 8;
    if (tile_solid[tile_at(tx, ty)]) return 1;
    if (npc_at_tile(tx, ty) >= 0) return 1;
    return 0;
}
static void build_world_map(void) {
    // BG2 is 64x64 tiles: SB24 (0-31,0-31) SB25 (32-63,0-31) SB26 (0-31,32-63) SB27
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            u16* base = WORLD_MAP + (x >= 32 ? 1024 : 0) + (y >= 32 ? 2048 : 0);
            base[(y % 32) * 32 + (x % 32)] = town_map[y * MAP_W + x] | (1 << 12);
        }
}
static void world_sprites(void) {
    int frame = pl_dir * 3 + pl_frame;
    sprite(10, pl_x - cam_x, pl_y - cam_y - 4, 1, OT_PLAYER + frame * 4, 3, 0);
    for (int i = 0; i < NPCS_N; i++) {
        int sx = NPCS[i].tx * 8 - cam_x - 4;
        int sy = NPCS[i].ty * 8 - cam_y - 8;
        if (sx < -16 || sx > 240 || sy < -16 || sy > 160) {
            oam[11 + i].attr0 = 0x0200;
        } else {
            sprite(11 + i, sx, sy, 1, OT_PLAYER + 0, NPCS[i].pal, 0);  // down-stand frame
        }
    }
}

// ------------------------------------------------------------------ states
enum { ST_TITLE, ST_INTRO, ST_CHOOSE, ST_WORLD, ST_BATTLE };
int game_state = ST_TITLE;

// ------------------------------------------------------------------ battle
static Member foe;
static int bt_active = 0;
static int bt_phase = 0;
static int bt_cursor = 0;
static int bt_step = 0;
static int bt_first = 0;
static int pending_my_move = 0;
static int disp_hp_mine = 0, disp_hp_foe = 0;
static int bt_result = 0;
static int bt_caught = 0;
static int bt_timer = 0;
static char bt_line1[32];
static int bt_trainer = 0;          // 1 during the Ranch Boss battle
static Member boss_party[3];
static int boss_idx = 0;

enum { BP_INTRO, BP_MENU, BP_MOVES, BP_MSG_WAIT, BP_RESOLVE, BP_CATCH, BP_DONE, BP_EXIT,
       BP_EVOLVE1, BP_EVOLVE2, BP_NEXTFOE, BP_BADGE };

static int bt_after_msg = BP_MENU;

static void make_msg2(char* dst, const char* a, const char* b) {
    int i = 0; while (a[i]) { dst[i] = a[i]; i++; }
    int j = 0; while (b[j]) { dst[i++] = b[j]; j++; } dst[i] = 0;
}
static int type_mult(int move_type, int def_type, int* den) {
    *den = 1;
    if (move_type == T_FIRE && def_type == T_GRASS) return 2;
    if (move_type == T_GRASS && def_type == T_WATER) return 2;
    if (move_type == T_WATER && def_type == T_FIRE) return 2;
    if (move_type == T_FIRE && def_type == T_WATER) { *den = 2; return 1; }
    if (move_type == T_WATER && def_type == T_GRASS) { *den = 2; return 1; }
    if (move_type == T_GRASS && def_type == T_FIRE) { *den = 2; return 1; }
    return 1;
}
static const char* status_tag(int st) {
    if (st == ST_BURN) return "BRN";
    if (st == ST_POISON) return "PSN";
    if (st == ST_DROWSE) return "DRW";
    return 0;
}
static void battle_draw_info(void) {
    draw_box(0, 0, 16, 5);
    draw_str(1, 1, SPECIES[foe.species].name);
    int fldig = foe.level >= 10 ? 2 : 1;
    int flx = 15 - (2 + fldig);  // right-align LV+level so long names never collide
    draw_str(flx, 1, "LV");
    draw_int(flx + 2, 1, foe.level);
    hp_bar(1, 2, disp_hp_foe, mon_maxhp(&foe));
    const char* ft = status_tag(foe.status);
    if (ft) draw_str(1, 3, ft);
    Member* m = &party[bt_active];
    draw_box(14, 7, 16, 5);
    draw_str(15, 8, SPECIES[m->species].name);
    int mdig = m->level >= 10 ? 2 : 1;
    int mlx = 29 - (2 + mdig);
    draw_str(mlx, 8, "LV");
    draw_int(mlx + 2, 8, m->level);
    hp_bar(15, 9, disp_hp_mine, mon_maxhp(m));
    const char* mt = status_tag(m->status);
    if (mt) draw_str(15, 10, mt);
    draw_int(21, 10, disp_hp_mine);
    int hdigits = disp_hp_mine >= 100 ? 3 : disp_hp_mine >= 10 ? 2 : 1;
    draw_char(21 + hdigits, 10, '/');
    draw_int(22 + hdigits, 10, mon_maxhp(m));
}
static void battle_clear_area(void) {
    for (int y = 12; y < 20; y++)
        for (int x = 0; x < 30; x++) tput(x, y, 139);
}
static void battle_msg(const char* a, const char* b) {
    battle_clear_area();
    draw_box(0, 12, 30, 8);
    if (a) draw_str(2, 14, a);
    if (b) draw_str(2, 16, b);
}
static void battle_menu_draw(void) {
    battle_clear_area();
    draw_box(0, 12, 30, 8);
    draw_str(2, 14, "WHAT WILL");
    draw_str(2, 16, SPECIES[party[bt_active].species].name);
    draw_str(2, 18, "DO?");
    draw_box(19, 12, 11, 8);
    draw_str(21, 13, "FIGHT");
    draw_str(21, 15, "SNARE");
    draw_int(27, 15, orbs);
    draw_str(21, 17, "RUN");
    draw_char(20, 13 + bt_cursor * 2, '>');
}
static void battle_moves_draw(void) {
    battle_clear_area();
    draw_box(0, 12, 30, 8);
    const Species* s = &SPECIES[party[bt_active].species];
    // 2x2 grid: index = row*2 + col
    for (int i = 0; i < 4; i++) {
        if (s->moves[i].power == 0) continue;
        int x = (i & 1) ? 18 : 4;
        int y = (i & 2) ? 16 : 14;
        draw_char(x - 2, y, bt_cursor == i ? '>' : ' ');
        draw_str(x, y, s->moves[i].name);
    }
    draw_str(2, 18, "B: BACK");
}
static void battle_common_setup(void) {
    bt_active = 0;
    while (bt_active < party_n && party[bt_active].hp <= 0) bt_active++;
    disp_hp_mine = party[bt_active].hp;
    disp_hp_foe = foe.hp;
    bt_result = 0;
    bt_caught = 0;
    guide_seen[foe.species] = 1;
    load_critter_obj(OT_ENEMY, foe.species, 0, 0);
    load_critter_obj(OT_MINE, party[bt_active].species, 1, 1);
    oam_hide_all();
    text_clear();
    battle_draw_info();
    bt_phase = BP_INTRO;
    REG_DISPCNT &= ~DCNT_BG2;
    REG_DISPCNT |= DCNT_BG1;
    game_state = ST_BATTLE;
}
static void start_battle_ex(const u8* table, int n, int lvl_base, int lvl_span) {
    foe.species = table[rng_range(n)];
    foe.level = lvl_base + (int)rng_range(lvl_span);
    foe.xp = 0;
    foe.hp = mon_maxhp(&foe);
    foe.status = ST_NONE;
    bt_trainer = 0;
    battle_common_setup();
    make_msg2(bt_line1, "A WILD ", SPECIES[foe.species].name);
    battle_msg(bt_line1, "APPEARED!");
}
static void start_boss_battle(void) {
    static const u8 boss_sp[3] = { 5, 10, 7 };       // YIPSTER, SANDJACK, EMBERBULL
    static const u8 boss_lv[3] = { 10, 11, 13 };
    for (int i = 0; i < 3; i++) {
        boss_party[i].species = boss_sp[i];
        boss_party[i].level = boss_lv[i];
        boss_party[i].xp = 0;
        boss_party[i].hp = mon_maxhp(&boss_party[i]);
        boss_party[i].status = ST_NONE;
    }
    boss_idx = 0;
    foe = boss_party[0];
    bt_trainer = 1;
    battle_common_setup();
    battle_msg("RANCH BOSS ROSS", "WANTS TO BATTLE!");
}
static void send_next_foe(void) {
    boss_idx++;
    foe = boss_party[boss_idx];
    foe.hp = mon_maxhp(&foe);
    foe.status = ST_NONE;
    guide_seen[foe.species] = 1;
    load_critter_obj(OT_ENEMY, foe.species, 0, 0);
    disp_hp_foe = foe.hp;
    make_msg2(bt_line1, "ROSS SENT OUT ", SPECIES[foe.species].name);
    int i = 0; while (bt_line1[i]) i++;
    bt_line1[i++] = '!'; bt_line1[i] = 0;
    battle_msg(bt_line1, 0);
    bt_after_msg = BP_MENU;
    bt_phase = BP_MSG_WAIT;
}
static void battle_switch_in(int idx) {
    bt_active = idx;
    load_critter_obj(OT_MINE, party[bt_active].species, 1, 1);
    disp_hp_mine = party[bt_active].hp;
}
static int calc_damage(Member* att, Member* def, int move_idx) {
    const Move* mv = &SPECIES[att->species].moves[move_idx];
    int den;
    int mult = type_mult(mv->type, SPECIES[def->species].type, &den);
    int atk = mon_atk(att);
    if (att->status == ST_BURN) atk /= 2;  // burn halves attack
    int dmg = ((2 * att->level / 5 + 2) * mv->power * atk / mon_def(def)) / 50 + 2;
    dmg = dmg * mult / den;
    dmg = dmg * (85 + (int)rng_range(16)) / 100;
    if (dmg < 1) dmg = 1;
    return dmg;
}
static int move_effective(Member* att, Member* def, int move_idx) {
    int den;
    int mult = type_mult(SPECIES[att->species].moves[move_idx].type,
                         SPECIES[def->species].type, &den);
    if (mult == 2) return 2;
    if (den == 2) return 0;
    return 1;
}
static int rs_attacker, rs_move, rs_timer, rs_stage, rs_dmg, rs_eff;
static int rs_inflict = 0, rs_skip = 0, rs_dot_only = 0;
static void begin_move(int who) {
    Member* att = who ? &foe : &party[bt_active];
    Member* def = who ? &party[bt_active] : &foe;
    rs_attacker = who;
    rs_move = who ? (int)rng_range(mon_nmoves(foe.species)) : pending_my_move;
    rs_dmg = calc_damage(att, def, rs_move);
    rs_eff = move_effective(att, def, rs_move);
    rs_inflict = 0;
    rs_skip = 0;
    if (att->status == ST_DROWSE && rng_range(100) < 40) {
        rs_skip = 1; rs_dmg = 0; rs_eff = 1;  // drowse: chance to lose the turn
        make_msg2(bt_line1, SPECIES[att->species].name, " IS DROWSY...");
        battle_msg(bt_line1, "IT DOZED RIGHT OFF!");
    } else {
        make_msg2(bt_line1, SPECIES[att->species].name, " USED");
        battle_msg(bt_line1, SPECIES[att->species].moves[rs_move].name);
    }
    rs_stage = 0;
    rs_timer = 0;
}
static void resolve_begin_attack(int who) {
    Member* att = who ? &foe : &party[bt_active];
    // burn / poison chip damage lands before the afflicted critter moves
    if ((att->status == ST_BURN || att->status == ST_POISON) && att->hp > 0) {
        int dot = mon_maxhp(att) / 8;
        if (dot < 1) dot = 1;
        int nh = (int)att->hp - dot;  // hp is u16: clamp signed, never wrap
        att->hp = nh < 0 ? 0 : (u16)nh;
        make_msg2(bt_line1, SPECIES[att->species].name, " IS HURT BY");
        battle_msg(bt_line1, att->status == ST_BURN ? "ITS BURN!" : "THE POISON!");
        rs_attacker = who;
        rs_dot_only = att->hp <= 0;
        rs_stage = 20;
        rs_timer = 0;
        return;
    }
    begin_move(who);
}
static void exit_battle(void);
static void battle_end(int result);
static void after_attack(void) {
    if (foe.hp <= 0) {
        battle_msg("THE WILD ONE FAINTED!", 0);
        bt_result = 1;
        bt_phase = BP_MSG_WAIT; bt_after_msg = BP_DONE;
        return;
    }
    if (party[bt_active].hp <= 0) {
        make_msg2(bt_line1, SPECIES[party[bt_active].species].name, " FAINTED!");
        battle_msg(bt_line1, 0);
        bt_result = 3;
        for (int i = 0; i < party_n; i++)
            if (party[i].hp > 0) { bt_result = 4; break; }
        bt_phase = BP_MSG_WAIT; bt_after_msg = BP_DONE;
        return;
    }
    if (bt_step == 0) {
        bt_step = 1;
        resolve_begin_attack(bt_first ^ 1);
        bt_phase = BP_RESOLVE;
    } else {
        bt_cursor = 0;
        battle_menu_draw();
        bt_phase = BP_MENU;
    }
}
static void status_msg(Member* m, int st) {
    make_msg2(bt_line1, SPECIES[m->species].name,
              st == ST_BURN ? " WAS BURNED!" : st == ST_POISON ? " WAS POISONED!" : " GOT DROWSY!");
    battle_msg(bt_line1, 0);
}
static void resolve_update(void) {
    rs_timer++;
    Member* def = rs_attacker ? &party[bt_active] : &foe;
    Member* att = rs_attacker ? &foe : &party[bt_active];
    if (rs_stage == 20 && rs_timer > 55) {  // burn/poison chip message pause
        if (rs_dot_only) { rs_stage = 99; after_attack(); }
        else begin_move(rs_attacker);
    }
    else if (rs_stage == 0 && rs_timer > 45) { rs_stage = 1; rs_timer = 0; }
    else if (rs_stage == 1 && rs_timer > 10) {
        int nh = (int)def->hp - rs_dmg;  // hp is u16: clamp signed, never wrap
        def->hp = nh < 0 ? 0 : (u16)nh;
        // roll for the move's status effect on a standing, clean target
        if (!rs_skip && def->hp > 0 && def->status == ST_NONE) {
            const Move* mv = &SPECIES[att->species].moves[rs_move];
            if (mv->eff && (int)rng_range(100) < mv->eff_chance) {
                def->status = (u8)mv->eff;
                rs_inflict = mv->eff;
            }
        }
        rs_stage = 2; rs_timer = 0;
    } else if (rs_stage == 2 && rs_timer > 25) {
        if (rs_eff == 2) { battle_msg("IT'S SUPER EFFECTIVE!", 0); rs_stage = 3; rs_timer = 0; }
        else if (rs_eff == 0) { battle_msg("IT'S NOT VERY EFFECTIVE...", 0); rs_stage = 3; rs_timer = 0; }
        else if (rs_inflict) { status_msg(def, rs_inflict); rs_inflict = 0; rs_stage = 3; rs_timer = 0; }
        else rs_stage = 4;
    } else if (rs_stage == 3 && rs_timer > 40) {
        if (rs_inflict) { status_msg(def, rs_inflict); rs_inflict = 0; rs_timer = 0; }
        else rs_stage = 4;
    } else if (rs_stage == 4) {
        after_attack();
    }
}
static int award_xp(void) {
    Member* m = &party[bt_active];
    int gain = foe.level * 6 + 4;
    m->xp += gain;
    int leveled = 0;
    while (m->level < 100 && m->xp >= xp_next(m->level)) {
        m->xp -= xp_next(m->level);
        int oldmax = mon_maxhp(m);
        m->level++;
        m->hp += mon_maxhp(m) - oldmax;
        leveled = 1;
    }
    // Level cap (Copilot audit fix 1): at 100 no XP stays banked, so xp can
    // never wrap u16 or push a member past the loader's level<=100 check.
    if (m->level >= 100) m->xp = 0;
    return leveled;
}
static void exit_battle(void) {
    for (int i = 0; i < party_n; i++) party[i].status = ST_NONE;  // statuses clear after battle
    foe.status = ST_NONE;
    bt_trainer = 0;
    oam_hide_all();
    text_clear();
    load_palettes();  // battle overwrote OBJ palette banks 0-2 (NPC banks live there)
    REG_DISPCNT |= DCNT_BG2;
    REG_DISPCNT &= ~DCNT_BG1;
    save_game(pl_x, pl_y);
    game_state = ST_WORLD;
}
// what follows a won fight: next boss critter, the badge, or leaving
static int post_win_next(void) {
    if (bt_trainer && boss_idx < 2) return BP_NEXTFOE;
    if (bt_trainer && boss_idx == 2) return BP_BADGE;
    return BP_EXIT;
}
static void battle_end(int result) {
    if (result == 1) {
        if (bt_caught) { exit_battle(); return; }
        Member* m = &party[bt_active];
        int leveled = award_xp();
        int evo = SPECIES[m->species].evo != 0xFF && m->level >= EVO_LEVEL;
        if (leveled) {
            make_msg2(bt_line1, SPECIES[m->species].name, " GREW TO LV");
            int i = 0; while (bt_line1[i]) i++;
            if (m->level >= 10) bt_line1[i++] = '0' + m->level / 10;
            bt_line1[i++] = '0' + m->level % 10;
            bt_line1[i++] = '!'; bt_line1[i] = 0;
            battle_msg(bt_line1, 0);
            bt_phase = BP_MSG_WAIT;
            bt_after_msg = evo ? BP_EVOLVE1 : post_win_next();
            return;
        }
        if (evo) {
            make_msg2(bt_line1, "WHAT? ", SPECIES[m->species].name);
            int i = 0; while (bt_line1[i]) i++;
            const char* s = " IS EVOLVING!";
            int j = 0; while (s[j]) bt_line1[i++] = s[j++];
            bt_line1[i] = 0;
            battle_msg(bt_line1, 0);
            bt_phase = BP_MSG_WAIT; bt_after_msg = BP_EVOLVE2;
            return;
        }
        int nxt = post_win_next();
        if (nxt == BP_NEXTFOE) send_next_foe();
        else if (nxt == BP_BADGE) {
            has_badge = 1;
            battle_msg("RANCH BADGE EARNED!", "ROSS TIPS HIS HAT TO YOU.");
            bt_phase = BP_MSG_WAIT; bt_after_msg = BP_EXIT;
        } else exit_battle();
    } else if (result == 2) {
        exit_battle();
    } else if (result == 3) {
        for (int i = 0; i < party_n; i++) party[i].hp = mon_maxhp(&party[i]);
        pl_x = 23 * 8; pl_y = 15 * 8; pl_dir = 1;
        battle_msg("YOU BLACKED OUT!", "MA PATCHED EVERYONE UP.");
        bt_phase = BP_MSG_WAIT; bt_after_msg = BP_EXIT;
    } else if (result == 4) {
        int idx = 0;
        while (idx < party_n && party[idx].hp <= 0) idx++;
        battle_switch_in(idx);
        make_msg2(bt_line1, "GO, ", SPECIES[party[idx].species].name);
        int i = 0; while (bt_line1[i]) i++;
        bt_line1[i++] = '!'; bt_line1[i] = 0;
        battle_msg(bt_line1, 0);
        bt_phase = BP_MSG_WAIT; bt_after_msg = BP_MENU;
    }
}
static void apply_evolution(void) {
    Member* m = &party[bt_active];
    char old_name[16];
    int i = 0;
    while (SPECIES[m->species].name[i]) { old_name[i] = SPECIES[m->species].name[i]; i++; }
    old_name[i] = 0;
    int oldmax = mon_maxhp(m);
    m->species = SPECIES[m->species].evo;
    m->hp += mon_maxhp(m) - oldmax;
    if (m->hp > mon_maxhp(m)) m->hp = mon_maxhp(m);
    m->status = ST_NONE;
    guide_seen[m->species] = 1;
    guide_caught[m->species] = 1;
    load_critter_obj(OT_MINE, m->species, 1, 1);
    disp_hp_mine = m->hp;
    make_msg2(bt_line1, old_name, " EVOLVED INTO");
    char l2[32];
    make_msg2(l2, SPECIES[m->species].name, "!");
    battle_msg(bt_line1, l2);
}
static void battle_update(void) {
    if (disp_hp_mine < party[bt_active].hp) disp_hp_mine++;
    if (disp_hp_mine > party[bt_active].hp) disp_hp_mine--;
    if (disp_hp_foe < foe.hp) disp_hp_foe++;
    if (disp_hp_foe > foe.hp) disp_hp_foe--;
    battle_draw_info();
    int ex = 164, ey = 36, mx = 26, my = 60;
    if (bt_phase == BP_RESOLVE) {
        if (rs_stage == 1) { if (rs_attacker == 0) mx += 6; else ex -= 6; }
        if (rs_stage == 2 && (rs_timer & 2)) { if (rs_attacker == 0) ex = 250; else mx = 250; }
    }
    if (bt_phase == BP_CATCH && bt_step >= 2) ex = 250;
    sprite_p(0, ex, ey, 3, OT_ENEMY, 0, 0, 1);
    sprite_p(1, mx, my, 3, OT_MINE, 1, 0, 1);
    if (bt_phase == BP_CATCH) {
        int ox, oy;
        if (bt_step == 0) { ox = 60; oy = 110; }
        else if (bt_step == 1) {
            int t = bt_timer; if (t > 20) t = 20;
            ox = 60 + (170 - 60) * t / 20;
            oy = 110 - (30 * t / 20) + (t * t) / 14;
        } else {
            ox = 170 + ((bt_timer & 8) ? 2 : 0);
            oy = 92;
        }
        sprite_p(2, ox, oy, 1, OT_ORB, 6, 0, 1);
    }
    switch (bt_phase) {
    case BP_INTRO:
        if (key_hit(KEY_A) || key_hit(KEY_B) || key_hit(KEY_START)) {
            bt_cursor = 0;
            battle_menu_draw();
            bt_phase = BP_MENU;
        }
        break;
    case BP_MENU:
        if (key_hit(KEY_UP)) { bt_cursor = (bt_cursor + 2) % 3; battle_menu_draw(); }
        if (key_hit(KEY_DOWN)) { bt_cursor = (bt_cursor + 1) % 3; battle_menu_draw(); }
        if (key_hit(KEY_A)) {
            if (bt_cursor == 0) { bt_cursor = 0; battle_moves_draw(); bt_phase = BP_MOVES; }
            else if (bt_cursor == 1) {
                if (bt_trainer) {
                    battle_msg("CAN'T SNARE A PARTNERED", "CRITTER, PARTNER.");
                    bt_phase = BP_MSG_WAIT; bt_after_msg = BP_MENU;
                } else if (orbs <= 0) {
                    battle_msg("NO SNARE ORBS LEFT!", "PROF. SAGE HANDS THEM OUT.");
                    bt_phase = BP_MSG_WAIT; bt_after_msg = BP_MENU;
                } else {
                    orbs--;
                    battle_msg("YOU TOSSED A SNARE ORB!", 0);
                    bt_phase = BP_CATCH; bt_step = 0; bt_timer = 0;
                }
            } else {
                if (bt_trainer) {
                    battle_msg("CAN'T RUN FROM", "THE RANCH BOSS!");
                    bt_phase = BP_MSG_WAIT; bt_after_msg = BP_MENU;
                } else if (rng_range(100) < 60) {
                    battle_msg("GOT AWAY SAFELY!", 0);
                    bt_result = 2; bt_phase = BP_MSG_WAIT; bt_after_msg = BP_DONE;
                } else {
                    battle_msg("CAN'T ESCAPE!", 0);
                    bt_step = 1; bt_first = 1;
                    bt_phase = BP_MSG_WAIT; bt_after_msg = BP_RESOLVE;
                }
            }
        }
        break;
    case BP_MOVES:
        if (key_hit(KEY_UP) || key_hit(KEY_DOWN)) {
            int t = bt_cursor ^ 2;
            if (t < mon_nmoves(party[bt_active].species)) bt_cursor = t;
            battle_moves_draw();
        }
        if (key_hit(KEY_LEFT) || key_hit(KEY_RIGHT)) {
            int t = bt_cursor ^ 1;
            if (t < mon_nmoves(party[bt_active].species)) bt_cursor = t;
            battle_moves_draw();
        }
        if (key_hit(KEY_B)) { bt_cursor = 0; battle_menu_draw(); bt_phase = BP_MENU; }
        if (key_hit(KEY_A)) {
            pending_my_move = bt_cursor;
            bt_first = mon_spd(&party[bt_active]) >= mon_spd(&foe) ? 0 : 1;
            if (rng_range(100) < 8) bt_first ^= 1;
            bt_step = 0;
            resolve_begin_attack(bt_first);
            bt_phase = BP_RESOLVE;
        }
        break;
    case BP_RESOLVE:
        resolve_update();
        break;
    case BP_MSG_WAIT:
        if (key_hit(KEY_A) || key_hit(KEY_B) || key_hit(KEY_START)) {
            if (bt_after_msg == BP_MENU) { bt_cursor = 0; battle_menu_draw(); bt_phase = BP_MENU; }
            else if (bt_after_msg == BP_RESOLVE) { resolve_begin_attack(1); bt_phase = BP_RESOLVE; }
            else if (bt_after_msg == BP_DONE) bt_phase = BP_DONE;
            else if (bt_after_msg == BP_EXIT) exit_battle();
            else if (bt_after_msg == BP_EVOLVE1) {
                Member* m = &party[bt_active];
                make_msg2(bt_line1, "WHAT? ", SPECIES[m->species].name);
                int i = 0; while (bt_line1[i]) i++;
                const char* s = " IS EVOLVING!";
                int j = 0; while (s[j]) bt_line1[i++] = s[j++];
                bt_line1[i] = 0;
                battle_msg(bt_line1, 0);
                bt_after_msg = BP_EVOLVE2;
            }
            else if (bt_after_msg == BP_EVOLVE2) {
                apply_evolution();
                bt_after_msg = post_win_next();
            }
            else if (bt_after_msg == BP_NEXTFOE) send_next_foe();
            else if (bt_after_msg == BP_BADGE) {
                has_badge = 1;
                battle_msg("RANCH BADGE EARNED!", "ROSS TIPS HIS HAT TO YOU.");
                bt_after_msg = BP_EXIT;
            }
        }
        break;
    case BP_CATCH:
        bt_timer++;
        if (bt_step == 0 && bt_timer > 30) { bt_step = 1; bt_timer = 0; }
        else if (bt_step == 1 && bt_timer > 22) { bt_step = 2; bt_timer = 0; }
        else if (bt_step == 2 && bt_timer > 90) {
            int missing = mon_maxhp(&foe) - foe.hp;
            int chance = 30 + (missing * 55) / mon_maxhp(&foe);
            if ((int)rng_range(100) < chance) {
                guide_caught[foe.species] = 1;
                make_msg2(bt_line1, "GOTCHA! ", SPECIES[foe.species].name);
                if (party_n < 6) {
                    party[party_n] = foe;
                    party_n++;
                    battle_msg(bt_line1, "WAS SNARED!");
                } else {
                    battle_msg(bt_line1, "POSSE FULL - SENT TO PROF.");
                }
                bt_caught = 1;
                bt_result = 1; bt_phase = BP_MSG_WAIT; bt_after_msg = BP_DONE;
            } else {
                battle_msg("OH NO! IT BROKE FREE!", 0);
                bt_step = 1; bt_first = 1;
                bt_phase = BP_MSG_WAIT; bt_after_msg = BP_RESOLVE;
            }
        }
        break;
    case BP_DONE:
        battle_end(bt_result);
        break;
    }
}

// ------------------------------------------------------------------ dialogue (world)
static int dlg_id = 0;   // 0 none
static void dlg_show(const char* a, const char* b, const char* c) {
    text_clear();
    show_msg(a, b, c);
}
static void dlg_close(void) {
    dlg_id = 0;
    text_clear();
}
static void dlg_advance(void) {
    switch (dlg_id) {
    case 1:  // Ma, page 1 -> heal -> page 2
        for (int i = 0; i < party_n; i++) party[i].hp = mon_maxhp(&party[i]);
        dlg_id = 2;
        dlg_show("THERE. ALL PATCHED UP.", "NOW GO GET 'EM, HON.", 0);
        save_game(pl_x, pl_y);
        break;
    case 3:  // Prof, page 1 -> maybe orbs
        if (orbs <= 0) {
            orbs = 5;
            dlg_id = 4;
            dlg_show("FRESH OUT OF SNARE ORBS?", "TAKE FIVE OF MINE.", "NO CHARGE, PARTNER.");
            save_game(pl_x, pl_y);
        } else dlg_close();
        break;
    case 31:  // Boss Ross, page 1 -> page 2
        dlg_id = 32;
        dlg_show("I'M ROSS. BEAT MY THREE", "AND THE BADGE IS YOURS.", "NO RUNNIN'. NO SNARES.");
        break;
    case 32:  // Boss Ross, page 2 -> battle
        dlg_close();
        start_boss_battle();
        break;
    default:
        dlg_close();
        break;
    }
}
static const char* sign_text(int tx, int ty, const char** b) {
    if (tx == 22 && ty == 14) { *b = "HEALING INSIDE. FREE."; return "REST HOUSE"; }
    if (tx == 32 && ty == 28) { *b = "NO DIVING. SERIOUSLY."; return "POSSE POND"; }
    if (tx == 49 && ty == 15) { *b = "BADGE AWAITS THE BOLD."; return "EAST: ROSS RANCH."; }
    if (tx == 48 && ty == 31) { *b = "DARK. WATCH YOUR STEP."; return "ECHO CAVE"; }
    *b = "CRITTERS MAY POUNCE."; return "TALL GRASS AHEAD.";
}

// ------------------------------------------------------------------ world update
static int last_tile_x = -1, last_tile_y = -1;
static int pl_anim_t = 0;
// ------------------------------------------------------------------ field guide
static void guide_draw(void) {
    text_clear();
    oam_hide_all();  // full-screen page: world sprites stay out of the way
    draw_box(0, 0, 30, 20);
    draw_str(2, 1, "FIELD GUIDE");
    int seen = 0, caught = 0;
    for (int sp = 0; sp < NSPEC; sp++) {
        if (guide_seen[sp]) seen++;
        if (guide_caught[sp]) caught++;
    }
    draw_str(16, 1, "SEEN");
    draw_int(21, 1, seen);
    draw_str(23, 1, "GOT");
    draw_int(27, 1, caught);
    for (int sp = 0; sp < NSPEC; sp++) {
        int x = sp < 9 ? 2 : 16;
        int y = 2 + (sp % 9) * 2;
        if (guide_caught[sp]) tput(x, y, 138);       // jade block = caught
        else if (guide_seen[sp]) tput(x, y, 137);    // white block = seen only
        if (guide_seen[sp]) draw_str(x + 2, y, SPECIES[sp].name);
        else draw_str(x + 2, y, "----------");
    }
}

static void world_update(void) {
    if (dlg_id) {
        if (dlg_id == 6) {  // posse summary: A opens the Field Guide, B closes
            if (key_hit(KEY_A)) { dlg_id = 20; guide_draw(); }
            else if (key_hit(KEY_B) || key_hit(KEY_START)) dlg_close();
        } else if (dlg_id == 20) {  // Field Guide: any button closes
            if (key_hit(KEY_A) || key_hit(KEY_B) || key_hit(KEY_START)) dlg_close();
        } else if (key_hit(KEY_A) || key_hit(KEY_B)) dlg_advance();
        if (game_state == ST_WORLD && dlg_id != 20) world_sprites();
        return;
    }
    int spd = key_held(KEY_B) ? 4 : 2;  // hold B to run
    int dx = 0, dy = 0;
    if (key_held(KEY_LEFT)) { dx = -spd; pl_dir = 2; }
    else if (key_held(KEY_RIGHT)) { dx = spd; pl_dir = 3; }
    else if (key_held(KEY_UP)) { dy = -spd; pl_dir = 1; }
    else if (key_held(KEY_DOWN)) { dy = spd; pl_dir = 0; }
    int moving = (dx || dy);
    if (dx) {
        int nx = pl_x + dx;
        if (!solid_at_px(nx + 3, pl_y + 13) && !solid_at_px(nx + 12, pl_y + 13)) pl_x = nx;
    }
    if (dy) {
        int ny = pl_y + dy;
        if (!solid_at_px(pl_x + 3, ny + 13) && !solid_at_px(pl_x + 12, ny + 13)) pl_y = ny;
    }
    if (moving) {
        pl_anim_t++;
        if (pl_anim_t >= 7) { pl_anim_t = 0; pl_frame = (pl_frame == 1) ? 2 : 1; }
    } else pl_frame = 0;
    // camera
    cam_x = pl_x + 8 - 120; if (cam_x < 0) cam_x = 0; if (cam_x > MAP_W * 8 - 240) cam_x = MAP_W * 8 - 240;
    cam_y = pl_y + 8 - 80; if (cam_y < 0) cam_y = 0; if (cam_y > MAP_H * 8 - 160) cam_y = MAP_H * 8 - 160;
    REG_BG2HOFS = (u16)cam_x;
    REG_BG2VOFS = (u16)cam_y;
    // encounters on entering a new tile; the tile picks the zone's table
    int ftx = (pl_x + 8) / 8, fty = (pl_y + 14) / 8;
    if ((ftx != last_tile_x || fty != last_tile_y)) {
        last_tile_x = ftx; last_tile_y = fty;
        if (moving && party_n > 0) {
            int t = tile_at(ftx, fty);
            if (tile_grass[t] && rng_range(10) == 0) {
                if (t == 26 || t == 27) start_battle_ex(DESERT_TABLE, 5, 5, 4);
                else start_battle_ex(TOWN_TABLE, 5, 2, 3);
                return;
            }
            if (t == 29 && rng_range(16) == 0) {  // Echo Cave floor
                start_battle_ex(CAVE_TABLE, 3, 6, 4);
                return;
            }
        }
    }
    // interact
    if (key_hit(KEY_A)) {
        int tx = ftx, ty = fty;
        if (pl_dir == 0) ty++; else if (pl_dir == 1) ty--;
        else if (pl_dir == 2) tx--; else tx++;
        int ni = npc_at_tile(tx, ty);
        if (ni == 0) { dlg_id = 1; dlg_show(NPCS[0].line1, NPCS[0].line2, "ONE NAP, COMING UP."); }
        else if (ni == 1) { dlg_id = 3; dlg_show(NPCS[1].line1, NPCS[1].line2, 0); }
        else if (ni == 2) { dlg_id = 7; dlg_show(NPCS[2].line1, NPCS[2].line2, "ECHO CAVE HUMS AT NIGHT."); }
        else if (ni == 3) {
            if (has_badge) { dlg_id = 30; dlg_show("THAT BADGE LOOKS GOOD", "ON YOU, PARTNER.", 0); }
            else { dlg_id = 31; dlg_show(NPCS[3].line1, NPCS[3].line2, 0); }
        }
        else if (tile_at(tx, ty) == 22) {
            const char* b;
            const char* a = sign_text(tx, ty, &b);
            dlg_id = 5;
            dlg_show(a, b, 0);
        }
    }
    if (key_hit(KEY_START)) {
        char l1[32], l2[32];
        Member* m = &party[0];
        make_msg2(l1, SPECIES[m->species].name, "  LV");
        int i = 0; while (l1[i]) i++;
        if (m->level >= 10) l1[i++] = '0' + m->level / 10;
        l1[i++] = '0' + m->level % 10; l1[i] = 0;
        make_msg2(l2, "POSSE: ", "");
        i = 0; while (l2[i]) i++;
        l2[i++] = '0' + party_n;
        const char* s = "  ORBS: ";
        int j = 0; while (s[j]) l2[i++] = s[j++];
        if (orbs >= 10) l2[i++] = '0' + orbs / 10;
        l2[i++] = '0' + orbs % 10; l2[i] = 0;
        dlg_id = 6;
        dlg_show(l1, l2, has_badge ? "A: GUIDE  *RANCH BADGE*" : "A: FIELD GUIDE");
    }
    world_sprites();
}

// ------------------------------------------------------------------ intro + choice
static int intro_page = 0;
static void intro_update(void) {
    if (key_hit(KEY_A) || key_hit(KEY_B) || key_hit(KEY_START)) {
        intro_page++;
        text_clear();
        if (intro_page == 1) show_msg("THIS HERE'S POSSE VALLEY.", "CRITTERS ROAM THE TALL", "GRASS, WILD AS THE WIND.");
        else if (intro_page == 2) show_msg("YOU'LL NEED ONE TO RIDE", "WITH YOU. PICK A PARTNER.", 0);
        else {
            // to choice: load the three starters
            load_critter_obj(OT_ENEMY, 0, 0, 0);
            load_critter_obj(OT_MINE, 1, 0, 1);
            load_critter_obj(OT_THIRD, 2, 0, 2);
            game_state = ST_CHOOSE;
        }
    }
}
static int choose_sel = 0, choose_dirty = 1, choose_confirm = 0;
static const char* TYPE_NAMES[4] = { "NORMAL", "FIRE", "WATER", "GRASS" };
static void choose_update(void) {
    sprite(0, 16, 52, 3, OT_ENEMY, 0, 0);
    sprite(1, 88, 52, 3, OT_MINE, 1, 0);
    sprite(2, 160, 52, 3, OT_THIRD, 2, 0);
    if (choose_confirm) {
        if (key_hit(KEY_A) || key_hit(KEY_B) || key_hit(KEY_START)) {
            party[0].species = (u8)choose_sel;
            party[0].level = 5;
            party[0].xp = 0;
            party[0].hp = mon_maxhp(&party[0]);
            party[0].status = ST_NONE;
            party_n = 1;
            orbs = 5;
            guide_seen[choose_sel] = 1;
            guide_caught[choose_sel] = 1;
            oam_hide_all();
            text_clear();
            load_palettes();  // the choice screen overwrote NPC palette banks 1-2
            REG_DISPCNT |= DCNT_BG2;
            REG_DISPCNT &= ~DCNT_BG1;
            save_game(pl_x, pl_y);
            game_state = ST_WORLD;
        }
        return;
    }
    if (key_hit(KEY_LEFT)) { choose_sel = (choose_sel + 2) % 3; choose_dirty = 1; }
    if (key_hit(KEY_RIGHT)) { choose_sel = (choose_sel + 1) % 3; choose_dirty = 1; }
    if (choose_dirty) {
        choose_dirty = 0;
        text_clear();
        const Species* s = &SPECIES[choose_sel];
        char l1[32];
        make_msg2(l1, s->name, " - ");
        int i = 0; while (l1[i]) i++;
        const char* t = TYPE_NAMES[s->type];
        int j = 0; while (t[j]) l1[i++] = t[j++];
        l1[i] = 0;
        draw_char(5 + choose_sel * 9, 5, 'V');
        show_msg(l1, s->blurb1, s->blurb2);
    }
    if (key_hit(KEY_A)) {
        choose_confirm = 1;
        text_clear();
        char l1[32];
        make_msg2(l1, SPECIES[choose_sel].name, " JOINS");
        show_msg(l1, "YOUR POSSE!", 0);
    }
}

// ------------------------------------------------------------------ title + main
static u32 frame_count = 0;
static void title_sprites(void) {
    const char* s = "PRESS START";
    int visible = ((frame_count >> 5) & 1) == 0;
    for (int i = 0; s[i]; i++) {
        if (!visible) { oam[20 + i].attr0 = 0x0200; continue; }
        sprite(20 + i, 76 + i * 8, 126, 0, 512 + (s[i] - 32), 7, 0);
    }
}
static void setup_mode0(int with_world) {
    load_palettes();
    load_static_tiles();
    build_world_map();
    text_clear();
    REG_BG0CNT = BGCNT(0, 31, 0, 0);
    REG_BG1CNT = BGCNT(1, 30, 2, 0);
    REG_BG2CNT = BGCNT(2, 24, 3, 3);
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_OBJ | DCNT_OBJ_1D |
                  (with_world ? DCNT_BG2 : DCNT_BG1);
}
int main(void) {
    // Title: Mode 3 bitmap. Font glyphs go to OBJ tiles 512+ (past the bitmap).
    oam_hide_all();
    {
        u32* obj = TILE_OBJ_BASE;
        for (int w = 0; w < (int)(sizeof(font_obj_tiles) / 4); w++) obj[512 * 8 + w] = font_obj_tiles[w];
        cpu_copy16(MEM_OBJ_PAL + 7 * 16, text_pal, 16);
        cpu_copy16((void*)0x06000000, title_bitmap, 240 * 160);
    }
    REG_DISPCNT = DCNT_MODE3 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D;
    game_state = ST_TITLE;
    int started = 0;
    while (1) {
        keys_poll();
        frame_count++;
        switch (game_state) {
        case ST_TITLE:
            title_sprites();
            if (key_hit(KEY_START) || key_hit(KEY_A)) {
                rng_state ^= REG_VCOUNT ^ (frame_count * 2654435761u);
                if (!rng_state) rng_state = 0x1234567;
                int sx, sy;
                int have_save = load_game(&sx, &sy);
                if (have_save) { pl_x = sx; pl_y = sy; }
                oam_hide_all();
                setup_mode0(have_save);
                if (have_save) {
                    game_state = ST_WORLD;
                } else {
                    intro_page = 0;
                    text_clear();
                    show_msg("HOWDY, PARTNER.", "NAME'S PROF. SAGE.", 0);
                    game_state = ST_INTRO;
                }
                started = 1;
            }
            break;
        case ST_INTRO: intro_update(); break;
        case ST_CHOOSE: choose_update(); break;
        case ST_WORLD: world_update(); break;
        case ST_BATTLE: battle_update(); break;
        }
        (void)started;
        vblank_wait();
        oam_push();
    }
    return 0;
}
