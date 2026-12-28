#include "internal/ppu.h"
#include "internal/emulator.h"

void mn_ppu_init(MN_PPU* ppu) {
    for (mn_size i = 0; i < MN_WIDTH * MN_HEIGHT; i++) {
        ppu->framebuffer[i] = 0x00;
    }
    for (mn_u8 i = 0; i < 10; i++) {
        ppu->sprites[i].attributes = 0;
        ppu->sprites[i].tile = 0;
        ppu->sprites[i].x = 0;
        ppu->sprites[i].y = 0;
    }

    ppu->LY = 0;
    ppu->mode = MN_OAM_scan;
    ppu->mode_clock = 0;
    ppu->stat_line = MN_FALSE;
    ppu->sprite_count = 0;
    ppu->window_line = 0;
}

static void mn_ppu_update_stat_(MN_Emu* emu) {
    MN_PPU* ppu = &emu->ppu;
    mn_u8 stat = (mn_u8)((ppu->STAT & 0x78) | 0x80 | (ppu->mode & 0x03));
    mn_bool stat_line = MN_FALSE;

    if (ppu->LY == ppu->LYC)
        stat |= 0x04;

    ppu->STAT = stat;
    emu->mem.IO[0x41] = stat;
    emu->mem.IO[0x44] = ppu->LY;

    if ((stat & 0x40) && (ppu->LY == ppu->LYC))
        stat_line = MN_TRUE;
    if ((stat & 0x20) && ppu->mode == MN_OAM_scan)
        stat_line = MN_TRUE;
    if ((stat & 0x10) && ppu->mode == MN_VBlank)
        stat_line = MN_TRUE;
    if ((stat & 0x08) && ppu->mode == MN_HBlank)
        stat_line = MN_TRUE;

    if (stat_line && !ppu->stat_line)
        emu->mem.IO[0x0F] |= (1 << 1);

    ppu->stat_line = stat_line;
}

mn_u8 mn_ppu_io_read(MN_Emu* emu, mn_u16 loc) {
    MN_PPU* ppu = &emu->ppu;

    switch (loc) {
        case MN_LCDC: return ppu->LCDC;
        case MN_STAT: mn_ppu_update_stat_(emu); return ppu->STAT;
        case MN_SCY: return ppu->SCY;
        case MN_SCX: return ppu->SCX;
        case MN_LY: return ppu->LY;
        case MN_LYC: return ppu->LYC;
        case MN_BGP: return ppu->BGP;
        case MN_OBP0: return ppu->OBP0;
        case MN_OBP1: return ppu->OBP1;
        case MN_WY: return ppu->WY;
        case MN_WX: return ppu->WX;
        default: return emu->mem.IO[loc - 0xFF00];
    }
}

void mn_ppu_io_write(MN_Emu* emu, mn_u16 loc, mn_u8 val) {
    MN_PPU* ppu = &emu->ppu;
    mn_u8 offset = (mn_u8)(loc - 0xFF00);

    switch (loc) {
        case MN_LCDC: {
            mn_bool was_enabled = (mn_bool)(ppu->LCDC & 0x80);
            mn_bool now_enabled = (mn_bool)(val & 0x80);
            ppu->LCDC = val;

            if (!now_enabled) {
                ppu->LY = 0;
                ppu->mode = MN_HBlank;
                ppu->mode_clock = 0;
                ppu->sprite_count = 0;
                ppu->window_line = 0;
            } else if (!was_enabled) {
                ppu->LY = 0;
                ppu->mode = MN_OAM_scan;
                ppu->mode_clock = 0;
                ppu->sprite_count = 0;
                ppu->window_line = 0;
            }
            break;
        }
        case MN_STAT: ppu->STAT = (mn_u8)(val & 0x78); break;
        case MN_SCY: ppu->SCY = val; break;
        case MN_SCX: ppu->SCX = val; break;
        case MN_LY: return; // LY is read-only
        case MN_LYC: ppu->LYC = val; break;
        case MN_BGP: ppu->BGP = val; break;
        case MN_OBP0: ppu->OBP0 = val; break;
        case MN_OBP1: ppu->OBP1 = val; break;
        case MN_WY: ppu->WY = val; break;
        case MN_WX: ppu->WX = val; break;
        default: emu->mem.IO[offset] = val; break;
    }

    emu->mem.IO[offset] = val;
    mn_ppu_update_stat_(emu);
}

static inline mn_bool overlaps_(MN_Sprite* sprite, mn_u8 LY, mn_bool tall) {
    mn_i16 y = (mn_i16)sprite->y - 16;
    mn_i16 height = tall ? 16 : 8;
    return LY >= y && LY < y + height;
}

static inline MN_Sprite oam_read_sprite_(MN_Emu* emu, mn_u8 i) {
    mn_u16 addr = 0xFE00 + i * 4;
    return (MN_Sprite){
        mn_memory_read(emu, addr), mn_memory_read(emu, addr + 1), mn_memory_read(emu, addr + 2),
        mn_memory_read(emu, addr + 3)
    };
}

static void oam_scan(MN_Emu* emu, MN_PPU* ppu) {
    ppu->sprite_count = 0;
    for (mn_u8 i = 0; i < 40; i++) {
        if (ppu->sprite_count == 10)
            break;
        MN_Sprite sprite = oam_read_sprite_(emu, i);
        if (overlaps_(&sprite, ppu->LY, (mn_bool)(ppu->LCDC & 0x04))) {
            ppu->sprites[ppu->sprite_count++] = sprite;
        }
    }
}

static inline mn_u8 tile_pixel(MN_Emu* emu, MN_PPU* ppu, mn_u8 tile_id, mn_u8 row, mn_u8 col) {
    mn_u16 tile_addr;

    if (ppu->LCDC & 0x10)
        tile_addr = 0x8000 + tile_id * 16;
    else
        tile_addr = 0x9000 + (mn_i8)tile_id * 16;

    mn_u8 low = mn_memory_read(emu, tile_addr + 2 * row);
    mn_u8 high = mn_memory_read(emu, tile_addr + 2 * row + 1);
    mn_u8 bit = 7 - col;
    return (mn_u8)(((high >> bit) & 1) << 1 | ((low >> bit) & 1));
}

static inline mn_u8 apply_palette_(mn_u8 palette, mn_u8 color) {
    return (mn_u8)((palette >> (color * 2)) & 0x03);
}

static void draw_scanline(MN_Emu* emu, MN_PPU* ppu) {
    mn_u16 bg_map = (ppu->LCDC & 0x08) ? 0x9C00 : 0x9800;
    mn_u16 win_map = (ppu->LCDC & 0x40) ? 0x9C00 : 0x9800;
    mn_i16 win_x = (mn_i16)ppu->WX - 7;
    mn_bool win_enabled = (mn_bool)((ppu->LCDC & 0x20) && ppu->LY >= ppu->WY &&
                                    win_x < MN_WIDTH);
    mn_u8 bg_colors[MN_WIDTH];

    for (mn_i16 x = 0; x < MN_WIDTH; x++) {
        mn_bool in_win = (mn_bool)(win_enabled && x >= win_x);
        mn_u8 map_x, map_y, row, col, tile_id;
        mn_u16 tile_map;

        if (in_win) {
            mn_u16 wx = (mn_u16)(x - win_x);
            map_x = (mn_u8)((wx >> 3) & 0x1F);
            map_y = (mn_u8)((ppu->window_line >> 3) & 0x1F);
            row = (mn_u8)(ppu->window_line & 7);
            col = (mn_u8)(wx & 7);
            tile_map = win_map;
        } else {
            mn_u16 bx = (mn_u16)((x + ppu->SCX) & 0xFF);
            mn_u8 by = (mn_u8)(ppu->LY + ppu->SCY);
            map_x = (mn_u8)(bx >> 3);
            map_y = (mn_u8)(by >> 3);
            row = (mn_u8)(by & 7);
            col = (mn_u8)(bx & 7);
            tile_map = bg_map;
        }

        tile_id = mn_memory_read(emu, (mn_u16)(tile_map + map_y * 32 + map_x));
        mn_u8 color = tile_pixel(emu, ppu, tile_id, row, col);
        bg_colors[x] = color;
        ppu->framebuffer[ppu->LY * MN_WIDTH + x] = apply_palette_(ppu->BGP, color);
    }

    if (win_enabled)
        ppu->window_line++;

    if (ppu->LCDC & 0b00000100) {
        for (mn_u8 i = 0; i < ppu->sprite_count; i++) {
            mn_u8 row = ppu->LY - (mn_i16)ppu->sprites[i].y + 16;
            if (ppu->sprites[i].attributes & 0b01000000)
                row = 15 - row;
            mn_u8 tile = ppu->sprites[i].tile & 0xFE;
            if (row >= 8)
                tile++;
            mn_u8 tile_row = row & 7;
            mn_u16 tile_addr = 0x8000 + tile * 16;
            mn_u8 low = mn_memory_read(emu, tile_addr + 2 * tile_row);
            mn_u8 high = mn_memory_read(emu, tile_addr + 2 * tile_row + 1);
            mn_u8 palette = (ppu->sprites[i].attributes & 0x10) ? ppu->OBP1 : ppu->OBP0;

            for (mn_u8 s = 0; s < 8; s++) {
                mn_i16 px = (mn_i16)ppu->sprites[i].x - 8 + s;
                if (px < 0 || px >= MN_WIDTH)
                    continue;
                mn_u8 bit = 7 - s;
                if (ppu->sprites[i].attributes & 0x20)
                    bit = s;
                mn_u8 color = ((high >> bit) & 1) << 1 | ((low >> bit) & 1);
                if (color == 0)
                    continue;
                if ((ppu->sprites[i].attributes & 0x80) && bg_colors[px] != 0)
                    continue;
                ppu->framebuffer[ppu->LY * MN_WIDTH + px] = apply_palette_(palette, color);
            }
        }
    } else
        for (mn_u8 i = 0; i < ppu->sprite_count; i++) {
            mn_u8 row = ppu->LY - (mn_i16)ppu->sprites[i].y + 16;
            if (ppu->sprites[i].attributes & 0b01000000)
                row = 7 - row;
            mn_u16 tile_addr = 0x8000 + ppu->sprites[i].tile * 16;
            mn_u8 low = mn_memory_read(emu, tile_addr + 2 * row);
            mn_u8 high = mn_memory_read(emu, tile_addr + 2 * row + 1);
            mn_u8 palette = (ppu->sprites[i].attributes & 0x10) ? ppu->OBP1 : ppu->OBP0;

            for (mn_u8 s = 0; s < 8; s++) {
                mn_i16 px = (mn_i16)ppu->sprites[i].x - 8 + s;
                if (px < 0 || px >= MN_WIDTH)
                    continue;
                mn_u8 bit = 7 - s;
                if (ppu->sprites[i].attributes & 0x20)
                    bit = s;
                mn_u8 color = ((high >> bit) & 1) << 1 | ((low >> bit) & 1);
                if (color == 0)
                    continue;
                if ((ppu->sprites[i].attributes & 0x80) && bg_colors[px] != 0)
                    continue;
                ppu->framebuffer[ppu->LY * MN_WIDTH + px] = apply_palette_(palette, color);
            }
        }
}

// NOT CYCLE ACCURATE
void mn_ppu_tick(MN_Emu* emu) {
    MN_PPU* ppu = &emu->ppu;

    if (!(ppu->LCDC & 0x80))
        return;

    ppu->mode_clock++;
    switch (ppu->mode) {
        case MN_OAM_scan:
            if (ppu->mode_clock >= MN_OAM_CYCLES) {
                oam_scan(emu, ppu);
                ppu->mode = MN_HDraw;
                ppu->mode_clock = 0;
            }
            break;
        case MN_HDraw:
            if (ppu->mode_clock >= MN_MIN_DRAW_CYCLES) {
                draw_scanline(emu, ppu);
                ppu->mode = MN_HBlank;
                ppu->mode_clock = 0;
            }
            break;
        case MN_HBlank:
            if (ppu->mode_clock >= MN_HBLANK_CYCLES) {
                ppu->LY++;
                if (ppu->LY == MN_HEIGHT) {
                    ppu->mode = MN_VBlank;
                    emu->mem.IO[0x0F] |= (1 << 0);
                } else
                    ppu->mode = MN_OAM_scan;
                ppu->mode_clock = 0;
            }
            break;
        case MN_VBlank:
            if (ppu->mode_clock >= MN_SCANLINE_CYCLES) {
                ppu->mode_clock = 0;
                ppu->LY++;

                if (ppu->LY > 153) {
                    ppu->LY = 0;
                    ppu->mode = MN_OAM_scan;
                    ppu->window_line = 0;
                }
            }
            break;
        default: break;
    }

    mn_ppu_update_stat_(emu);
}