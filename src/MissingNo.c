#include "MissingNo/MissingNo.h"
#include "internal/emulator.h"
#include "internal/startup.h"
#include "internal/inputs.h"
#include "internal/state.h"
#include "internal/timer.h"
#include "ppu.h"

mn_size missingno_cartROM_size(const mn_u8* buffer) {
    return mn_startup_ROM_size(buffer);
}

mn_size missingno_cartRAM_size(const mn_u8* buffer) {
    return mn_startup_RAM_size(buffer);
}

mn_size missingno_core_size(void) {
    return sizeof(MissingNoCore);
}

static void mn_init_post_boot_(MN_Emu* emu) {
    // DMG post-boot CPU state
    emu->r[MN_Regs_A] = 0x01;
    emu->r[MN_Regs_F] = 0xB0;
    emu->r[MN_Regs_B] = 0x00;
    emu->r[MN_Regs_C] = 0x13;
    emu->r[MN_Regs_D] = 0x00;
    emu->r[MN_Regs_E] = 0xD8;
    emu->r[MN_Regs_H] = 0x01;
    emu->r[MN_Regs_L] = 0x4D;
    emu->SP = 0xFFFE;
    emu->PC = 0x0100;

    // Post-boot IO register values (DMG)
    emu->mem.IO[0x00] = 0xCF; // P1
    emu->mem.IO[0x01] = 0x00; // SB
    emu->mem.IO[0x02] = 0x7E; // SC
    emu->mem.IO[0x04] = 0xAB; // DIV
    emu->mem.IO[0x05] = 0x00; // TIMA
    emu->mem.IO[0x06] = 0x00; // TMA
    emu->mem.IO[0x07] = 0xF8; // TAC
    emu->mem.IO[0x0F] = 0xE1; // IF
    emu->mem.timer_counter = 0xAB00;
    emu->input_lines = 0x0F;

    emu->mem.IO[0x40] = 0x91; // LCDC
    emu->mem.IO[0x41] = 0x85; // STAT
    emu->mem.IO[0x42] = 0x00; // SCY
    emu->mem.IO[0x43] = 0x00; // SCX
    emu->mem.IO[0x44] = 0x00; // LY
    emu->mem.IO[0x45] = 0x00; // LYC
    emu->mem.IO[0x47] = 0xFC; // BGP
    emu->mem.IO[0x48] = 0xFF; // OBP0
    emu->mem.IO[0x49] = 0xFF; // OBP1
    emu->mem.IO[0x4A] = 0x00; // WY
    emu->mem.IO[0x4B] = 0x00; // WX

    // Keep the PPU mirror in sync with the post-boot IO state
    emu->ppu.LCDC = 0x91;
    emu->ppu.STAT = 0x85;
    emu->ppu.SCY = 0x00;
    emu->ppu.SCX = 0x00;
    emu->ppu.LY = 0x00;
    emu->ppu.LYC = 0x00;
    emu->ppu.BGP = 0xFC;
    emu->ppu.OBP0 = 0xFF;
    emu->ppu.OBP1 = 0xFF;
    emu->ppu.WY = 0x00;
    emu->ppu.WX = 0x00;
}

mn_bool missingno_init(MissingNoCore* ctx, const mn_u8* buffer) {
    if (!ctx || !buffer)
        return MN_FALSE;

    mn_size rom_size = mn_startup_ROM_size(buffer);
    if (rom_size == 0 || rom_size > sizeof(ctx->ROM))
        return MN_FALSE;

    mn_u8* core_bytes = (mn_u8*)ctx;
    for (mn_size i = 0; i < sizeof(*ctx); i++)
        core_bytes[i] = 0;

    for (mn_size i = 0; i < rom_size; i++)
        ctx->ROM[i] = buffer[i];

    MN_Cartridge_Type t = mn_startup_cartridge_type(ctx->ROM);

    if (1 <= t && t <= 3)
        ctx->mem.mbc_type = MN_MBC1;
    else if (4 <= t && t <= 5)
        ctx->mem.mbc_type = MN_MBC2;
    else if (11 <= t && t <= 15)
        ctx->mem.mbc_type = MN_MBC3;
    else if (16 <= t && t <= 21)
        ctx->mem.mbc_type = MN_MBC5;
    else
        ctx->mem.mbc_type = MN_MBCNONE;

    ctx->mem.ROM_bank = 0x4000;
    ctx->mem.RAM_bank = 0x0000;

    switch (ctx->mem.mbc_type) {
        case MN_MBC1: ctx->mem.mbc_data.MBC1.lo = 1; break;
        case MN_MBC3: ctx->mem.mbc_data.MBC3.rom_bank = 1; break;
        case MN_MBC5: ctx->mem.mbc_data.MBC5.rom_bank_lo = 1; break;
        default: break;
    }

    mn_ppu_init(&ctx->ppu);
    mn_init_post_boot_(ctx);

    return MN_TRUE;
}

MissingNo_Verification missingno_verify(MissingNoCore* ctx) {
    if (!mn_startup_graphics_check(ctx->ROM))
        return MN_NINTENDO_GRAPHIC;

    if (!mn_startup_header_checksum(ctx->ROM))
        return MN_HEADER_CHECKSUM;

    if (!mn_startup_global_checksum(ctx->ROM))
        return MN_GLOBAL_CHECKSUM;

    return MN_OK;
}

void missingno_game_title(MissingNoCore* ctx, char* write_back_buffer) {
    mn_startup_game_title(ctx->ROM, write_back_buffer);
}

const mn_u8* missingno_framebuffer(MissingNoCore* ctx) {
    if (!ctx)
        return 0;
    return ctx->ppu.framebuffer;
}

mn_u8* missingno_cartRAM(MissingNoCore* ctx) {
    if (!ctx)
        return 0;
    return ctx->mem.cart_mem;
}

mn_size missingno_state_size(void) {
    return mn_state_size();
}

mn_bool missingno_state_serialize(const MissingNoCore* ctx, mn_u8* buffer, mn_size size) {
    return mn_state_serialize(ctx, buffer, size);
}

mn_bool missingno_state_deserialize(MissingNoCore* ctx, const mn_u8* buffer, mn_size size) {
    return mn_state_deserialize(ctx, buffer, size);
}

void missingno_tick(MissingNoCore* ctx, const MissingNoInputs* inputs) {
    mn_inputs_update(ctx, inputs);
    mn_emulator_execution_loop(ctx);
    mn_timer_tick(ctx);
    mn_ppu_tick(ctx);
}
