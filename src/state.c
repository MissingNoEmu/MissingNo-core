#include "internal/state.h"
#include "internal/emulator.h"

#define MN_STATE_VERSION ((mn_size)1)
#define MN_STATE_HEADER_SIZE ((mn_size)24)
#define MN_STATE_PAYLOAD_SIZE                                                                      \
    ((mn_size)8 + 2 + 2 + 1 + 5 + 8 + 1 + 0x2000 + 0x7F + 0x20000 + 0x2000 + 0x7F + 0xA0 + 1 + 1 + \
     4 + 1 + 14 + 4 + 4 + 4 + 2 + 11 + 1 + 2 + 1 + 40 + 1 + 1 + (MN_WIDTH * MN_HEIGHT))

static void mn_state_write_u8_(mn_u8* buffer, mn_size* offset, mn_u8 value) {
    buffer[(*offset)++] = value;
}

static mn_u8 mn_state_read_u8_(const mn_u8* buffer, mn_size* offset) {
    return buffer[(*offset)++];
}

static void mn_state_write_u16_(mn_u8* buffer, mn_size* offset, mn_u16 value) {
    mn_state_write_u8_(buffer, offset, (mn_u8)(value & 0xFF));
    mn_state_write_u8_(buffer, offset, (mn_u8)((value >> 8) & 0xFF));
}

static mn_u16 mn_state_read_u16_(const mn_u8* buffer, mn_size* offset) {
    mn_u16 lo = mn_state_read_u8_(buffer, offset);
    mn_u16 hi = mn_state_read_u8_(buffer, offset);
    return (mn_u16)(lo | (hi << 8));
}

static void mn_state_write_u32_(mn_u8* buffer, mn_size* offset, mn_size value) {
    for (mn_u8 i = 0; i < 4; i++)
        mn_state_write_u8_(buffer, offset, (mn_u8)((value >> (i * 8)) & 0xFF));
}

static mn_size mn_state_read_u32_(const mn_u8* buffer, mn_size* offset) {
    mn_size value = 0;
    for (mn_u8 i = 0; i < 4; i++)
        value |= (mn_size)mn_state_read_u8_(buffer, offset) << (i * 8);
    return value;
}

static void mn_state_write_bool_(mn_u8* buffer, mn_size* offset, mn_bool value) {
    mn_state_write_u8_(buffer, offset, (mn_u8)(value ? 1 : 0));
}

static mn_bool mn_state_read_bool_(const mn_u8* buffer, mn_size* offset, mn_bool* out) {
    mn_u8 value = mn_state_read_u8_(buffer, offset);
    if (value > 1)
        return MN_FALSE;
    *out = (mn_bool)value;
    return MN_TRUE;
}

static void mn_state_write_bytes_(mn_u8* buffer, mn_size* offset, const mn_u8* src, mn_size count) {
    for (mn_size i = 0; i < count; i++)
        mn_state_write_u8_(buffer, offset, src[i]);
}

static void mn_state_read_bytes_(const mn_u8* buffer, mn_size* offset, mn_u8* dst, mn_size count) {
    if (!dst) {
        *offset += count;
        return;
    }
    for (mn_size i = 0; i < count; i++)
        dst[i] = mn_state_read_u8_(buffer, offset);
}

static mn_size mn_state_fnv1a_(const mn_u8* data, mn_size length) {
    mn_size hash = (mn_size)0x811C9DC5;
    for (mn_size i = 0; i < length; i++) {
        hash ^= (mn_size)data[i];
        hash = (hash * (mn_size)0x01000193) & (mn_size)0xFFFFFFFF;
    }
    return hash;
}

static void mn_state_write_payload_(const MN_Emu* emu, mn_u8* buffer, mn_size* offset) {
    for (mn_u8 i = 0; i < 8; i++)
        mn_state_write_u8_(buffer, offset, emu->r[i]);
    mn_state_write_u16_(buffer, offset, emu->SP);
    mn_state_write_u16_(buffer, offset, emu->PC);
    mn_state_write_u8_(buffer, offset, emu->cpu_cycles);
    mn_state_write_bool_(buffer, offset, emu->ime);
    mn_state_write_bool_(buffer, offset, emu->ime_delay);
    mn_state_write_bool_(buffer, offset, emu->halted);
    mn_state_write_bool_(buffer, offset, emu->stopped);
    mn_state_write_bool_(buffer, offset, emu->halt_bug);

    mn_state_write_bool_(buffer, offset, emu->inputs.DPadL);
    mn_state_write_bool_(buffer, offset, emu->inputs.DPadR);
    mn_state_write_bool_(buffer, offset, emu->inputs.DPadU);
    mn_state_write_bool_(buffer, offset, emu->inputs.DPadD);
    mn_state_write_bool_(buffer, offset, emu->inputs.A);
    mn_state_write_bool_(buffer, offset, emu->inputs.B);
    mn_state_write_bool_(buffer, offset, emu->inputs.Select);
    mn_state_write_bool_(buffer, offset, emu->inputs.Start);
    mn_state_write_u8_(buffer, offset, emu->input_lines);

    mn_state_write_bytes_(buffer, offset, emu->mem.internal_mem, sizeof(emu->mem.internal_mem));
    mn_state_write_bytes_(
        buffer, offset, emu->mem.sec_internal_mem, sizeof(emu->mem.sec_internal_mem)
    );
    mn_state_write_bytes_(buffer, offset, emu->mem.cart_mem, sizeof(emu->mem.cart_mem));
    mn_state_write_bytes_(buffer, offset, emu->mem.VRAM, sizeof(emu->mem.VRAM));
    mn_state_write_bytes_(buffer, offset, emu->mem.IO, sizeof(emu->mem.IO));
    mn_state_write_bytes_(buffer, offset, emu->mem.SAB, sizeof(emu->mem.SAB));
    mn_state_write_u8_(buffer, offset, emu->mem.interr_en);

    mn_u8 mbc_type = (mn_u8)emu->mem.mbc_type;
    mn_state_write_u8_(buffer, offset, mbc_type);

    if (mbc_type == MN_MBC1) {
        mn_state_write_u8_(buffer, offset, (mn_u8)emu->mem.mbc_data.MBC1.mode);
        mn_state_write_u8_(buffer, offset, emu->mem.mbc_data.MBC1.lo);
        mn_state_write_u8_(buffer, offset, emu->mem.mbc_data.MBC1.hi);
        mn_state_write_bool_(buffer, offset, emu->mem.mbc_data.MBC1.ram_enabled);
    } else {
        mn_state_write_u32_(buffer, offset, 0);
    }

    mn_state_write_bool_(
        buffer, offset, mbc_type == MN_MBC2 ? emu->mem.mbc_data.MBC2.ram_enabled : MN_FALSE
    );

    if (mbc_type == MN_MBC3) {
        mn_state_write_u8_(buffer, offset, emu->mem.mbc_data.MBC3.rom_bank);
        mn_state_write_u8_(buffer, offset, emu->mem.mbc_data.MBC3.ram_rtc_select);
        mn_state_write_u8_(buffer, offset, emu->mem.mbc_data.MBC3.latch_state);
        mn_state_write_bytes_(
            buffer, offset, emu->mem.mbc_data.MBC3.rtc_regs, sizeof(emu->mem.mbc_data.MBC3.rtc_regs)
        );
        mn_state_write_bytes_(
            buffer, offset, emu->mem.mbc_data.MBC3.latched_regs,
            sizeof(emu->mem.mbc_data.MBC3.latched_regs)
        );
        mn_state_write_bool_(buffer, offset, emu->mem.mbc_data.MBC3.ram_rtc_enabled);
    } else {
        for (mn_u8 i = 0; i < 14; i++)
            mn_state_write_u8_(buffer, offset, 0);
    }

    if (mbc_type == MN_MBC5) {
        mn_state_write_u8_(buffer, offset, emu->mem.mbc_data.MBC5.rom_bank_lo);
        mn_state_write_u8_(buffer, offset, emu->mem.mbc_data.MBC5.rom_bank_hi);
        mn_state_write_u8_(buffer, offset, emu->mem.mbc_data.MBC5.ram_bank);
        mn_state_write_bool_(buffer, offset, emu->mem.mbc_data.MBC5.ram_enabled);
    } else {
        mn_state_write_u32_(buffer, offset, 0);
    }

    mn_state_write_u32_(buffer, offset, emu->mem.ROM_bank);
    mn_state_write_u32_(buffer, offset, emu->mem.RAM_bank);
    mn_state_write_u16_(buffer, offset, emu->mem.timer_counter);

    mn_state_write_u8_(buffer, offset, emu->ppu.LCDC);
    mn_state_write_u8_(buffer, offset, emu->ppu.STAT);
    mn_state_write_u8_(buffer, offset, emu->ppu.SCY);
    mn_state_write_u8_(buffer, offset, emu->ppu.SCX);
    mn_state_write_u8_(buffer, offset, emu->ppu.LY);
    mn_state_write_u8_(buffer, offset, emu->ppu.LYC);
    mn_state_write_u8_(buffer, offset, emu->ppu.BGP);
    mn_state_write_u8_(buffer, offset, emu->ppu.OBP0);
    mn_state_write_u8_(buffer, offset, emu->ppu.OBP1);
    mn_state_write_u8_(buffer, offset, emu->ppu.WY);
    mn_state_write_u8_(buffer, offset, emu->ppu.WX);
    mn_state_write_u8_(buffer, offset, (mn_u8)emu->ppu.mode);
    mn_state_write_u16_(buffer, offset, emu->ppu.mode_clock);
    mn_state_write_bool_(buffer, offset, emu->ppu.stat_line);

    for (mn_u8 i = 0; i < 10; i++) {
        mn_state_write_u8_(buffer, offset, emu->ppu.sprites[i].y);
        mn_state_write_u8_(buffer, offset, emu->ppu.sprites[i].x);
        mn_state_write_u8_(buffer, offset, emu->ppu.sprites[i].tile);
        mn_state_write_u8_(buffer, offset, emu->ppu.sprites[i].attributes);
    }

    mn_state_write_u8_(buffer, offset, emu->ppu.sprite_count);
    mn_state_write_u8_(buffer, offset, emu->ppu.window_line);
    mn_state_write_bytes_(buffer, offset, emu->ppu.framebuffer, sizeof(emu->ppu.framebuffer));
}

static mn_bool mn_state_apply_payload_(MN_Emu* emu, const mn_u8* payload) {
    mn_size offset = 0;
    mn_bool bv;

    for (mn_u8 i = 0; i < 8; i++) {
        mn_u8 value = mn_state_read_u8_(payload, &offset);
        if (emu)
            emu->r[i] = value;
    }

    mn_u16 sp = mn_state_read_u16_(payload, &offset);
    mn_u16 pc = mn_state_read_u16_(payload, &offset);
    mn_u8 cpu_cycles = mn_state_read_u8_(payload, &offset);
    if (emu) {
        emu->SP = sp;
        emu->PC = pc;
        emu->cpu_cycles = cpu_cycles;
    }

    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->ime = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->ime_delay = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->halted = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->stopped = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->halt_bug = bv;

    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->inputs.DPadL = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->inputs.DPadR = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->inputs.DPadU = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->inputs.DPadD = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->inputs.A = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->inputs.B = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->inputs.Select = bv;
    if (!mn_state_read_bool_(payload, &offset, &bv))
        return MN_FALSE;
    if (emu)
        emu->inputs.Start = bv;

    mn_u8 input_lines = mn_state_read_u8_(payload, &offset);
    if (emu)
        emu->input_lines = input_lines;

    mn_state_read_bytes_(
        payload, &offset, emu ? emu->mem.internal_mem : 0, sizeof(emu->mem.internal_mem)
    );
    mn_state_read_bytes_(
        payload, &offset, emu ? emu->mem.sec_internal_mem : 0, sizeof(emu->mem.sec_internal_mem)
    );
    mn_state_read_bytes_(payload, &offset, emu ? emu->mem.cart_mem : 0, sizeof(emu->mem.cart_mem));
    mn_state_read_bytes_(payload, &offset, emu ? emu->mem.VRAM : 0, sizeof(emu->mem.VRAM));
    mn_state_read_bytes_(payload, &offset, emu ? emu->mem.IO : 0, sizeof(emu->mem.IO));
    mn_state_read_bytes_(payload, &offset, emu ? emu->mem.SAB : 0, sizeof(emu->mem.SAB));

    mn_u8 interr_en = mn_state_read_u8_(payload, &offset);
    if (emu)
        emu->mem.interr_en = interr_en;

    mn_u8 mbc_type = mn_state_read_u8_(payload, &offset);
    if (mbc_type > MN_MBC5)
        return MN_FALSE;
    if (emu)
        emu->mem.mbc_type = (MN_MBC_Type)mbc_type;

    mn_u8 mbc1_mode = mn_state_read_u8_(payload, &offset);
    mn_u8 mbc1_lo = mn_state_read_u8_(payload, &offset);
    mn_u8 mbc1_hi = mn_state_read_u8_(payload, &offset);
    mn_bool mbc1_ram_enabled;
    if (!mn_state_read_bool_(payload, &offset, &mbc1_ram_enabled))
        return MN_FALSE;
    if (mbc1_mode > MN_MBC1_Mode_32_4 || mbc1_lo > 0x1F || mbc1_hi > 0x03)
        return MN_FALSE;

    mn_bool mbc2_ram_enabled;
    if (!mn_state_read_bool_(payload, &offset, &mbc2_ram_enabled))
        return MN_FALSE;

    mn_u8 mbc3_rom_bank = mn_state_read_u8_(payload, &offset);
    mn_u8 mbc3_ram_rtc_select = mn_state_read_u8_(payload, &offset);
    mn_u8 mbc3_latch_state = mn_state_read_u8_(payload, &offset);
    mn_u8 mbc3_rtc_regs[5];
    mn_u8 mbc3_latched_regs[5];
    mn_state_read_bytes_(payload, &offset, mbc3_rtc_regs, sizeof(mbc3_rtc_regs));
    mn_state_read_bytes_(payload, &offset, mbc3_latched_regs, sizeof(mbc3_latched_regs));
    mn_bool mbc3_ram_rtc_enabled;
    if (!mn_state_read_bool_(payload, &offset, &mbc3_ram_rtc_enabled))
        return MN_FALSE;
    if (mbc3_rom_bank > 0x7F)
        return MN_FALSE;

    mn_u8 mbc5_rom_bank_lo = mn_state_read_u8_(payload, &offset);
    mn_u8 mbc5_rom_bank_hi = mn_state_read_u8_(payload, &offset);
    mn_u8 mbc5_ram_bank = mn_state_read_u8_(payload, &offset);
    mn_bool mbc5_ram_enabled;
    if (!mn_state_read_bool_(payload, &offset, &mbc5_ram_enabled))
        return MN_FALSE;
    if (mbc5_rom_bank_hi > 0x01 || mbc5_ram_bank > 0x0F)
        return MN_FALSE;

    if (emu) {
        switch (mbc_type) {
            case MN_MBC1:
                emu->mem.mbc_data.MBC1.mode = (MN_MBC1_Mode)mbc1_mode;
                emu->mem.mbc_data.MBC1.lo = mbc1_lo;
                emu->mem.mbc_data.MBC1.hi = mbc1_hi;
                emu->mem.mbc_data.MBC1.ram_enabled = mbc1_ram_enabled;
                break;
            case MN_MBC2: emu->mem.mbc_data.MBC2.ram_enabled = mbc2_ram_enabled; break;
            case MN_MBC3:
                emu->mem.mbc_data.MBC3.rom_bank = mbc3_rom_bank;
                emu->mem.mbc_data.MBC3.ram_rtc_select = mbc3_ram_rtc_select;
                emu->mem.mbc_data.MBC3.latch_state = mbc3_latch_state;
                for (mn_u8 i = 0; i < 5; i++) {
                    emu->mem.mbc_data.MBC3.rtc_regs[i] = mbc3_rtc_regs[i];
                    emu->mem.mbc_data.MBC3.latched_regs[i] = mbc3_latched_regs[i];
                }
                emu->mem.mbc_data.MBC3.ram_rtc_enabled = mbc3_ram_rtc_enabled;
                break;
            case MN_MBC5:
                emu->mem.mbc_data.MBC5.rom_bank_lo = mbc5_rom_bank_lo;
                emu->mem.mbc_data.MBC5.rom_bank_hi = mbc5_rom_bank_hi;
                emu->mem.mbc_data.MBC5.ram_bank = mbc5_ram_bank;
                emu->mem.mbc_data.MBC5.ram_enabled = mbc5_ram_enabled;
                break;
            default: break;
        }
    }

    mn_size rom_bank = mn_state_read_u32_(payload, &offset);
    mn_size ram_bank = mn_state_read_u32_(payload, &offset);
    mn_u16 timer_counter = mn_state_read_u16_(payload, &offset);
    if (rom_bank > sizeof(emu->ROM) - 0x4000)
        return MN_FALSE;
    if (ram_bank > sizeof(emu->mem.cart_mem) - 0x2000)
        return MN_FALSE;
    if (emu) {
        emu->mem.ROM_bank = rom_bank;
        emu->mem.RAM_bank = ram_bank;
        emu->mem.timer_counter = timer_counter;
    }

    mn_u8 ppu_regs[11];
    for (mn_u8 i = 0; i < 11; i++)
        ppu_regs[i] = mn_state_read_u8_(payload, &offset);
    mn_u8 ppu_mode = mn_state_read_u8_(payload, &offset);
    mn_u16 ppu_mode_clock = mn_state_read_u16_(payload, &offset);
    mn_bool ppu_stat_line;
    if (ppu_mode > MN_HDraw)
        return MN_FALSE;
    if (!mn_state_read_bool_(payload, &offset, &ppu_stat_line))
        return MN_FALSE;

    MN_Sprite sprites[10];
    for (mn_u8 i = 0; i < 10; i++) {
        sprites[i].y = mn_state_read_u8_(payload, &offset);
        sprites[i].x = mn_state_read_u8_(payload, &offset);
        sprites[i].tile = mn_state_read_u8_(payload, &offset);
        sprites[i].attributes = mn_state_read_u8_(payload, &offset);
    }

    mn_u8 sprite_count = mn_state_read_u8_(payload, &offset);
    mn_u8 window_line = mn_state_read_u8_(payload, &offset);
    if (sprite_count > 10)
        return MN_FALSE;

    if (emu) {
        emu->ppu.LCDC = ppu_regs[0];
        emu->ppu.STAT = ppu_regs[1];
        emu->ppu.SCY = ppu_regs[2];
        emu->ppu.SCX = ppu_regs[3];
        emu->ppu.LY = ppu_regs[4];
        emu->ppu.LYC = ppu_regs[5];
        emu->ppu.BGP = ppu_regs[6];
        emu->ppu.OBP0 = ppu_regs[7];
        emu->ppu.OBP1 = ppu_regs[8];
        emu->ppu.WY = ppu_regs[9];
        emu->ppu.WX = ppu_regs[10];
        emu->ppu.mode = (MN_PPU_mode)ppu_mode;
        emu->ppu.mode_clock = ppu_mode_clock;
        emu->ppu.stat_line = ppu_stat_line;
        for (mn_u8 i = 0; i < 10; i++)
            emu->ppu.sprites[i] = sprites[i];
        emu->ppu.sprite_count = sprite_count;
        emu->ppu.window_line = window_line;
    }

    mn_state_read_bytes_(
        payload, &offset, emu ? emu->ppu.framebuffer : 0, sizeof(emu->ppu.framebuffer)
    );

    return offset == MN_STATE_PAYLOAD_SIZE ? MN_TRUE : MN_FALSE;
}

mn_size mn_state_size(void) {
    return MN_STATE_HEADER_SIZE + MN_STATE_PAYLOAD_SIZE;
}

mn_bool mn_state_serialize(const MissingNoCore* ctx, mn_u8* buffer, mn_size size) {
    if (!ctx || !buffer)
        return MN_FALSE;

    mn_size required = mn_state_size();
    if (size < required)
        return MN_FALSE;

    mn_size rom_size = mn_startup_ROM_size(ctx->ROM);
    if (rom_size == 0 || rom_size > sizeof(ctx->ROM))
        return MN_FALSE;

    mn_size offset = 0;
    mn_state_write_u8_(buffer, &offset, 'M');
    mn_state_write_u8_(buffer, &offset, 'N');
    mn_state_write_u8_(buffer, &offset, 'S');
    mn_state_write_u8_(buffer, &offset, 'T');
    mn_state_write_u32_(buffer, &offset, MN_STATE_VERSION);
    mn_state_write_u32_(buffer, &offset, required);
    mn_state_write_u32_(buffer, &offset, rom_size);
    mn_state_write_u32_(buffer, &offset, mn_state_fnv1a_(ctx->ROM, rom_size));
    mn_size checksum_offset = offset;
    mn_state_write_u32_(buffer, &offset, 0);

    mn_state_write_payload_(ctx, buffer, &offset);
    if (offset != required)
        return MN_FALSE;

    mn_size checksum = mn_state_fnv1a_(buffer + MN_STATE_HEADER_SIZE, MN_STATE_PAYLOAD_SIZE);
    offset = checksum_offset;
    mn_state_write_u32_(buffer, &offset, checksum);

    return MN_TRUE;
}

mn_bool mn_state_deserialize(MissingNoCore* ctx, const mn_u8* buffer, mn_size size) {
    if (!ctx || !buffer)
        return MN_FALSE;

    mn_size required = mn_state_size();
    if (size != required)
        return MN_FALSE;

    mn_size offset = 0;
    if (mn_state_read_u8_(buffer, &offset) != 'M' || mn_state_read_u8_(buffer, &offset) != 'N' ||
        mn_state_read_u8_(buffer, &offset) != 'S' || mn_state_read_u8_(buffer, &offset) != 'T')
        return MN_FALSE;

    mn_size version = mn_state_read_u32_(buffer, &offset);
    mn_size total_size = mn_state_read_u32_(buffer, &offset);
    mn_size rom_size = mn_state_read_u32_(buffer, &offset);
    mn_size rom_fingerprint = mn_state_read_u32_(buffer, &offset);
    mn_size payload_checksum = mn_state_read_u32_(buffer, &offset);
    if (version != MN_STATE_VERSION || total_size != required || offset != MN_STATE_HEADER_SIZE)
        return MN_FALSE;

    mn_size ctx_rom_size = mn_startup_ROM_size(ctx->ROM);
    if (ctx_rom_size == 0 || ctx_rom_size > sizeof(ctx->ROM) || ctx_rom_size != rom_size)
        return MN_FALSE;
    if (mn_state_fnv1a_(ctx->ROM, ctx_rom_size) != rom_fingerprint)
        return MN_FALSE;

    const mn_u8* payload = buffer + MN_STATE_HEADER_SIZE;
    if (mn_state_fnv1a_(payload, MN_STATE_PAYLOAD_SIZE) != payload_checksum)
        return MN_FALSE;

    if (!mn_state_apply_payload_(0, payload))
        return MN_FALSE;
    if (!mn_state_apply_payload_(ctx, payload))
        return MN_FALSE;
    mn_ppu_state_loaded(ctx);
    return MN_TRUE;
}
