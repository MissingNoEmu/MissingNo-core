#include "internal/ppu.h"
#include "internal/emulator.h"

void mn_ppu_init(MN_PPU* ppu) {
    for (mn_size i = 0; i < MN_WIDTH * MN_HEIGHT; i++) {
        ppu->framebuffer[i] = 0x00;
        ppu->screen[i] = 0x00;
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
    ppu->window_triggered = MN_FALSE;
}

static void mn_ppu_update_stat_(MN_Emu* emu) {
    MN_PPU* ppu = &emu->ppu;

    // With the LCD off, the mode reads 0, LY=LYC keeps its last value and no
    // STAT interrupt can happen.
    if (!(ppu->LCDC & 0x80)) {
        ppu->STAT = (mn_u8)((ppu->STAT & 0x7C) | 0x80);
        ppu->stat_line = MN_FALSE;
        emu->mem.IO[0x41] = ppu->STAT;
        emu->mem.IO[0x44] = ppu->LY;
        return;
    }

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

            if (was_enabled != now_enabled) {
                ppu->LY = 0;
                ppu->mode = now_enabled ? MN_OAM_scan : MN_HBlank;
                ppu->mode_clock = 0;
                ppu->sprite_count = 0;
                ppu->window_line = 0;
                ppu->window_triggered = MN_FALSE;
            }
            // A disabled LCD shows a blank screen, not the last frame.
            if (was_enabled && !now_enabled) {
                for (mn_size i = 0; i < MN_WIDTH * MN_HEIGHT; i++) {
                    ppu->framebuffer[i] = 0x00;
                    ppu->screen[i] = 0x00;
                }
            }
            break;
        }
        case MN_STAT: ppu->STAT = (mn_u8)((val & 0x78) | (ppu->STAT & 0x07)); break;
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
    for (mn_u8 i = 0; i < 40 && ppu->sprite_count < 10; i++) {
        MN_Sprite sprite = oam_read_sprite_(emu, i);
        if (!overlaps_(&sprite, ppu->LY, (mn_bool)(ppu->LCDC & 0x04)))
            continue;

        // Kept in DMG priority order: smaller X first, then OAM order.
        mn_u8 slot = ppu->sprite_count++;
        while (slot > 0 && ppu->sprites[slot - 1].x > sprite.x) {
            ppu->sprites[slot] = ppu->sprites[slot - 1];
            slot--;
        }
        ppu->sprites[slot] = sprite;
    }
}

static inline mn_u8 tile_row_pixel_(MN_Emu* emu, mn_u16 row_addr, mn_u8 col) {
    mn_u8 low = mn_memory_read(emu, row_addr);
    mn_u8 high = mn_memory_read(emu, (mn_u16)(row_addr + 1));
    mn_u8 bit = (mn_u8)(7 - col);
    return (mn_u8)(((high >> bit) & 1) << 1 | ((low >> bit) & 1));
}

static inline mn_u8 bg_pixel_(MN_Emu* emu, MN_PPU* ppu, mn_u16 tile_map, mn_u8 x, mn_u8 y) {
    mn_u8 tile_id = mn_memory_read(emu, (mn_u16)(tile_map + (y >> 3) * 32 + (x >> 3)));
    mn_u16 tile_addr;

    if (ppu->LCDC & 0x10)
        tile_addr = (mn_u16)(0x8000 + tile_id * 16);
    else
        tile_addr = (mn_u16)(0x9000 + (mn_i8)tile_id * 16);

    return tile_row_pixel_(emu, (mn_u16)(tile_addr + 2 * (y & 7)), (mn_u8)(x & 7));
}

static inline mn_u8 apply_palette_(mn_u8 palette, mn_u8 color) {
    return (mn_u8)((palette >> (color * 2)) & 0x03);
}

// Fills `line` with shades and `bg_colors` with the color IDs before the palette,
// which sprites need for their priority.
static void draw_background_(MN_Emu* emu, MN_PPU* ppu, mn_u8* line, mn_u8* bg_colors) {
    // LCDC bit 0 turns off the background and the window: both are blank.
    if (!(ppu->LCDC & 0x01)) {
        for (mn_u8 x = 0; x < MN_WIDTH; x++) {
            bg_colors[x] = 0;
            line[x] = 0;
        }
        return;
    }

    mn_u16 bg_map = (ppu->LCDC & 0x08) ? 0x9C00 : 0x9800;
    mn_u16 win_map = (ppu->LCDC & 0x40) ? 0x9C00 : 0x9800;
    mn_i16 win_x = (mn_i16)(ppu->WX - 7);
    mn_bool win_enabled =
        (mn_bool)((ppu->LCDC & 0x20) && ppu->window_triggered && win_x < MN_WIDTH);
    mn_u8 bg_y = (mn_u8)(ppu->LY + ppu->SCY);

    for (mn_u8 x = 0; x < MN_WIDTH; x++) {
        if (win_enabled && x >= win_x)
            bg_colors[x] = bg_pixel_(emu, ppu, win_map, (mn_u8)(x - win_x), ppu->window_line);
        else
            bg_colors[x] = bg_pixel_(emu, ppu, bg_map, (mn_u8)(x + ppu->SCX), bg_y);
        line[x] = apply_palette_(ppu->BGP, bg_colors[x]);
    }

    // The window has its own line counter. It only counts lines that show it.
    if (win_enabled)
        ppu->window_line++;
}

static void draw_sprites_(MN_Emu* emu, MN_PPU* ppu, mn_u8* line, const mn_u8* bg_colors) {
    if (!(ppu->LCDC & 0x02))
        return;

    mn_u8 height = (ppu->LCDC & 0x04) ? 16 : 8;
    mn_bool taken[MN_WIDTH];
    for (mn_u8 x = 0; x < MN_WIDTH; x++)
        taken[x] = MN_FALSE;

    for (mn_u8 i = 0; i < ppu->sprite_count; i++) {
        const MN_Sprite* sprite = &ppu->sprites[i];
        // The mask matters if the game changed the sprite size after the OAM scan.
        mn_u8 row = (mn_u8)((ppu->LY + 16 - sprite->y) & (height - 1));
        if (sprite->attributes & 0x40)
            row = (mn_u8)(height - 1 - row);

        mn_u8 tile = height == 16 ? (mn_u8)(sprite->tile & 0xFE) : sprite->tile;
        mn_u16 row_addr = (mn_u16)(0x8000 + tile * 16 + 2 * row);
        mn_u8 palette = (sprite->attributes & 0x10) ? ppu->OBP1 : ppu->OBP0;

        for (mn_u8 s = 0; s < 8; s++) {
            mn_i16 x = (mn_i16)(sprite->x - 8 + s);
            if (x < 0 || x >= MN_WIDTH || taken[x])
                continue;

            mn_u8 col = (sprite->attributes & 0x20) ? (mn_u8)(7 - s) : s;
            mn_u8 color = tile_row_pixel_(emu, row_addr, col);
            if (color == 0)
                continue;

            // The first sprite takes the pixel even when the background covers it,
            // so it also hides the sprites after it.
            taken[x] = MN_TRUE;
            if (!(sprite->attributes & 0x80) || bg_colors[x] == 0)
                line[x] = apply_palette_(palette, color);
        }
    }
}

static void draw_scanline(MN_Emu* emu, MN_PPU* ppu) {
    mn_u8* line = &ppu->framebuffer[ppu->LY * MN_WIDTH];
    mn_u8 bg_colors[MN_WIDTH];

    draw_background_(emu, ppu, line, bg_colors);
    draw_sprites_(emu, ppu, line, bg_colors);
}

// NOT CYCLE ACCURATE: a whole line is drawn at the end of a fixed-length mode 3.
void mn_ppu_tick(MN_Emu* emu) {
    MN_PPU* ppu = &emu->ppu;

    if (!(ppu->LCDC & 0x80))
        return;

    ppu->mode_clock++;
    switch (ppu->mode) {
        case MN_OAM_scan:
            if (ppu->mode_clock < MN_OAM_CYCLES)
                return;
            if (ppu->LY == ppu->WY)
                ppu->window_triggered = MN_TRUE;
            oam_scan(emu, ppu);
            ppu->mode = MN_HDraw;
            break;
        case MN_HDraw:
            if (ppu->mode_clock < MN_MIN_DRAW_CYCLES)
                return;
            draw_scanline(emu, ppu);
            ppu->mode = MN_HBlank;
            break;
        case MN_HBlank:
            if (ppu->mode_clock < MN_HBLANK_CYCLES)
                return;
            ppu->LY++;
            if (ppu->LY == MN_HEIGHT) {
                ppu->mode = MN_VBlank;
                emu->mem.IO[0x0F] |= (1 << 0);
                for (mn_size i = 0; i < MN_WIDTH * MN_HEIGHT; i++)
                    ppu->screen[i] = ppu->framebuffer[i];
            } else
                ppu->mode = MN_OAM_scan;
            break;
        case MN_VBlank:
            if (ppu->mode_clock < MN_SCANLINE_CYCLES)
                return;
            ppu->LY++;
            if (ppu->LY > 153) {
                ppu->LY = 0;
                ppu->mode = MN_OAM_scan;
                ppu->window_line = 0;
                ppu->window_triggered = MN_FALSE;
            }
            break;
        default: return;
    }

    // STAT only changes together with the mode or LY.
    ppu->mode_clock = 0;
    mn_ppu_update_stat_(emu);
}

// Sets the fields that snapshots do not store. The window can be wrong only until
// the next frame, and only if the game moved WY during the saved frame.
void mn_ppu_state_loaded(MN_Emu* emu) {
    MN_PPU* ppu = &emu->ppu;

    ppu->window_triggered = (mn_bool)(ppu->LY < MN_HEIGHT && ppu->LY >= ppu->WY);
    for (mn_size i = 0; i < MN_WIDTH * MN_HEIGHT; i++)
        ppu->screen[i] = ppu->framebuffer[i];
}
