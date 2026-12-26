// Headless mGBA harness: run a ROM with scripted keys, dump frames as PPM.
// Usage: harness rom.gba script.txt
// Script lines:  frames N | key NAME on|off | shot PATH
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <mgba/core/core.h>
#include <mgba-util/vfs.h>
#include <mgba/core/config.h>

static color_t vbuf[240 * 160];

static void shot(const char* path, struct mCore* core) {
    unsigned w, h;
    core->desiredVideoDimensions(core, &w, &h);
    FILE* f = fopen(path, "wb");
    fprintf(f, "P6\n%u %u\n255\n", w, h);
    for (unsigned y = 0; y < h; y++) {
        for (unsigned x = 0; x < w; x++) {
            color_t c = vbuf[y * 240 + x];
            // print raw channels in a debug corner: first pixel value goes to stderr once
            unsigned char r = (c >> 0) & 0xFF;
            unsigned char g = (c >> 8) & 0xFF;
            unsigned char b = (c >> 16) & 0xFF;
            fputc(r, f); fputc(g, f); fputc(b, f);
        }
    }
    fclose(f);
    fprintf(stderr, "shot %s first_pixel=0x%08X\n", path, vbuf[0]);
}

static int keybit(const char* name) {
    if (!strcmp(name, "A")) return 0;
    if (!strcmp(name, "B")) return 1;
    if (!strcmp(name, "SELECT")) return 2;
    if (!strcmp(name, "START")) return 3;
    if (!strcmp(name, "RIGHT")) return 4;
    if (!strcmp(name, "LEFT")) return 5;
    if (!strcmp(name, "UP")) return 6;
    if (!strcmp(name, "DOWN")) return 7;
    if (!strcmp(name, "R")) return 8;
    if (!strcmp(name, "L")) return 9;
    return -1;
}

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: harness rom script\n"); return 1; }
    struct mCore* core = mCoreFind(argv[1]);
    if (!core) { fprintf(stderr, "no core for rom\n"); return 1; }
    core->init(core);
    core->setVideoBuffer(core, vbuf, 240);
    if (!mCoreLoadFile(core, argv[1])) { fprintf(stderr, "load failed\n"); return 1; }
    mCoreConfigInit(&core->config, "harness");
    mCoreConfigLoad(&core->config);
    mCoreLoadConfig(core);
    mCoreAutoloadSave(core);
    core->reset(core);
    FILE* s = fopen(argv[2], "r");
    if (!s) { fprintf(stderr, "cannot open script\n"); return 1; }
    char line[256];
    uint32_t keys = 0;
    long frame = 0;
    while (fgets(line, sizeof(line), s)) {
        char a[64], b[64]; char path2[64];
        if (sscanf(line, "frames %63s", a) == 1) {
            long n = atol(a);
            for (long i = 0; i < n; i++) { core->runFrame(core); frame++; }
            fprintf(stderr, "frame %ld\n", frame);
        } else if (sscanf(line, "key %63s %63s", a, b) == 2) {
            int bit = keybit(a);
            if (bit >= 0) {
                if (!strcmp(b, "on")) keys |= (1u << bit); else keys &= ~(1u << bit);
                core->setKeys(core, keys);
            }
        } else if (sscanf(line, "poke %63s %63s", a, b) == 2) {
            uint32_t addr = strtoul(a, NULL, 0);
            uint32_t val = strtoul(b, NULL, 0);
            core->rawWrite8(core, addr, -1, (uint8_t)val);
            fprintf(stderr, "poked 0x%02X at 0x%08X\n", val & 0xFF, addr);
        } else if (sscanf(line, "dump %63s %63s %63s", a, b, path2) == 3) {
            uint32_t addr = strtoul(a, NULL, 0);
            long len = atol(b);
            FILE* f = fopen(path2, "wb");
            for (long i = 0; i < len; i++) fputc(core->rawRead8(core, addr + i, -1), f);
            fclose(f);
            fprintf(stderr, "dumped %ld bytes from 0x%08X to %s\n", len, addr, path2);
        } else if (sscanf(line, "shot %63s", a) == 1) {
            shot(a, core);
        }
    }
    fclose(s);
    core->deinit(core);
    return 0;
}
// (dump helper appended via sed in build step)
