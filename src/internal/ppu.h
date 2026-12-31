#ifndef PPU_H
#define PPU_H

#include "MissingNo/MissingNo.h"
#include "memory.h"

typedef struct MN_Emu MN_Emu;

#define MN_OAM_CYCLES 80
#define MN_MIN_DRAW_CYCLES 172
#define MN_SCANLINE_CYCLES 456
#define MN_HBLANK_CYCLES (MN_SCANLINE_CYCLES - MN_OAM_CYCLES - MN_MIN_DRAW_CYCLES)

typedef enum {
    MN_LCDC = 0xFF40,
    MN_STAT = 0xFF41,
    MN_SCY = 0xFF42,
    MN_SCX = 0xFF43,
    MN_LY = 0xFF44,
    MN_LYC = 0xFF45,
    MN_BGP = 0xFF47,
    MN_OBP0 = 0xFF48,
    MN_OBP1 = 0xFF49,
    MN_WY = 0xFF4A,
    MN_WX = 0xFF4B
} MN_GB_PPU_Regs;

typedef enum {
    MN_VBK = 0xFF4F,
    MN_BCPS = 0xFF68,
    MN_BCPD = 0xFF69,
    MN_OCPS = 0xFF6A,
    MN_OCPD = 0xFF6B
} MN_GBC_PPU_Regs;

typedef enum {
    MN_HBlank,
    MN_VBlank,
    MN_OAM_scan,
    MN_HDraw
} MN_PPU_mode;

typedef struct {
    mn_u8 y;
    mn_u8 x;
    mn_u8 tile;
    mn_u8 attributes;
} MN_Sprite;

typedef struct {
    mn_u8 LCDC;
    mn_u8 STAT;
    mn_u8 SCY;
    mn_u8 SCX;
    mn_u8 LY;
    mn_u8 LYC;
    mn_u8 BGP;
    mn_u8 OBP0;
    mn_u8 OBP1;
    mn_u8 WY;
    mn_u8 WX;

    MN_PPU_mode mode;
    mn_u16 mode_clock;
    mn_bool stat_line;

    MN_Sprite sprites[10];
    mn_u8 sprite_count;
    mn_u8 window_line;
    mn_bool window_triggered; // WY matched LY at some point in this frame

    mn_u8 framebuffer[MN_HEIGHT * MN_WIDTH]; // the frame being drawn
    mn_u8 screen[MN_HEIGHT * MN_WIDTH];      // the last finished frame
} MN_PPU;

void mn_ppu_init(MN_PPU* ppu);
mn_u8 mn_ppu_io_read(MN_Emu* emu, mn_u16 loc);
void mn_ppu_io_write(MN_Emu* emu, mn_u16 loc, mn_u8 val);
void mn_ppu_tick(MN_Emu* emu);
void mn_ppu_state_loaded(MN_Emu* emu);

#endif
