#include "internal/mbc.h"
#include "internal/emulator.h"

static void mn_mbc1_update_banks_(MN_Emu* emu) {
    MN_MBC1_Data* data = &emu->mem.mbc_data.MBC1;
    mn_u8 rom_bank = data->lo;

    if (data->mode == MN_MBC1_Mode_16_8)
        rom_bank = (mn_u8)((data->hi << 5) | data->lo);

    emu->mem.ROM_bank = (mn_size)rom_bank * 0x4000;
    emu->mem.RAM_bank = (data->mode == MN_MBC1_Mode_32_4) ? (mn_size)data->hi * 0x2000 : 0;
}

static void mn_mbc1_write_(MN_Emu* emu, mn_u16 loc, mn_u8 val) {
    MN_MBC1_Data* data = &emu->mem.mbc_data.MBC1;

    if (loc < 0x2000)
        data->ram_enabled = ((val & 0x0F) == 0x0A);
    else if (loc < 0x4000) {
        data->lo = val & 0x1F;
        if (data->lo == 0)
            data->lo = 1;
        mn_mbc1_update_banks_(emu);
    } else if (loc < 0x6000) {
        data->hi = val & 0x03;
        mn_mbc1_update_banks_(emu);
    } else if (loc < 0x8000) {
        data->mode = val & 0x01;
        mn_mbc1_update_banks_(emu);
    }
}

static void mn_mbc2_write_(MN_Emu* emu, mn_u16 loc, mn_u8 val) {
    MN_MBC2_Data* data = &emu->mem.mbc_data.MBC2;
    mn_u8 A8 = (mn_u8)((loc & 0x0100) >> 8);

    if (loc < 0x4000) {
        if (A8) {
            val &= 0x0F;
            if (!val)
                val++;

            emu->mem.ROM_bank = (mn_size)val * 0x4000;
        } else {
            data->ram_enabled = ((val & 0x0F) == 0x0A);
        }
    }
}

static void mn_mbc3_write_(MN_Emu* emu, mn_u16 loc, mn_u8 val) {
    MN_MBC3_Data* data = &emu->mem.mbc_data.MBC3;

    if (loc < 0x2000)
        data->ram_rtc_enabled = ((val & 0x0F) == 0x0A);
    else if (loc < 0x4000) {
        mn_u8 bank = val & 0x7F;
        if (bank == 0)
            bank = 1;

        data->rom_bank = bank;
        emu->mem.ROM_bank = (mn_size)bank * 0x4000;
    } else if (loc < 0x6000) {
        data->ram_rtc_select = val;

        if (val <= 0x03)
            emu->mem.RAM_bank = (mn_size)val * 0x2000;
    } else if (loc < 0x8000) {
        if (data->latch_state == 0x00 && val == 0x01) {
            for (mn_u8 i = 0; i < 5; ++i)
                data->latched_regs[i] = data->rtc_regs[i];
        }
        data->latch_state = val;
    }
}

static void mn_mbc5_update_rombank_(MN_Emu* emu) {
    MN_MBC5_Data* data = &emu->mem.mbc_data.MBC5;

    mn_u16 bank = ((mn_u16)data->rom_bank_hi << 8) | data->rom_bank_lo;
    emu->mem.ROM_bank = (mn_size)bank * 0x4000;
}

static void mn_mbc5_write_(MN_Emu* emu, mn_u16 loc, mn_u8 val) {
    MN_MBC5_Data* data = &emu->mem.mbc_data.MBC5;

    if (loc < 0x2000)
        data->ram_enabled = ((val & 0x0F) == 0x0A);
    else if (loc < 0x3000) {
        data->rom_bank_lo = val;
        mn_mbc5_update_rombank_(emu);
    } else if (loc < 0x4000) {
        data->rom_bank_hi = val & 0x01;
        mn_mbc5_update_rombank_(emu);
    } else if (loc < 0x6000) {
        data->ram_bank = val & 0x0F;
        emu->mem.RAM_bank = (mn_size)data->ram_bank * 0x2000;
    }
}

void mn_mbc_write(MN_Emu* emu, mn_u16 loc, mn_u8 val) {
    switch (emu->mem.mbc_type) {
        case MN_MBC1: mn_mbc1_write_(emu, loc, val); break;
        case MN_MBC2: mn_mbc2_write_(emu, loc, val); break;
        case MN_MBC3: mn_mbc3_write_(emu, loc, val); break;
        case MN_MBC5: mn_mbc5_write_(emu, loc, val); break;
        case MN_MBCNONE: break;
    }
}

mn_u8 mn_mbc_ram_read(MN_Emu* emu, mn_u16 loc) {
    MN_Mem_Data* mem = &emu->mem;
    mn_size offset = (mn_size)(loc - 0xA000);

    switch (mem->mbc_type) {
        case MN_MBC1:
            if (!mem->mbc_data.MBC1.ram_enabled)
                return 0xFF;
            return mem->cart_mem[mem->RAM_bank + offset];

        case MN_MBC2:
            if (!mem->mbc_data.MBC2.ram_enabled)
                return 0xFF;
            return mem->cart_mem[offset & 0x01FF] | 0xF0;

        case MN_MBC3: {
            MN_MBC3_Data* data = &mem->mbc_data.MBC3;
            if (!data->ram_rtc_enabled)
                return 0xFF;
            if (data->ram_rtc_select <= 0x03)
                return mem->cart_mem[mem->RAM_bank + offset];
            if (data->ram_rtc_select >= 0x08 && data->ram_rtc_select <= 0x0C)
                return data->latched_regs[data->ram_rtc_select - 0x08];
            return 0xFF;
        }

        case MN_MBC5:
            if (!mem->mbc_data.MBC5.ram_enabled)
                return 0xFF;
            return mem->cart_mem[mem->RAM_bank + offset];

        default: return 0xFF;
    }
}

void mn_mbc_ram_write(MN_Emu* emu, mn_u16 loc, mn_u8 val) {
    MN_Mem_Data* mem = &emu->mem;
    mn_size offset = (mn_size)(loc - 0xA000);

    switch (mem->mbc_type) {
        case MN_MBC1:
            if (mem->mbc_data.MBC1.ram_enabled)
                mem->cart_mem[mem->RAM_bank + offset] = val;
            break;

        case MN_MBC2:
            if (mem->mbc_data.MBC2.ram_enabled)
                mem->cart_mem[offset & 0x01FF] = val & 0x0F;
            break;

        case MN_MBC3: {
            MN_MBC3_Data* data = &mem->mbc_data.MBC3;
            if (!data->ram_rtc_enabled)
                break;
            if (data->ram_rtc_select <= 0x03)
                mem->cart_mem[mem->RAM_bank + offset] = val;
            else if (data->ram_rtc_select >= 0x08 && data->ram_rtc_select <= 0x0C)
                data->rtc_regs[data->ram_rtc_select - 0x08] = val;
            break;
        }

        case MN_MBC5:
            if (mem->mbc_data.MBC5.ram_enabled)
                mem->cart_mem[mem->RAM_bank + offset] = val;
            break;

        default: break;
    }
}
