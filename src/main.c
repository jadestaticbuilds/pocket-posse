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
typedef struct { const char* name; u8 power; u8 type; } Move;
typedef struct {
    const char* name; u8 type;
    u8 hp, atk, def, spd;
    Move moves[2];
    const char* blurb1; const char* blurb2;
} Species;

static const Species SPECIES[7] = {
    { "EMBERCALF",  T_FIRE,   48, 55, 46, 42,
      {{"HOOF STOMP", 40, T_NORMAL}, {"EMBER SNORT", 45, T_FIRE}},
      "A CALF WITH A FLAME TAIL.", "IT SNORTS EMBERS WHEN HAPPY." },
    { "PUDDLEHOUND", T_WATER, 50, 50, 50, 48,
      {{"BOP", 40, T_NORMAL}, {"SPLASH JET", 45, T_WATER}},
      "A PUP WITH A DROPLET CREST.", "IT HEARS RAIN BEFORE IT FALLS." },
    { "BRAMBLEKIT", T_GRASS,  46, 52, 48, 55,
      {{"PAW SWIPE", 40, T_NORMAL}, {"THORN SLAP", 45, T_GRASS}},
      "A KITTEN WITH LEAF EARS.", "IT NAPS IN SUNBEAMS TO GROW." },
    { "DUSTBUNNY",  T_NORMAL, 44, 48, 44, 60,
      {{"THUMP", 40, T_NORMAL}, {"DUST KICK", 45, T_NORMAL}},
      "A BUNNY THE COLOUR OF DUST.", "ITS KICKS RAISE WHOLE STORMS." },
    { "CACTOWL",    T_GRASS,  54, 50, 56, 30,
      {{"PECK", 40, T_NORMAL}, {"CACTUS TAP", 45, T_GRASS}},
      "AN OWL THAT GREW SPINES.", "IT BLOOMS ONCE EVERY SPRING." },
    { "YIPSTER",    T_NORMAL, 46, 56, 42, 62,
      {{"NIP", 40, T_NORMAL}, {"DUST DASH", 45, T_NORMAL}},
      "A COYOTE PUP, ALL EARS.", "IT YIPS AT THE MOON ON TIME." },
    { "TUMBLIN",    T_GRASS,  52, 46, 54, 36,
      {{"ROLL", 40, T_NORMAL}, {"TWIG TOSS", 45, T_GRASS}},
      "A TUMBLEWEED THAT WOKE UP.", "IT ROLLS WHERE THE WIND SAYS." },
};
static const u8 WILD_TABLE[4] = { 3, 4, 5, 6 };

// critter art lookup
static const unsigned int* critter_tiles(int sp, int back) {
    switch (sp * 2 + back) {
        case 0: return critter0_front_tiles; case 1: return critter0_back_tiles;
        case 2: return critter1_front_tiles; case 3: return critter1_back_tiles;
        case 4: return critter2_front_tiles; case 5: return critter2_back_tiles;
        case 6: return critter3_front_tiles; case 7: return critter3_back_tiles;
        case 8: return critter4_front_tiles; case 9: return critter4_back_tiles;
        case 10: return critter5_front_tiles; case 11: return critter5_back_tiles;
        case 12: return critter6_front_tiles; case 13: return critter6_back_tiles;
    }
    return critter0_front_tiles;
}
static const unsigned short* critter_pal(int sp, int back) {
    switch (sp * 2 + back) {
        case 0: return critter0_front_pal; case 1: return critter0_back_pal;
        case 2: return critter1_front_pal; case 3: return critter1_back_pal;
        case 4: return critter2_front_pal; case 5: return critter2_back_pal;
        case 6: return critter3_front_pal; case 7: return critter3_back_pal;
        case 8: return critter4_front_pal; case 9: return critter4_back_pal;
        case 10: return critter5_front_pal; case 11: return critter5_back_pal;
        case 12: return critter6_front_pal; case 13: return critter6_back_pal;
    }
    return critter0_front_pal;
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
typedef struct { u8 species, level; u16 xp, hp; } Member;
static Member party[6];
static int party_n = 0;
static int orbs = 5;

static int mon_maxhp(const Member* m) { return SPECIES[m->species].hp + m->level * 3 + 10; }
static int mon_atk(const Member* m) { return SPECIES[m->species].atk + m->level * 2; }
static int mon_def(const Member* m) { return SPECIES[m->species].def + m->level * 2; }
static int mon_spd(const Member* m) { return SPECIES[m->species].spd + m->level * 2; }
static int xp_next(int level) { return level * level * 4 + 8; }

// ------------------------------------------------------------------ save
#define SAVE_MAGIC0 0x50
static void save_game(int px, int py);
static int load_game(int* px, int* py) {
    if (MEM_SRAM[0] != SAVE_MAGIC0 || MEM_SRAM[1] != 'P' || MEM_SRAM[2] != 'O' || MEM_SRAM[3] != 'S')
        return 0;
    if (MEM_SRAM[6] != 2) return 0;  // save format version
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
        if (i < party_n) {
            if (party[i].species > 6 || party[i].level < 1 || party[i].level > 100)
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
    *px = x;
    *py = y;
    return 1;
}
static void save_game(int px, int py) {
    MEM_SRAM[0] = SAVE_MAGIC0; MEM_SRAM[1] = 'P'; MEM_SRAM[2] = 'O'; MEM_SRAM[3] = 'S';
    MEM_SRAM[4] = (u8)party_n; MEM_SRAM[5] = (u8)orbs; MEM_SRAM[6] = 2;  // version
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
}

// ------------------------------------------------------------------ overworld
static int pl_x = 23 * 8, pl_y = 15 * 8;   // pixel position (top-left of 16x16 sprite)
static int pl_dir = 0;                      // 0 down 1 up 2 left 3 right
static int pl_frame = 0, pl_anim = 0;
static int cam_x = 0, cam_y = 0;

typedef struct { int tx, ty, pal; const char* line1; const char* line2; int healer; } NPC;
static const NPC NPCS[2] = {
    { 24, 14, 4, "HOWDY, HON. YOUR CRITTERS", "LOOK TUCKERED OUT.", 1 },
    { 40, 8, 5, "MIND THE TALL GRASS,", "PARTNER. THINGS POUNCE.", 0 },
};
static int npc_at_tile(int tx, int ty) {
    for (int i = 0; i < 2; i++) if (NPCS[i].tx == tx && NPCS[i].ty == ty) return i;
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
    for (int i = 0; i < 2; i++) {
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

enum { BP_INTRO, BP_MENU, BP_MOVES, BP_MSG_WAIT, BP_RESOLVE, BP_CATCH, BP_DONE, BP_EXIT };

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
static void battle_draw_info(void) {
    draw_box(0, 0, 16, 4);
    draw_str(1, 1, SPECIES[foe.species].name);
    draw_str(11, 1, "LV");
    draw_int(13, 1, foe.level);
    hp_bar(1, 2, disp_hp_foe, mon_maxhp(&foe));
    Member* m = &party[bt_active];
    draw_box(14, 7, 16, 5);
    draw_str(15, 8, SPECIES[m->species].name);
    draw_str(25, 8, "LV");
    draw_int(27, 8, m->level);
    hp_bar(15, 9, disp_hp_mine, mon_maxhp(m));
    draw_int(21, 10, disp_hp_mine);
    draw_char(23, 10, '/');
    draw_int(24, 10, mon_maxhp(m));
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
    draw_char(2, 14, bt_cursor == 0 ? '>' : ' ');
    draw_str(4, 14, s->moves[0].name);
    draw_char(2, 16, bt_cursor == 1 ? '>' : ' ');
    draw_str(4, 16, s->moves[1].name);
    draw_str(2, 18, "B: BACK");
}
static void start_battle(void) {
    foe.species = WILD_TABLE[rng_range(4)];
    foe.level = 2 + rng_range(3);
    foe.xp = 0;
    foe.hp = mon_maxhp(&foe);
    bt_active = 0;
    while (bt_active < party_n && party[bt_active].hp <= 0) bt_active++;
    disp_hp_mine = party[bt_active].hp;
    disp_hp_foe = foe.hp;
    bt_result = 0;
    bt_caught = 0;
    load_critter_obj(OT_ENEMY, foe.species, 0, 0);
    load_critter_obj(OT_MINE, party[bt_active].species, 1, 1);
    oam_hide_all();
    text_clear();
    battle_draw_info();
    make_msg2(bt_line1, "A WILD ", SPECIES[foe.species].name);
    battle_msg(bt_line1, "APPEARED!");
    bt_phase = BP_INTRO;
    REG_DISPCNT &= ~DCNT_BG2;
    REG_DISPCNT |= DCNT_BG1;
    game_state = ST_BATTLE;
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
    int dmg = ((2 * att->level / 5 + 2) * mv->power * mon_atk(att) / mon_def(def)) / 50 + 2;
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
static void resolve_begin_attack(int who) {
    Member* att = who ? &foe : &party[bt_active];
    Member* def = who ? &party[bt_active] : &foe;
    rs_attacker = who;
    rs_move = who ? (rng_range(100) < 60 ? 1 : 0) : pending_my_move;
    rs_dmg = calc_damage(att, def, rs_move);
    rs_eff = move_effective(att, def, rs_move);
    make_msg2(bt_line1, SPECIES[att->species].name, " USED");
    battle_msg(bt_line1, SPECIES[att->species].moves[rs_move].name);
    rs_stage = 0;
    rs_timer = 0;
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
static void resolve_update(void) {
    rs_timer++;
    Member* def = rs_attacker ? &party[bt_active] : &foe;
    if (rs_stage == 0 && rs_timer > 45) { rs_stage = 1; rs_timer = 0; }
    else if (rs_stage == 1 && rs_timer > 10) {
        def->hp -= rs_dmg;
        if (def->hp < 0) def->hp = 0;
        rs_stage = 2; rs_timer = 0;
    } else if (rs_stage == 2 && rs_timer > 25) {
        if (rs_eff == 2) { battle_msg("IT'S SUPER EFFECTIVE!", 0); rs_stage = 3; rs_timer = 0; }
        else if (rs_eff == 0) { battle_msg("IT'S NOT VERY EFFECTIVE...", 0); rs_stage = 3; rs_timer = 0; }
        else rs_stage = 4;
    } else if (rs_stage == 3 && rs_timer > 40) {
        rs_stage = 4;
    } else if (rs_stage == 4) {
        after_attack();
    }
}
static int award_xp(void) {
    Member* m = &party[bt_active];
    int gain = foe.level * 6 + 4;
    m->xp += gain;
    int leveled = 0;
    while (m->xp >= xp_next(m->level)) {
        m->xp -= xp_next(m->level);
        int oldmax = mon_maxhp(m);
        m->level++;
        m->hp += mon_maxhp(m) - oldmax;
        leveled = 1;
    }
    return leveled;
}
static void exit_battle(void) {
    oam_hide_all();
    text_clear();
    REG_DISPCNT |= DCNT_BG2;
    REG_DISPCNT &= ~DCNT_BG1;
    save_game(pl_x, pl_y);
    game_state = ST_WORLD;
}
static void battle_end(int result) {
    if (result == 1) {
        if (!bt_caught && award_xp()) {
            Member* m = &party[bt_active];
            make_msg2(bt_line1, SPECIES[m->species].name, " GREW TO LV");
            int i = 0; while (bt_line1[i]) i++;
            if (m->level >= 10) bt_line1[i++] = '0' + m->level / 10;
            bt_line1[i++] = '0' + m->level % 10;
            bt_line1[i++] = '!'; bt_line1[i] = 0;
            battle_msg(bt_line1, 0);
            bt_phase = BP_MSG_WAIT; bt_after_msg = BP_EXIT;
            return;
        }
        exit_battle();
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
                if (orbs <= 0) {
                    battle_msg("NO SNARE ORBS LEFT!", "PROF. SAGE HANDS THEM OUT.");
                    bt_phase = BP_MSG_WAIT; bt_after_msg = BP_MENU;
                } else {
                    orbs--;
                    battle_msg("YOU TOSSED A SNARE ORB!", 0);
                    bt_phase = BP_CATCH; bt_step = 0; bt_timer = 0;
                }
            } else {
                if (rng_range(100) < 60) {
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
        if (key_hit(KEY_UP) || key_hit(KEY_DOWN)) { bt_cursor ^= 1; battle_moves_draw(); }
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
    default:
        dlg_close();
        break;
    }
}
static const char* sign_text(int tx, int ty, const char** b) {
    if (tx == 22 && ty == 14) { *b = "HEALING INSIDE. FREE."; return "REST HOUSE"; }
    if (tx == 32 && ty == 28) { *b = "NO DIVING. SERIOUSLY."; return "POSSE POND"; }
    *b = "CRITTERS MAY POUNCE."; return "TALL GRASS AHEAD.";
}

// ------------------------------------------------------------------ world update
static int last_tile_x = -1, last_tile_y = -1;
static int pl_anim_t = 0;
static void world_update(void) {
    if (dlg_id) {
        if (key_hit(KEY_A) || key_hit(KEY_B)) dlg_advance();
        world_sprites();
        return;
    }
    int dx = 0, dy = 0;
    if (key_held(KEY_LEFT)) { dx = -2; pl_dir = 2; }
    else if (key_held(KEY_RIGHT)) { dx = 2; pl_dir = 3; }
    else if (key_held(KEY_UP)) { dy = -2; pl_dir = 1; }
    else if (key_held(KEY_DOWN)) { dy = 2; pl_dir = 0; }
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
    // encounters on entering a new grass tile
    int ftx = (pl_x + 8) / 8, fty = (pl_y + 14) / 8;
    if ((ftx != last_tile_x || fty != last_tile_y)) {
        last_tile_x = ftx; last_tile_y = fty;
        if (moving && tile_grass[tile_at(ftx, fty)] && rng_range(10) == 0 && party_n > 0) {
            start_battle();
            return;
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
        l2[i++] = '0' + party_n; l2[i] = 0;
        dlg_id = 6;
        dlg_show(l1, l2, "SNARE ORBS IN YOUR BAG:");
        draw_int(26, 18, orbs);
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
            party_n = 1;
            orbs = 5;
            oam_hide_all();
            text_clear();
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
