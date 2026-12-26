#pragma once
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;

#define REG_DISPCNT  (*(vu16*)0x04000000)
#define REG_DISPSTAT (*(vu16*)0x04000004)
#define REG_VCOUNT   (*(vu16*)0x04000006)
#define REG_BG0CNT   (*(vu16*)0x04000008)
#define REG_BG1CNT   (*(vu16*)0x0400000A)
#define REG_BG2CNT   (*(vu16*)0x0400000C)
#define REG_BG3CNT   (*(vu16*)0x0400000E)
#define REG_BG0HOFS  (*(vu16*)0x04000010)
#define REG_BG0VOFS  (*(vu16*)0x04000012)
#define REG_BG1HOFS  (*(vu16*)0x04000014)
#define REG_BG1VOFS  (*(vu16*)0x04000016)
#define REG_BG2HOFS  (*(vu16*)0x04000018)
#define REG_BG2VOFS  (*(vu16*)0x0400001A)
#define REG_KEYINPUT (*(vu16*)0x04000130)

#define MEM_BG_PAL   ((u16*)0x05000000)
#define MEM_OBJ_PAL  ((u16*)0x05000200)
#define MEM_VRAM     ((u16*)0x06000000)
#define MEM_OBJ      ((u16*)0x06010000)
#define MEM_OAM      ((u32*)0x07000000)
#define MEM_SRAM     ((vu8*)0x0E000000)

#define DCNT_MODE0 0
#define DCNT_MODE3 3
#define DCNT_BG0   (1<<8)
#define DCNT_BG1   (1<<9)
#define DCNT_BG2   (1<<10)
#define DCNT_OBJ   (1<<12)
#define DCNT_OBJ_1D (1<<6)

// BG control: priority | charblock<<2 | screenblock<<8 | size<<14
#define BGCNT(cb, sb, prio, size) ((prio) | ((cb)<<2) | ((sb)<<8) | ((size)<<14))

#define KEY_A      (1<<0)
#define KEY_B      (1<<1)
#define KEY_SELECT (1<<2)
#define KEY_START  (1<<3)
#define KEY_RIGHT  (1<<4)
#define KEY_LEFT   (1<<5)
#define KEY_UP     (1<<6)
#define KEY_DOWN   (1<<7)
#define KEY_R      (1<<8)
#define KEY_L      (1<<9)

typedef struct { u16 attr0, attr1, attr2, fill; } OAMEntry;

static inline void vblank_wait(void) {
    while (REG_VCOUNT >= 160) { }
    while (REG_VCOUNT < 160) { }
}
static inline void dma_copy32(void* dst, const void* src, u32 words) {
    // simple CPU copy (fast enough for our sizes, avoids DMA register dance)
    u32* d = (u32*)dst; const u32* s = (const u32*)src;
    for (u32 i = 0; i < words; i++) d[i] = s[i];
}
static inline void cpu_copy16(void* dst, const void* src, u32 halfwords) {
    u16* d = (u16*)dst; const u16* s = (const u16*)src;
    for (u32 i = 0; i < halfwords; i++) d[i] = s[i];
}
static inline void cpu_fill16(void* dst, u16 val, u32 halfwords) {
    u16* d = (u16*)dst;
    for (u32 i = 0; i < halfwords; i++) d[i] = val;
}
