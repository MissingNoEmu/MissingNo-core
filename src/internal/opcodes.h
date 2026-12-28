#ifndef OPCODES_H
#define OPCODES_H
#include "internal/emulator.h"
#include "internal/memory.h"

// 4 cpu_cycles = 1 mmachine cpu_cycles
// feel free to change the names, im js typing shi

#define MN_GET_PAIR(emu, h, l) ((emu->r[h] << 8) | emu->r[l])
#define MN_SET_PAIR(h, l, v)                                                                       \
    {                                                                                              \
        emu->r[h] = (v >> 8) & 0xFF;                                                               \
        emu->r[l] = (v) & 0xFF;                                                                    \
    }
#define MN_LD_nn_n(dest)                                                                           \
    {                                                                                              \
        emu->r[dest] = mn_memory_read(emu, emu->PC++);                                             \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LD_r1_r2(dest, src)                                                                     \
    {                                                                                              \
        emu->r[dest] = emu->r[src];                                                                \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_LD_r_HL(dest)                                                                           \
    {                                                                                              \
        emu->r[dest] = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LD_HL_r(src)                                                                            \
    {                                                                                              \
        mn_memory_write(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L), emu->r[src]);                 \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LD_r_BC(dest)                                                                           \
    {                                                                                              \
        emu->r[dest] = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_B, MN_Regs_C));                \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LD_r_DE(dest)                                                                           \
    {                                                                                              \
        emu->r[dest] = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_D, MN_Regs_E));                \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LD_BC_r(src)                                                                            \
    {                                                                                              \
        mn_memory_write(emu, MN_GET_PAIR(emu, MN_Regs_B, MN_Regs_C), emu->r[src]);                 \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LD_DE_r(src)                                                                            \
    {                                                                                              \
        mn_memory_write(emu, MN_GET_PAIR(emu, MN_Regs_D, MN_Regs_E), emu->r[src]);                 \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LD_rr_nn(h, l)                                                                          \
    {                                                                                              \
        mn_u16 val = mn_fetch16_(emu);                                                             \
        MN_SET_PAIR(h, l, val);                                                                    \
        emu->cpu_cycles += 12;                                                                     \
    }
#define MN_LD_SP_nn()                                                                              \
    {                                                                                              \
        emu->SP = mn_fetch16_(emu);                                                                \
        emu->cpu_cycles += 12;                                                                     \
    }
#define MN_LD_nn_SP()                                                                              \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        mn_memory_write(emu, addr, emu->SP & 0xFF);                                                \
        mn_memory_write(emu, addr + 1, emu->SP >> 8);                                              \
        emu->cpu_cycles += 20;                                                                     \
    }
#define MN_LD_SP_HL()                                                                              \
    {                                                                                              \
        emu->SP = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                          \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LD_HL_SP_n()                                                                            \
    {                                                                                              \
        mn_i8 n = (mn_i8)mn_memory_read(emu, emu->PC++);                                           \
        mn_u16 result = emu->SP + n;                                                               \
                                                                                                   \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if ((emu->SP & 0x0F) + (n & 0x0F) > 0x0F)                                                  \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        if ((emu->SP & 0xFF) + (n & 0xFF) > 0xFF)                                                  \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
                                                                                                   \
        MN_SET_PAIR(MN_Regs_H, MN_Regs_L, result);                                                 \
        emu->cpu_cycles += 12;                                                                     \
    }
#define MN_LDD_A_HL()                                                                              \
    {                                                                                              \
        mn_u16 hl = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                        \
        emu->r[MN_Regs_A] = mn_memory_read(emu, hl);                                               \
        hl--;                                                                                      \
        emu->r[MN_Regs_H] = hl >> 8;                                                               \
        emu->r[MN_Regs_L] = hl & 0xFF;                                                             \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LDD_HL_A()                                                                              \
    {                                                                                              \
        mn_u16 hl = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                        \
        mn_memory_write(emu, hl, emu->r[MN_Regs_A]);                                               \
        hl--;                                                                                      \
        emu->r[MN_Regs_H] = hl >> 8;                                                               \
        emu->r[MN_Regs_L] = hl & 0xFF;                                                             \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LDI_A_HL()                                                                              \
    {                                                                                              \
        mn_u16 hl = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                        \
        emu->r[MN_Regs_A] = mn_memory_read(emu, hl);                                               \
        hl++;                                                                                      \
        emu->r[MN_Regs_H] = hl >> 8;                                                               \
        emu->r[MN_Regs_L] = hl & 0xFF;                                                             \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_LDI_HL_A()                                                                              \
    {                                                                                              \
        mn_u16 hl = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                        \
        mn_memory_write(emu, hl, emu->r[MN_Regs_A]);                                               \
        hl++;                                                                                      \
        emu->r[MN_Regs_H] = hl >> 8;                                                               \
        emu->r[MN_Regs_L] = hl & 0xFF;                                                             \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_ADD_r(src)                                                                              \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = emu->r[src];                                                                     \
        mn_u16 result = a + b;                                                                     \
                                                                                                   \
        emu->r[MN_Regs_A] = (mn_u8)result;                                                         \
                                                                                                   \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        if ((a & 0x0F) + (b & 0x0F) > 0x0F)                                                        \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        if (result > 0xFF)                                                                         \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
                                                                                                   \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_ADD_HL()                                                                                \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                     \
        mn_u16 result = a + b;                                                                     \
                                                                                                   \
        emu->r[MN_Regs_A] = (mn_u8)result;                                                         \
                                                                                                   \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        if ((a & 0x0F) + (b & 0x0F) > 0x0F)                                                        \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        if (result > 0xFF)                                                                         \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
                                                                                                   \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_ADD_n()                                                                                 \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = mn_memory_read(emu, emu->PC++);                                                  \
        mn_u16 result = a + b;                                                                     \
                                                                                                   \
        emu->r[MN_Regs_A] = (mn_u8)result;                                                         \
                                                                                                   \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        if ((a & 0x0F) + (b & 0x0F) > 0x0F)                                                        \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        if (result > 0xFF)                                                                         \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
                                                                                                   \
        emu->cpu_cycles += 8;                                                                      \
    }

#define MN_ADC_r(src)                                                                              \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = emu->r[src];                                                                     \
        mn_u8 c = (emu->r[MN_Regs_F] >> 4) & 1;                                                    \
        mn_u16 result = a + b + c;                                                                 \
                                                                                                   \
        emu->r[MN_Regs_A] = (mn_u8)result;                                                         \
                                                                                                   \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        if ((a & 0x0F) + (b & 0x0F) + c > 0x0F)                                                    \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        if (result > 0xFF)                                                                         \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
                                                                                                   \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_ADC_HL()                                                                                \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                     \
        mn_u8 c = (emu->r[MN_Regs_F] >> 4) & 1;                                                    \
        mn_u16 result = a + b + c;                                                                 \
                                                                                                   \
        emu->r[MN_Regs_A] = (mn_u8)result;                                                         \
                                                                                                   \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        if ((a & 0x0F) + (b & 0x0F) + c > 0x0F)                                                    \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        if (result > 0xFF)                                                                         \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
                                                                                                   \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_ADC_n()                                                                                 \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = mn_memory_read(emu, emu->PC++);                                                  \
        mn_u8 c = (emu->r[MN_Regs_F] >> 4) & 1;                                                    \
        mn_u16 result = a + b + c;                                                                 \
                                                                                                   \
        emu->r[MN_Regs_A] = (mn_u8)result;                                                         \
                                                                                                   \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        if ((a & 0x0F) + (b & 0x0F) + c > 0x0F)                                                    \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        if (result > 0xFF)                                                                         \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
                                                                                                   \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_SUB_r(src)                                                                              \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = emu->r[src];                                                                     \
        mn_u16 result = a - b;                                                                     \
        emu->r[MN_Regs_A] = result;                                                                \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (result == 0)                                                                           \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if (a < b)                                                                                 \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        if ((a & 0x0F) < (b & 0x0F))                                                               \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_SUB_HL()                                                                                \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                     \
        mn_u16 result = a - b;                                                                     \
        emu->r[MN_Regs_A] = result;                                                                \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (result == 0)                                                                           \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if (a < b)                                                                                 \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        if ((a & 0x0F) < (b & 0x0F))                                                               \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_SUB_n()                                                                                 \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = mn_memory_read(emu, emu->PC++);                                                  \
        mn_u16 result = a - b;                                                                     \
        emu->r[MN_Regs_A] = result;                                                                \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (result == 0)                                                                           \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if (a < b)                                                                                 \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        if ((a & 0x0F) < (b & 0x0F))                                                               \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_SBC_r(src)                                                                              \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = emu->r[src];                                                                     \
        mn_u8 c = (emu->r[MN_Regs_F] >> 4) & 1;                                                    \
        mn_u8 result = a - b - c;                                                                  \
        emu->r[MN_Regs_A] = result;                                                                \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (result == 0)                                                                           \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if (a < b + c)                                                                             \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        if ((a & 0x0F) < (b & 0x0F) + c)                                                           \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_SBC_HL()                                                                                \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                     \
        mn_u8 c = (emu->r[MN_Regs_F] >> 4) & 1;                                                    \
        mn_u8 result = a - b - c;                                                                  \
        emu->r[MN_Regs_A] = result;                                                                \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (result == 0)                                                                           \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if (a < b + c)                                                                             \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        if ((a & 0x0F) < (b & 0x0F) + c)                                                           \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_SBC_n()                                                                                 \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 b = mn_memory_read(emu, emu->PC++);                                                  \
        mn_u8 c = (emu->r[MN_Regs_F] >> 4) & 1;                                                    \
        mn_u8 result = a - b - c;                                                                  \
        emu->r[MN_Regs_A] = result;                                                                \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (result == 0)                                                                           \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if (a < b + c)                                                                             \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        if ((a & 0x0F) < (b & 0x0F) + c)                                                           \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }

#define MN_AND_r(src)                                                                              \
    {                                                                                              \
        emu->r[MN_Regs_A] &= emu->r[src];                                                          \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 5);                                                             \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_AND_HL()                                                                                \
    {                                                                                              \
        emu->r[MN_Regs_A] &= mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));          \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 5);                                                             \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_AND_n()                                                                                 \
    {                                                                                              \
        emu->r[MN_Regs_A] &= mn_memory_read(emu, emu->PC++);                                       \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 5);                                                             \
        emu->cpu_cycles += 8;                                                                      \
    }

#define MN_ADD_HL_r(b)                                                                             \
    {                                                                                              \
        mn_u16 hl = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                        \
        mn_size res = (mn_size)hl + b;                                                             \
        emu->r[MN_Regs_F] &= (1 << 7);                                                             \
        if ((hl & 0x0FFF) + (b & 0x0FFF) > 0x0FFF)                                                 \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        if (res > 0xFFFF)                                                                          \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        MN_SET_PAIR(MN_Regs_H, MN_Regs_L, (mn_u16)res);                                            \
        emu->cpu_cycles += 8;                                                                      \
    }

#define MN_ADD_SP_n()                                                                              \
    {                                                                                              \
        mn_u8 n = mn_fetch8_(emu);                                                                 \
        mn_u16 sp = emu->SP;                                                                       \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if ((sp & 0x0F) + (n & 0x0F) > 0x0F)                                                       \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        if ((sp & 0xFF) + n > 0xFF)                                                                \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        emu->SP = sp + (mn_i8)n;                                                                   \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_OR_r(src)                                                                               \
    {                                                                                              \
        emu->r[MN_Regs_A] |= emu->r[src];                                                          \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_OR_HL()                                                                                 \
    {                                                                                              \
        emu->r[MN_Regs_A] |= mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));          \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_OR_n()                                                                                  \
    {                                                                                              \
        emu->r[MN_Regs_A] |= mn_memory_read(emu, emu->PC++);                                       \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_XOR_r(src)                                                                              \
    {                                                                                              \
        emu->r[MN_Regs_A] ^= emu->r[src];                                                          \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_XOR_HL()                                                                                \
    {                                                                                              \
        emu->r[MN_Regs_A] ^= mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));          \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_XOR_n()                                                                                 \
    {                                                                                              \
        emu->r[MN_Regs_A] ^= mn_memory_read(emu, emu->PC++);                                       \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == 0)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }

#define MN_CP_r(src)                                                                               \
    {                                                                                              \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[MN_Regs_A] == emu->r[src])                                                      \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if (emu->r[MN_Regs_A] < emu->r[src])                                                       \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        if ((emu->r[MN_Regs_A] & 0x0F) < (emu->r[src] & 0x0F))                                     \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
                                                                                                   \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_CP_HL()                                                                                 \
    {                                                                                              \
        emu->r[MN_Regs_F] = 0;                                                                     \
        mn_u8 b = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                     \
        if (emu->r[MN_Regs_A] == b)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if (emu->r[MN_Regs_A] < b)                                                                 \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        if ((emu->r[MN_Regs_A] & 0x0F) < (b & 0x0F))                                               \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
                                                                                                   \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_CP_n()                                                                                  \
    {                                                                                              \
        emu->r[MN_Regs_F] = 0;                                                                     \
        mn_u8 b = mn_memory_read(emu, emu->PC++);                                                  \
        if (emu->r[MN_Regs_A] == b)                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if (emu->r[MN_Regs_A] < b)                                                                 \
            emu->r[MN_Regs_F] |= (1 << 4);                                                         \
        if ((emu->r[MN_Regs_A] & 0x0F) < (b & 0x0F))                                               \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }

#define MN_INC_r(src)                                                                              \
    {                                                                                              \
        emu->r[src]++;                                                                             \
        emu->r[MN_Regs_F] &= (1 << 4);                                                             \
        if (emu->r[src] == 0)                                                                      \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        if ((emu->r[src] & 0x0F) == 0)                                                             \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 4;                                                                      \
    }

#define MN_INC_HL()                                                                                \
    {                                                                                              \
        mn_u8 hl = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                    \
        mn_memory_write(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L), ++hl);                        \
        emu->r[MN_Regs_F] &= (1 << 4);                                                             \
        if (hl == 0)                                                                               \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        if ((hl & 0x0F) == 0)                                                                      \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 12;                                                                     \
    }

#define MN_INC_rr(h, l)                                                                            \
    {                                                                                              \
        mn_u16 v = MN_GET_PAIR(emu, h, l) + 1;                                                     \
        MN_SET_PAIR(h, l, v);                                                                      \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_INC_SP()                                                                                \
    {                                                                                              \
        emu->SP++;                                                                                 \
        emu->cpu_cycles += 8;                                                                      \
    }

#define MN_DEC_r(src)                                                                              \
    {                                                                                              \
        emu->r[src]--;                                                                             \
        emu->r[MN_Regs_F] &= (1 << 4);                                                             \
        if (emu->r[src] == 0)                                                                      \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if ((emu->r[src] & 0x0F) == 0x0F)                                                          \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 4;                                                                      \
    }

#define MN_DEC_HL()                                                                                \
    {                                                                                              \
        mn_u8 hl = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                    \
        mn_memory_write(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L), --hl);                        \
        emu->r[MN_Regs_F] &= (1 << 4);                                                             \
        if (hl == 0)                                                                               \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 6);                                                             \
        if ((hl & 0x0F) == 0x0F)                                                                   \
            emu->r[MN_Regs_F] |= (1 << 5);                                                         \
        emu->cpu_cycles += 12;                                                                     \
    }

#define MN_DEC_rr(h, l)                                                                            \
    {                                                                                              \
        mn_u16 v = MN_GET_PAIR(emu, h, l) - 1;                                                     \
        MN_SET_PAIR(h, l, v);                                                                      \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_DEC_SP()                                                                                \
    {                                                                                              \
        emu->SP--;                                                                                 \
        emu->cpu_cycles += 8;                                                                      \
    }

#define MN_SWAP_r(src)                                                                             \
    {                                                                                              \
        emu->r[src] = (emu->r[src] & 0x0F) << 4 | (emu->r[src] & 0xF0) >> 4;                       \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (emu->r[src] == 0)                                                                      \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }

#define MN_SWAP_HL()                                                                               \
    {                                                                                              \
        mn_u16 addr = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                      \
        mn_u8 val = mn_memory_read(emu, addr);                                                     \
        val = (mn_u8)(((val & 0x0F) << 4) | ((val & 0xF0) >> 4));                                  \
        mn_memory_write(emu, addr, val);                                                           \
        emu->r[MN_Regs_F] = 0;                                                                     \
        if (val == 0)                                                                              \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_PUSH(h, l)                                                                              \
    {                                                                                              \
        mn_push16_(emu, MN_GET_PAIR(emu, h, l));                                                   \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_POP(h, l)                                                                               \
    {                                                                                              \
        mn_u16 v = mn_pop16_(emu);                                                                 \
        MN_SET_PAIR(h, l, v);                                                                      \
        emu->cpu_cycles += 12;                                                                     \
    }
#define MN_POP_AF()                                                                                \
    {                                                                                              \
        mn_u16 v = mn_pop16_(emu) & 0xFFF0;                                                        \
        MN_SET_PAIR(MN_Regs_A, MN_Regs_F, v);                                                      \
        emu->cpu_cycles += 12;                                                                     \
    }

// aap karlo
#define MN_DAA()                                                                                   \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 f = emu->r[MN_Regs_F];                                                               \
        if (!(f & (1 << 6))) {                                                                     \
            if ((f & (1 << 4)) || a > 0x99) {                                                      \
                a += 0x60;                                                                         \
                f |= (1 << 4);                                                                     \
            }                                                                                      \
            if ((f & (1 << 5)) || (a & 0x0F) > 0x09)                                               \
                a += 0x06;                                                                         \
        } else {                                                                                   \
            if (f & (1 << 4))                                                                      \
                a -= 0x60;                                                                         \
            if (f & (1 << 5))                                                                      \
                a -= 0x06;                                                                         \
        }                                                                                          \
        emu->r[MN_Regs_A] = a;                                                                     \
        f &= ~((1 << 7) | (1 << 5));                                                               \
        if (a == 0)                                                                                \
            f |= (1 << 7);                                                                         \
        emu->r[MN_Regs_F] = f;                                                                     \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_CPL()                                                                                   \
    {                                                                                              \
        emu->r[MN_Regs_A] = ~emu->r[MN_Regs_A];                                                    \
        emu->r[MN_Regs_F] |= (1 << 6) | (1 << 5);                                                  \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_CCF()                                                                                   \
    {                                                                                              \
        emu->r[MN_Regs_F] &= ~((1 << 6) | (1 << 5));                                               \
        emu->r[MN_Regs_F] ^= (1 << 4);                                                             \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_SCF()                                                                                   \
    {                                                                                              \
        emu->r[MN_Regs_F] &= ~((1 << 6) | (1 << 5));                                               \
        emu->r[MN_Regs_F] |= (1 << 4);                                                             \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_NOP() emu->cpu_cycles += 4;
#define MN_HALT()                                                                                  \
    {                                                                                              \
        mn_u8 pending = emu->mem.interr_en & emu->mem.IO[0x0F] & 0x1F;                             \
        if (!emu->ime && pending)                                                                  \
            emu->halt_bug = MN_TRUE;                                                               \
        else                                                                                       \
            emu->halted = MN_TRUE;                                                                 \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_STOP()                                                                                  \
    {                                                                                              \
        emu->PC++;                                                                                 \
        emu->stopped = MN_TRUE;                                                                    \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_DI()                                                                                    \
    {                                                                                              \
        emu->ime = MN_FALSE;                                                                       \
        emu->ime_delay = MN_FALSE;                                                                 \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_EI()                                                                                    \
    {                                                                                              \
        emu->ime_delay = MN_TRUE;                                                                  \
        emu->cpu_cycles += 4;                                                                      \
    }

#define MN_RLCA()                                                                                  \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 carry = (a >> 7) & 1;                                                                \
        emu->r[MN_Regs_A] = (mn_u8)((a << 1) | carry);                                             \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_RLA()                                                                                   \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 carry = (a >> 7) & 1;                                                                \
        mn_u8 old_carry = (emu->r[MN_Regs_F] >> 4) & 1;                                            \
        emu->r[MN_Regs_A] = (mn_u8)((a << 1) | old_carry);                                         \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_RRCA()                                                                                  \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 carry = a & 1;                                                                       \
        emu->r[MN_Regs_A] = (mn_u8)((a >> 1) | (a << 7));                                          \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_RRA()                                                                                   \
    {                                                                                              \
        mn_u8 a = emu->r[MN_Regs_A];                                                               \
        mn_u8 carry = a & 1;                                                                       \
        mn_u8 old_carry = (emu->r[MN_Regs_F] >> 4) & 1;                                            \
        emu->r[MN_Regs_A] = (mn_u8)((a >> 1) | (old_carry << 7));                                  \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        emu->cpu_cycles += 4;                                                                      \
    }

// 16 bit opcode CB xx
#define MN_RLC_r(src)                                                                              \
    {                                                                                              \
        mn_u8 v = emu->r[src];                                                                     \
        mn_u8 carry = (v >> 7) & 1;                                                                \
        v = (mn_u8)((v << 1) | carry);                                                             \
        emu->r[src] = v;                                                                           \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_RLC_HL()                                                                                \
    {                                                                                              \
        mn_u16 addr = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                      \
        mn_u8 v = mn_memory_read(emu, addr);                                                       \
        mn_u8 carry = (v >> 7) & 1;                                                                \
        v = (mn_u8)((v << 1) | carry);                                                             \
        mn_memory_write(emu, addr, v);                                                             \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_RL_r(src)                                                                               \
    {                                                                                              \
        mn_u8 v = emu->r[src];                                                                     \
        mn_u8 carry = (v >> 7) & 1;                                                                \
        mn_u8 old_carry = (emu->r[MN_Regs_F] >> 4) & 1;                                            \
        v = (mn_u8)((v << 1) | old_carry);                                                         \
        emu->r[src] = v;                                                                           \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_RL_HL()                                                                                 \
    {                                                                                              \
        mn_u16 addr = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                      \
        mn_u8 v = mn_memory_read(emu, addr);                                                       \
        mn_u8 carry = (v >> 7) & 1;                                                                \
        mn_u8 old_carry = (emu->r[MN_Regs_F] >> 4) & 1;                                            \
        v = (mn_u8)((v << 1) | old_carry);                                                         \
        mn_memory_write(emu, addr, v);                                                             \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_RRC_r(src)                                                                              \
    {                                                                                              \
        mn_u8 v = emu->r[src];                                                                     \
        mn_u8 carry = v & 1;                                                                       \
        v = (mn_u8)((v >> 1) | (carry << 7));                                                      \
        emu->r[src] = v;                                                                           \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_RRC_HL()                                                                                \
    {                                                                                              \
        mn_u16 addr = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                      \
        mn_u8 v = mn_memory_read(emu, addr);                                                       \
        mn_u8 carry = v & 1;                                                                       \
        v = (mn_u8)((v >> 1) | (carry << 7));                                                      \
        mn_memory_write(emu, addr, v);                                                             \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_RR_r(src)                                                                               \
    {                                                                                              \
        mn_u8 v = emu->r[src];                                                                     \
        mn_u8 carry = v & 1;                                                                       \
        mn_u8 old_carry = (emu->r[MN_Regs_F] >> 4) & 1;                                            \
        v = (mn_u8)((v >> 1) | (old_carry << 7));                                                  \
        emu->r[src] = v;                                                                           \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_RR_HL()                                                                                 \
    {                                                                                              \
        mn_u16 addr = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                      \
        mn_u8 v = mn_memory_read(emu, addr);                                                       \
        mn_u8 carry = v & 1;                                                                       \
        mn_u8 old_carry = (emu->r[MN_Regs_F] >> 4) & 1;                                            \
        v = (mn_u8)((v >> 1) | (old_carry << 7));                                                  \
        mn_memory_write(emu, addr, v);                                                             \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_SLA_r(src)                                                                              \
    {                                                                                              \
        mn_u8 v = emu->r[src];                                                                     \
        mn_u8 carry = (v >> 7) & 1;                                                                \
        v = (mn_u8)(v << 1);                                                                       \
        emu->r[src] = v;                                                                           \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_SLA_HL()                                                                                \
    {                                                                                              \
        mn_u16 addr = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                      \
        mn_u8 v = mn_memory_read(emu, addr);                                                       \
        mn_u8 carry = (v >> 7) & 1;                                                                \
        v = (mn_u8)(v << 1);                                                                       \
        mn_memory_write(emu, addr, v);                                                             \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_SRA_r(src)                                                                              \
    {                                                                                              \
        mn_u8 v = emu->r[src];                                                                     \
        mn_u8 carry = v & 1;                                                                       \
        v = (mn_u8)((v >> 1) | (v & 0x80));                                                        \
        emu->r[src] = v;                                                                           \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_SRA_HL()                                                                                \
    {                                                                                              \
        mn_u16 addr = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                      \
        mn_u8 v = mn_memory_read(emu, addr);                                                       \
        mn_u8 carry = v & 1;                                                                       \
        v = (mn_u8)((v >> 1) | (v & 0x80));                                                        \
        mn_memory_write(emu, addr, v);                                                             \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_SRL_r(src)                                                                              \
    {                                                                                              \
        mn_u8 v = emu->r[src];                                                                     \
        mn_u8 carry = v & 1;                                                                       \
        v = (mn_u8)(v >> 1);                                                                       \
        emu->r[src] = v;                                                                           \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_SRL_HL()                                                                                \
    {                                                                                              \
        mn_u16 addr = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                      \
        mn_u8 v = mn_memory_read(emu, addr);                                                       \
        mn_u8 carry = v & 1;                                                                       \
        v = (mn_u8)(v >> 1);                                                                       \
        mn_memory_write(emu, addr, v);                                                             \
        emu->r[MN_Regs_F] = (mn_u8)(carry << 4);                                                   \
        if (v == 0)                                                                                \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->cpu_cycles += 16;                                                                     \
    }

#define MN_BIT_b_r(bit, src)                                                                       \
    {                                                                                              \
        emu->r[MN_Regs_F] &= (1 << 4);                                                             \
        if (emu->r[src] & (1 << bit))                                                              \
            emu->r[MN_Regs_F] &= ~(1 << 7);                                                        \
        else                                                                                       \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 5);                                                             \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_BIT_b_HL(bit)                                                                           \
    {                                                                                              \
        emu->r[MN_Regs_F] &= (1 << 4);                                                             \
        if (mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L)) & (1 << bit))              \
            emu->r[MN_Regs_F] &= ~(1 << 7);                                                        \
        else                                                                                       \
            emu->r[MN_Regs_F] |= (1 << 7);                                                         \
        emu->r[MN_Regs_F] |= (1 << 5);                                                             \
        emu->cpu_cycles += 12;                                                                     \
    }

#define MN_SET_b_r(bit, src)                                                                       \
    {                                                                                              \
        emu->r[src] |= (1 << bit);                                                                 \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_SET_b_HL(bit)                                                                           \
    {                                                                                              \
        mn_u8 hl = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                    \
        hl |= (1 << bit);                                                                          \
        mn_memory_write(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L), hl);                          \
        emu->cpu_cycles += 16;                                                                     \
    }

#define MN_RES_b_r(bit, src)                                                                       \
    {                                                                                              \
        emu->r[src] &= ~(1 << bit);                                                                \
        emu->cpu_cycles += 8;                                                                      \
    }
#define MN_RES_b_HL(bit)                                                                           \
    {                                                                                              \
        mn_u8 hl = mn_memory_read(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L));                    \
        hl &= ~(1 << bit);                                                                         \
        mn_memory_write(emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L), hl);                          \
        emu->cpu_cycles += 16;                                                                     \
    }

// Abh kud kudke batao, alkene alkane aur alkyne ka samband;
#define MN_JP_nn()                                                                                 \
    {                                                                                              \
        emu->PC = mn_fetch16_(emu);                                                                \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_JP_NZ_nn()                                                                              \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        if (!(emu->r[MN_Regs_F] & (1 << 7))) {                                                     \
            emu->PC = addr;                                                                        \
            emu->cpu_cycles += 16;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 12;                                                                 \
    }
#define MN_JP_Z_nn()                                                                               \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        if (emu->r[MN_Regs_F] & (1 << 7)) {                                                        \
            emu->PC = addr;                                                                        \
            emu->cpu_cycles += 16;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 12;                                                                 \
    }
#define MN_JP_NC_nn()                                                                              \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        if (!(emu->r[MN_Regs_F] & (1 << 4))) {                                                     \
            emu->PC = addr;                                                                        \
            emu->cpu_cycles += 16;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 12;                                                                 \
    }
#define MN_JP_C_nn()                                                                               \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        if (emu->r[MN_Regs_F] & (1 << 4)) {                                                        \
            emu->PC = addr;                                                                        \
            emu->cpu_cycles += 16;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 12;                                                                 \
    }
#define MN_JP_HL()                                                                                 \
    {                                                                                              \
        emu->PC = MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L);                                          \
        emu->cpu_cycles += 4;                                                                      \
    }
#define MN_JR_n()                                                                                  \
    {                                                                                              \
        mn_i8 offset = (mn_i8)mn_fetch8_(emu);                                                     \
        emu->PC = (mn_u16)(emu->PC + offset);                                                      \
        emu->cpu_cycles += 12;                                                                     \
    }
#define MN_JR_NZ_n()                                                                               \
    {                                                                                              \
        mn_i8 offset = (mn_i8)mn_fetch8_(emu);                                                     \
        if (!(emu->r[MN_Regs_F] & (1 << 7))) {                                                     \
            emu->PC = (mn_u16)(emu->PC + offset);                                                  \
            emu->cpu_cycles += 12;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 8;                                                                  \
    }
#define MN_JR_Z_n()                                                                                \
    {                                                                                              \
        mn_i8 offset = (mn_i8)mn_fetch8_(emu);                                                     \
        if (emu->r[MN_Regs_F] & (1 << 7)) {                                                        \
            emu->PC = (mn_u16)(emu->PC + offset);                                                  \
            emu->cpu_cycles += 12;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 8;                                                                  \
    }
#define MN_JR_NC_n()                                                                               \
    {                                                                                              \
        mn_i8 offset = (mn_i8)mn_fetch8_(emu);                                                     \
        if (!(emu->r[MN_Regs_F] & (1 << 4))) {                                                     \
            emu->PC = (mn_u16)(emu->PC + offset);                                                  \
            emu->cpu_cycles += 12;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 8;                                                                  \
    }
#define MN_JR_C_n()                                                                                \
    {                                                                                              \
        mn_i8 offset = (mn_i8)mn_fetch8_(emu);                                                     \
        if (emu->r[MN_Regs_F] & (1 << 4)) {                                                        \
            emu->PC = (mn_u16)(emu->PC + offset);                                                  \
            emu->cpu_cycles += 12;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 8;                                                                  \
    }

// call me maybe
#define MN_CALL_nn()                                                                               \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        mn_push16_(emu, emu->PC);                                                                  \
        emu->PC = addr;                                                                            \
        emu->cpu_cycles += 24;                                                                     \
    }
#define MN_CALL_NZ_nn()                                                                            \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        if (!(emu->r[MN_Regs_F] & (1 << 7))) {                                                     \
            mn_push16_(emu, emu->PC);                                                              \
            emu->PC = addr;                                                                        \
            emu->cpu_cycles += 24;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 12;                                                                 \
    }
#define MN_CALL_Z_nn()                                                                             \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        if (emu->r[MN_Regs_F] & (1 << 7)) {                                                        \
            mn_push16_(emu, emu->PC);                                                              \
            emu->PC = addr;                                                                        \
            emu->cpu_cycles += 24;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 12;                                                                 \
    }
#define MN_CALL_NC_nn()                                                                            \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        if (!(emu->r[MN_Regs_F] & (1 << 4))) {                                                     \
            mn_push16_(emu, emu->PC);                                                              \
            emu->PC = addr;                                                                        \
            emu->cpu_cycles += 24;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 12;                                                                 \
    }
#define MN_CALL_C_nn()                                                                             \
    {                                                                                              \
        mn_u16 addr = mn_fetch16_(emu);                                                            \
        if (emu->r[MN_Regs_F] & (1 << 4)) {                                                        \
            mn_push16_(emu, emu->PC);                                                              \
            emu->PC = addr;                                                                        \
            emu->cpu_cycles += 24;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 12;                                                                 \
    }

// restart
#define MN_RST_n(addr)                                                                             \
    {                                                                                              \
        mn_push16_(emu, emu->PC);                                                                  \
        emu->PC = (addr);                                                                          \
        emu->cpu_cycles += 16;                                                                     \
    }

// returns
#define MN_RET()                                                                                   \
    {                                                                                              \
        emu->PC = mn_pop16_(emu);                                                                  \
        emu->cpu_cycles += 16;                                                                     \
    }
#define MN_RET_NZ()                                                                                \
    {                                                                                              \
        if (!(emu->r[MN_Regs_F] & (1 << 7))) {                                                     \
            emu->PC = mn_pop16_(emu);                                                              \
            emu->cpu_cycles += 20;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 8;                                                                  \
    }
#define MN_RET_Z()                                                                                 \
    {                                                                                              \
        if (emu->r[MN_Regs_F] & (1 << 7)) {                                                        \
            emu->PC = mn_pop16_(emu);                                                              \
            emu->cpu_cycles += 20;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 8;                                                                  \
    }
#define MN_RET_NC()                                                                                \
    {                                                                                              \
        if (!(emu->r[MN_Regs_F] & (1 << 4))) {                                                     \
            emu->PC = mn_pop16_(emu);                                                              \
            emu->cpu_cycles += 20;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 8;                                                                  \
    }
#define MN_RET_C()                                                                                 \
    {                                                                                              \
        if (emu->r[MN_Regs_F] & (1 << 4)) {                                                        \
            emu->PC = mn_pop16_(emu);                                                              \
            emu->cpu_cycles += 20;                                                                 \
        } else                                                                                     \
            emu->cpu_cycles += 8;                                                                  \
    }
#define MN_RETI()                                                                                  \
    {                                                                                              \
        emu->PC = mn_pop16_(emu);                                                                  \
        emu->ime = MN_TRUE;                                                                        \
        emu->ime_delay = MN_FALSE;                                                                 \
        emu->cpu_cycles += 16;                                                                     \
    }

// uwa
#endif