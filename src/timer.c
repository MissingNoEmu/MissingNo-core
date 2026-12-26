#include "internal/timer.h"
#include "internal/emulator.h"

static mn_u16 mn_timer_mask_(mn_u8 tac) {
    switch (tac & 0x03) {
        case 0: return (1 << 9);
        case 1: return (1 << 3);
        case 2: return (1 << 5);
        default: return (1 << 7);
    }
}

void mn_timer_tick(MN_Emu* emu) {
    MN_Mem_Data* mem = &emu->mem;
    mn_u8 tac = mem->IO[0x07];
    mn_u16 mask = mn_timer_mask_(tac);
    mn_bool old_signal = (mn_bool)((mem->timer_counter & mask) != 0);

    mem->timer_counter++;
    mem->IO[0x04] = (mn_u8)(mem->timer_counter >> 8);

    if (!(tac & 0x04))
        return;

    mn_bool new_signal = (mn_bool)((mem->timer_counter & mask) != 0);
    if (old_signal && !new_signal) {
        mn_u8 tima = (mn_u8)(mem->IO[0x05] + 1);
        if (tima == 0) {
            mem->IO[0x05] = mem->IO[0x06];
            mem->IO[0x0F] |= (1 << 2);
        } else
            mem->IO[0x05] = tima;
    }
}

void mn_timer_io_write(MN_Emu* emu, mn_u16 loc, mn_u8 val) {
    MN_Mem_Data* mem = &emu->mem;

    switch (loc) {
        case 0xFF04:
            mem->timer_counter = 0;
            mem->IO[0x04] = 0;
            break;
        case 0xFF05: mem->IO[0x05] = val; break;
        case 0xFF06: mem->IO[0x06] = val; break;
        case 0xFF07: mem->IO[0x07] = (mn_u8)(0xF8 | (val & 0x07)); break;
        default: break;
    }
}
