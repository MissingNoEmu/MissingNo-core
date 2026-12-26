#ifndef EMULATOR_H
#define EMULATOR_H

#include "MissingNo/MissingNo.h"
#include "memory.h"
#include "ppu.h"

typedef enum {
    MN_Regs_A,
    MN_Regs_F,
    MN_Regs_B,
    MN_Regs_C,
    MN_Regs_D,
    MN_Regs_E,
    MN_Regs_H,
    MN_Regs_L
} MN_Regs;

typedef struct MN_Emu {
    mn_u8 ROM[0x200000];
    mn_u8 r[8];
    mn_u16 SP;
    mn_u16 PC;
    mn_u8 cpu_cycles;
    mn_bool ime;
    mn_bool ime_delay;
    mn_bool halted;
    mn_bool stopped;
    mn_bool halt_bug;

    MN_Inputs inputs;
    mn_u8 input_lines;

    MN_Mem_Data mem;
    MN_PPU ppu;
} MN_Emu;

static inline void mn_push16_(MN_Emu* emu, mn_u16 v);
static inline mn_u16 mn_pop16_(MN_Emu* emu);
static inline mn_u8 mn_fetch8_(MN_Emu* emu);
static inline mn_u16 mn_fetch16_(MN_Emu* emu);
void mn_emulator_execution_loop(MN_Emu* emu);

#endif
