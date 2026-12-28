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
    mn_startup_init_post_boot(ctx);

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
