// Checks the PPU line by line, without a CPU or a ROM.
//
//   ppu_test                          the checks below
//   ppu_test ROM EXPECTED [OUTPUT]    runs ROM for 60 frames and compares the screen
//                                     with EXPECTED (160x144 bytes, shades 0 to 3)
#include <stdio.h>
#include <string.h>

#include "internal/emulator.h"

#define FRAME_CYCLES (154 * MN_SCANLINE_CYCLES)

static MN_Emu emu;
static mn_u8 state[200000];
static int failures = 0;

static void check(const char* name, int actual, int expected) {
    if (actual == expected) {
        printf("ok    %s\n", name);
        return;
    }
    printf("FAIL  %s: got %d, expected %d\n", name, actual, expected);
    failures++;
}

static void ticks(int count) {
    while (count-- > 0)
        mn_ppu_tick(&emu);
}

static void set_reg(mn_u16 reg, mn_u8 val) {
    mn_memory_write(&emu, reg, val);
}

static void set_sprite(int i, int y, int x, int tile, int attributes) {
    mn_u8* oam = &emu.mem.SAB[i * 4];
    oam[0] = (mn_u8)y;
    oam[1] = (mn_u8)x;
    oam[2] = (mn_u8)tile;
    oam[3] = (mn_u8)attributes;
}

static int shade(int x, int y) {
    return missingno_framebuffer(&emu)[y * MN_WIDTH + x];
}

// The LCD is on at line 0. Tiles 0 to 3 are filled with color 0 to 3, and tile 4
// has color 1 in its first row only. The background uses tile 0 everywhere, the
// map at 0x9C00 uses tile 2. All palettes map color N to shade N.
static void setup(mn_u8 lcdc) {
    memset(&emu, 0, sizeof(emu));
    mn_ppu_init(&emu.ppu);
    for (int tile = 1; tile < 4; tile++)
        for (int row = 0; row < 8; row++) {
            emu.mem.VRAM[tile * 16 + row * 2] = (tile & 1) ? 0xFF : 0x00;
            emu.mem.VRAM[tile * 16 + row * 2 + 1] = (tile & 2) ? 0xFF : 0x00;
        }
    emu.mem.VRAM[4 * 16] = 0xFF;
    memset(&emu.mem.VRAM[0x1C00], 2, 0x400);
    set_reg(MN_BGP, 0xE4);
    set_reg(MN_OBP0, 0xE4);
    set_reg(MN_OBP1, 0x1B); // reversed
    set_reg(MN_WY, 200);
    set_reg(MN_LCDC, (mn_u8)(lcdc | 0x80));
}

static void test_layers(void) {
    setup(0x13);
    memset(&emu.mem.VRAM[0x1800], 1, 0x400);
    set_sprite(0, 16, 8, 3, 0);
    ticks(FRAME_CYCLES);
    check("background", shade(20, 0), 1);
    check("sprite", shade(0, 0), 3);

    set_reg(MN_LCDC, 0x91);
    ticks(FRAME_CYCLES);
    check("LCDC bit 1 hides sprites", shade(0, 0), 1);

    set_reg(MN_LCDC, 0xB2);
    set_reg(MN_WY, 0);
    set_reg(MN_WX, 7);
    set_sprite(0, 16, 8, 3, 0x80);
    ticks(FRAME_CYCLES);
    check("LCDC bit 0 hides background and window", shade(20, 0), 0);
    check("a sprite behind a hidden background shows", shade(0, 0), 3);
}

static void test_sprites(void) {
    setup(0x13);
    set_sprite(0, 16, 12, 1, 0);
    set_sprite(1, 16, 8, 2, 0);
    set_sprite(2, 32, 8, 1, 0);
    set_sprite(3, 32, 8, 2, 0);
    ticks(FRAME_CYCLES);
    check("smaller X is in front", shade(5, 0), 2);
    check("the rest of the other sprite shows", shade(9, 0), 1);
    check("same X: first in OAM is in front", shade(0, 16), 1);

    setup(0x13);
    memset(&emu.mem.VRAM[0x1800], 1, 0x400);
    set_sprite(0, 16, 8, 2, 0x80);
    set_sprite(1, 16, 9, 3, 0);
    ticks(FRAME_CYCLES);
    check("a sprite behind the background hides later ones", shade(3, 0), 1);
    check("the later sprite shows beside it", shade(8, 0), 3);

    setup(0x13);
    for (int i = 0; i < 11; i++)
        set_sprite(i, 16, 100 - i * 8, 1, 0);
    ticks(FRAME_CYCLES);
    check("tenth sprite on a line", shade(100 - 72 - 8, 0), 1);
    check("no eleventh sprite on a line", shade(100 - 80 - 8, 0), 0);

    setup(0x17);
    set_sprite(0, 16, 8, 5, 0);
    set_sprite(1, 16, 24, 5, 0x40);
    set_sprite(2, 16, 40, 5, 0x10);
    ticks(FRAME_CYCLES);
    check("8x16: tile bit 0 is ignored", shade(0, 0), 1);
    check("8x16: flipped, top row", shade(16, 0), 0);
    check("8x16: flipped, bottom row", shade(16, 15), 1);
    check("OBP1", shade(32, 0), 2);
}

static void test_window(void) {
    setup(0x71);
    set_reg(MN_WY, 10);
    set_reg(MN_WX, 87);
    ticks(FRAME_CYCLES);
    check("above the window", shade(80, 9), 0);
    check("left of the window", shade(79, 10), 0);
    check("window", shade(80, 10), 2);

    // Moving WY below the current line does not stop a window that has started.
    ticks(20 * MN_SCANLINE_CYCLES);
    set_reg(MN_WY, 100);
    ticks(FRAME_CYCLES - 20 * MN_SCANLINE_CYCLES);
    check("window stays after WY moves", shade(80, 50), 2);

    // Moving WY above the current line does not start one.
    setup(0x71);
    set_reg(MN_WX, 7);
    ticks(20 * MN_SCANLINE_CYCLES);
    set_reg(MN_WY, 5);
    ticks(FRAME_CYCLES - 20 * MN_SCANLINE_CYCLES);
    check("window needs WY to match a line", shade(0, 50), 0);
}

static void test_frames(void) {
    setup(0x11);
    memset(&emu.mem.VRAM[0x1800], 1, 0x400);
    ticks(FRAME_CYCLES);
    memset(&emu.mem.VRAM[0x1800], 3, 0x400);
    ticks(72 * MN_SCANLINE_CYCLES);
    check("no half-drawn frame", shade(0, 0), 1);
    ticks(72 * MN_SCANLINE_CYCLES);
    check("new frame at VBlank", shade(0, 0), 3);

    set_reg(MN_LCDC, 0x11);
    check("LCD off is blank", shade(0, 0), 0);
}

static void test_stat(void) {
    setup(0x11);
    emu.mem.IO[0x0F] = 0;
    set_reg(MN_LYC, 5);
    set_reg(MN_STAT, 0x40);
    ticks(5 * MN_SCANLINE_CYCLES - 1);
    check("no STAT interrupt before LYC", emu.mem.IO[0x0F] & 2, 0);
    ticks(1);
    check("STAT interrupt at LYC", emu.mem.IO[0x0F] & 2, 2);
    check("STAT: mode 2, LY=LYC", mn_memory_read(&emu, MN_STAT), 0xC6);

    emu.mem.IO[0x0F] = 0;
    set_reg(MN_STAT, 0x08);
    emu.mem.IO[0x0F] = 0;
    set_reg(MN_LCDC, 0x11);
    check("LCD off gives no STAT interrupt", emu.mem.IO[0x0F] & 2, 0);
    check("LCD off reads mode 0", mn_memory_read(&emu, MN_STAT) & 3, 0);
    check("LCD off reads LY 0", mn_memory_read(&emu, MN_LY), 0);
}

static void test_snapshot(void) {
    setup(0x11);
    memset(&emu.mem.VRAM[0x1800], 1, 0x400);
    ticks(FRAME_CYCLES);
    check("save a snapshot", missingno_state_serialize(&emu, state, sizeof(state)), 1);
    memset(&emu.mem.VRAM[0x1800], 3, 0x400);
    ticks(FRAME_CYCLES);
    check(
        "load a snapshot", missingno_state_deserialize(&emu, state, missingno_state_size()), 1
    );
    check("the screen comes back", shade(0, 0), 1);
}

static int run_rom(const char* rom_path, const char* expected_path, const char* output_path) {
    static mn_u8 rom[0x200000];
    static mn_u8 expected[MN_WIDTH * MN_HEIGHT];

    FILE* file = fopen(rom_path, "rb");
    if (!file || fread(rom, 1, sizeof(rom), file) < 0x150) {
        printf("FAIL  cannot read %s\n", rom_path);
        return 1;
    }
    fclose(file);
    file = fopen(expected_path, "rb");
    if (!file || fread(expected, 1, sizeof(expected), file) != sizeof(expected)) {
        printf("FAIL  cannot read %s\n", expected_path);
        return 1;
    }
    fclose(file);
    if (!missingno_init(&emu, rom)) {
        printf("FAIL  cannot start %s\n", rom_path);
        return 1;
    }

    for (int i = 0; i < 60 * FRAME_CYCLES; i++)
        missingno_tick(&emu, 0);

    const mn_u8* screen = missingno_framebuffer(&emu);
    if (output_path && (file = fopen(output_path, "wb"))) {
        fwrite(screen, 1, sizeof(expected), file);
        fclose(file);
    }

    int wrong = 0;
    for (int i = 0; i < MN_WIDTH * MN_HEIGHT; i++) {
        if (screen[i] == expected[i])
            continue;
        if (wrong++ < 5)
            printf(
                "      x %d, y %d: got %d, expected %d\n", i % MN_WIDTH, i / MN_WIDTH, screen[i],
                expected[i]
            );
    }
    check("wrong pixels", wrong, 0);
    return failures != 0;
}

int main(int argc, char** argv) {
    if (argc >= 3)
        return run_rom(argv[1], argv[2], argc > 3 ? argv[3] : 0);

    test_layers();
    test_sprites();
    test_window();
    test_frames();
    test_stat();
    test_snapshot();
    printf("%d failed\n", failures);
    return failures != 0;
}
