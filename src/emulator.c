#include "internal/emulator.h"
#include "internal/memory.h"
#include "internal/opcodes.h"

static inline void mn_push16_(MN_Emu* emu, mn_u16 v) {
    mn_memory_write(emu, --emu->SP, v >> 8);
    mn_memory_write(emu, --emu->SP, v & 0xFF);
}

static inline mn_u16 mn_pop16_(MN_Emu* emu) {
    mn_u8 lo = mn_memory_read(emu, emu->SP++);
    mn_u8 hi = mn_memory_read(emu, emu->SP++);
    return ((mn_u16)hi << 8) | lo;
}

static inline mn_u8 mn_fetch8_(MN_Emu* emu) {
    return mn_memory_read(emu, emu->PC++);
}

static inline mn_u16 mn_fetch16_(MN_Emu* emu) {
    mn_u8 lo = mn_fetch8_(emu);
    mn_u8 hi = mn_fetch8_(emu);
    return ((mn_u16)hi << 8) | lo;
}

static void mn_emulator_execute_(MN_Emu* emu, mn_u8 opcode) {
    switch (opcode) {
        // LOADS
        {
            // LD nn, n
            case 0x3E: MN_LD_nn_n(MN_Regs_A); break;
            case 0x06: MN_LD_nn_n(MN_Regs_B); break;
            case 0x0E: MN_LD_nn_n(MN_Regs_C); break;
            case 0x16: MN_LD_nn_n(MN_Regs_D); break;
            case 0x1E: MN_LD_nn_n(MN_Regs_E); break;
            case 0x26: MN_LD_nn_n(MN_Regs_H); break;
            case 0x2E: MN_LD_nn_n(MN_Regs_L); break;

            // LD r1, r2
            case 0x7F:
                // they js makin random bs
                MN_LD_r1_r2(MN_Regs_A, MN_Regs_A);
                break;
            case 0x78: MN_LD_r1_r2(MN_Regs_A, MN_Regs_B); break;
            case 0x79: MN_LD_r1_r2(MN_Regs_A, MN_Regs_C); break;
            case 0x7A: MN_LD_r1_r2(MN_Regs_A, MN_Regs_D); break;
            case 0x7B: MN_LD_r1_r2(MN_Regs_A, MN_Regs_E); break;
            case 0x7C: MN_LD_r1_r2(MN_Regs_A, MN_Regs_H); break;
            case 0x7D: MN_LD_r1_r2(MN_Regs_A, MN_Regs_L); break;
            case 0x7E: MN_LD_r_HL(MN_Regs_A); break;
            case 0x40: MN_LD_r1_r2(MN_Regs_B, MN_Regs_B); break;
            case 0x41: MN_LD_r1_r2(MN_Regs_B, MN_Regs_C); break;
            case 0x42: MN_LD_r1_r2(MN_Regs_B, MN_Regs_D); break;
            case 0x43: MN_LD_r1_r2(MN_Regs_B, MN_Regs_E); break;
            case 0x44: MN_LD_r1_r2(MN_Regs_B, MN_Regs_H); break;
            case 0x45: MN_LD_r1_r2(MN_Regs_B, MN_Regs_L); break;
            case 0x46: MN_LD_r_HL(MN_Regs_B); break;
            case 0x48: MN_LD_r1_r2(MN_Regs_C, MN_Regs_B); break;
            case 0x49: MN_LD_r1_r2(MN_Regs_C, MN_Regs_C); break;
            case 0x4A: MN_LD_r1_r2(MN_Regs_C, MN_Regs_D); break;
            case 0x4B: MN_LD_r1_r2(MN_Regs_C, MN_Regs_E); break;
            case 0x4C: MN_LD_r1_r2(MN_Regs_C, MN_Regs_H); break;
            case 0x4D: MN_LD_r1_r2(MN_Regs_C, MN_Regs_L); break;
            case 0x4E: MN_LD_r_HL(MN_Regs_C); break;
            case 0x50: MN_LD_r1_r2(MN_Regs_D, MN_Regs_B); break;
            case 0x51: MN_LD_r1_r2(MN_Regs_D, MN_Regs_C); break;
            case 0x52: MN_LD_r1_r2(MN_Regs_D, MN_Regs_D); break;
            case 0x53: MN_LD_r1_r2(MN_Regs_D, MN_Regs_E); break;
            case 0x54: MN_LD_r1_r2(MN_Regs_D, MN_Regs_H); break;
            case 0x55: MN_LD_r1_r2(MN_Regs_D, MN_Regs_L); break;
            case 0x56: MN_LD_r_HL(MN_Regs_D); break;
            case 0x58: MN_LD_r1_r2(MN_Regs_E, MN_Regs_B); break;
            case 0x59: MN_LD_r1_r2(MN_Regs_E, MN_Regs_C); break;
            case 0x5A: MN_LD_r1_r2(MN_Regs_E, MN_Regs_D); break;
            case 0x5B: MN_LD_r1_r2(MN_Regs_E, MN_Regs_E); break;
            case 0x5C: MN_LD_r1_r2(MN_Regs_E, MN_Regs_H); break;
            case 0x5D: MN_LD_r1_r2(MN_Regs_E, MN_Regs_L); break;
            case 0x5E: MN_LD_r_HL(MN_Regs_E); break;
            case 0x60: MN_LD_r1_r2(MN_Regs_H, MN_Regs_B); break;
            case 0x61: MN_LD_r1_r2(MN_Regs_H, MN_Regs_C); break;
            case 0x62: MN_LD_r1_r2(MN_Regs_H, MN_Regs_D); break;
            case 0x63: MN_LD_r1_r2(MN_Regs_H, MN_Regs_E); break;
            case 0x64: MN_LD_r1_r2(MN_Regs_H, MN_Regs_H); break;
            case 0x65: MN_LD_r1_r2(MN_Regs_H, MN_Regs_L); break;
            case 0x66: MN_LD_r_HL(MN_Regs_H); break;
            case 0x68: MN_LD_r1_r2(MN_Regs_L, MN_Regs_B); break;
            case 0x69: MN_LD_r1_r2(MN_Regs_L, MN_Regs_C); break;
            case 0x6A: MN_LD_r1_r2(MN_Regs_L, MN_Regs_D); break;
            case 0x6B: MN_LD_r1_r2(MN_Regs_L, MN_Regs_E); break;
            case 0x6C: MN_LD_r1_r2(MN_Regs_L, MN_Regs_H); break;
            case 0x6D: MN_LD_r1_r2(MN_Regs_L, MN_Regs_L); break;
            case 0x6E: MN_LD_r_HL(MN_Regs_L); break;
            case 0x70: MN_LD_HL_r(MN_Regs_B); break;
            case 0x71: MN_LD_HL_r(MN_Regs_C); break;
            case 0x72: MN_LD_HL_r(MN_Regs_D); break;
            case 0x73: MN_LD_HL_r(MN_Regs_E); break;
            case 0x74: MN_LD_HL_r(MN_Regs_H); break;
            case 0x75: MN_LD_HL_r(MN_Regs_L); break;
            case 0x36:
                mn_memory_write(
                    emu, MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L), mn_memory_read(emu, emu->PC++)
                );
                emu->cpu_cycles += 12;
                break;

            // LD MN_Regs_A, n
            case 0x0A: MN_LD_r_BC(MN_Regs_A); break;
            case 0x1A: MN_LD_r_DE(MN_Regs_A); break;

            // LD (nn), MN_Regs_A
            case 0x47: MN_LD_r1_r2(MN_Regs_B, MN_Regs_A); break;
            case 0x4F: MN_LD_r1_r2(MN_Regs_C, MN_Regs_A); break;
            case 0x57: MN_LD_r1_r2(MN_Regs_D, MN_Regs_A); break;
            case 0x5F: MN_LD_r1_r2(MN_Regs_E, MN_Regs_A); break;
            case 0x67: MN_LD_r1_r2(MN_Regs_H, MN_Regs_A); break;
            case 0x6F: MN_LD_r1_r2(MN_Regs_L, MN_Regs_A); break;
            case 0x02: MN_LD_BC_r(MN_Regs_A); break;
            case 0x12: MN_LD_DE_r(MN_Regs_A); break;
            case 0x77: MN_LD_HL_r(MN_Regs_A); break;
            // LD (nn), MN_Regs_A
            case 0xEA: {
                mn_u16 addr = mn_fetch16_(emu);
                mn_memory_write(emu, addr, emu->r[MN_Regs_A]);
                emu->cpu_cycles += 16;
            } break;
            // LD MN_Regs_A, (nn)
            case 0xFA: {
                mn_u16 addr = mn_fetch16_(emu);
                emu->r[MN_Regs_A] = mn_memory_read(emu, addr);
                emu->cpu_cycles += 16;
            } break;
            // LD MN_Regs_A,(MN_Regs_C)
            case 0xF2:
                emu->r[MN_Regs_A] = mn_memory_read(emu, 0xFF00 + emu->r[MN_Regs_C]);
                emu->cpu_cycles += 8;
                break;

            // LD (MN_Regs_C),MN_Regs_A
            case 0xE2:
                mn_memory_write(emu, 0xFF00 + emu->r[MN_Regs_C], emu->r[MN_Regs_A]);
                emu->cpu_cycles += 8;
                break;

            // LD rr, nn
            case 0x01: MN_LD_rr_nn(MN_Regs_B, MN_Regs_C); break;
            case 0x11: MN_LD_rr_nn(MN_Regs_D, MN_Regs_E); break;
            case 0x21: MN_LD_rr_nn(MN_Regs_H, MN_Regs_L); break;
            // LD SP, nn
            case 0x31: MN_LD_SP_nn(); break;
            // LD nn, SP
            case 0x08: MN_LD_nn_SP(); break;
            // LD SP, HL
            case 0xF9: MN_LD_SP_HL(); break;

            // LD HL, SP+n
            case 0xF8: MN_LD_HL_SP_n(); break;

            // LDD MN_Regs_A,(HL) | LD MN_Regs_A,(HLD) | LD MN_Regs_A,(HL-)
            case 0x3A: MN_LDD_A_HL(); break;
            // LDD (HL),MN_Regs_A | LD (HLD),MN_Regs_A | LD (HL-),MN_Regs_A
            case 0x32: MN_LDD_HL_A(); break;
            // LDI MN_Regs_A,(HL) | LD MN_Regs_A,(HLI) | LD MN_Regs_A,(HL+)
            case 0x2A: MN_LDI_A_HL(); break;
            // LDI (HL),MN_Regs_A | LD (HL),MN_Regs_A | LD (HL+),MN_Regs_A
            case 0x22: MN_LDI_HL_A(); break;

            // LDH (n),MN_Regs_A
            case 0xE0:
                mn_memory_write(emu, 0xFF00 + mn_memory_read(emu, emu->PC++), emu->r[MN_Regs_A]);
                emu->cpu_cycles += 12;
                break;

            // LDH MN_Regs_A,(n)
            case 0xF0:
                emu->r[MN_Regs_A] = mn_memory_read(emu, 0xFF00 + mn_memory_read(emu, emu->PC++));
                emu->cpu_cycles += 12;
                break;
        }

        // ALU
        {
            // ADD n
            case 0x87: MN_ADD_r(MN_Regs_A); break;
            case 0x80: MN_ADD_r(MN_Regs_B); break;
            case 0x81: MN_ADD_r(MN_Regs_C); break;
            case 0x82: MN_ADD_r(MN_Regs_D); break;
            case 0x83: MN_ADD_r(MN_Regs_E); break;
            case 0x84: MN_ADD_r(MN_Regs_H); break;
            case 0x85: MN_ADD_r(MN_Regs_L); break;
            case 0x86: MN_ADD_HL(); break;
            case 0xC6: MN_ADD_n(); break;

            // ADD HL, rr
            case 0x09: MN_ADD_HL_r(MN_GET_PAIR(emu, MN_Regs_B, MN_Regs_C)); break;
            case 0x19: MN_ADD_HL_r(MN_GET_PAIR(emu, MN_Regs_D, MN_Regs_E)); break;
            case 0x29: MN_ADD_HL_r(MN_GET_PAIR(emu, MN_Regs_H, MN_Regs_L)); break;
            case 0x39: MN_ADD_HL_r(emu->SP); break;

            case 0xE8: MN_ADD_SP_n(); break;
            // ADC MN_Regs_A, n
            case 0x8F: MN_ADC_r(MN_Regs_A); break;
            case 0x88: MN_ADC_r(MN_Regs_B); break;
            case 0x89: MN_ADC_r(MN_Regs_C); break;
            case 0x8A: MN_ADC_r(MN_Regs_D); break;
            case 0x8B: MN_ADC_r(MN_Regs_E); break;
            case 0x8C: MN_ADC_r(MN_Regs_H); break;
            case 0x8D: MN_ADC_r(MN_Regs_L); break;
            case 0x8E: MN_ADC_HL(); break;
            case 0xCE: MN_ADC_n(); break;

            // SUB n
            case 0x97: MN_SUB_r(MN_Regs_A); break;
            case 0x90: MN_SUB_r(MN_Regs_B); break;
            case 0x91: MN_SUB_r(MN_Regs_C); break;
            case 0x92: MN_SUB_r(MN_Regs_D); break;
            case 0x93: MN_SUB_r(MN_Regs_E); break;
            case 0x94: MN_SUB_r(MN_Regs_H); break;
            case 0x95: MN_SUB_r(MN_Regs_L); break;
            case 0x96: MN_SUB_HL(); break;
            case 0xD6: MN_SUB_n(); break;

            // SBC
            case 0x9F: MN_SBC_r(MN_Regs_A); break;
            case 0x98: MN_SBC_r(MN_Regs_B); break;
            case 0x99: MN_SBC_r(MN_Regs_C); break;
            case 0x9A: MN_SBC_r(MN_Regs_D); break;
            case 0x9B: MN_SBC_r(MN_Regs_E); break;
            case 0x9C: MN_SBC_r(MN_Regs_H); break;
            case 0x9D: MN_SBC_r(MN_Regs_L); break;
            case 0x9E: MN_SBC_HL(); break;
            case 0xDE: MN_SBC_n(); break;

            // AND n
            case 0xA7: MN_AND_r(MN_Regs_A); break;
            case 0xA0: MN_AND_r(MN_Regs_B); break;
            case 0xA1: MN_AND_r(MN_Regs_C); break;
            case 0xA2: MN_AND_r(MN_Regs_D); break;
            case 0xA3: MN_AND_r(MN_Regs_E); break;
            case 0xA4: MN_AND_r(MN_Regs_H); break;
            case 0xA5: MN_AND_r(MN_Regs_L); break;
            case 0xA6: MN_AND_HL(); break;
            case 0xE6: MN_AND_n(); break;

            // OR n
            case 0xB7: MN_OR_r(MN_Regs_A); break;
            case 0xB0: MN_OR_r(MN_Regs_B); break;
            case 0xB1: MN_OR_r(MN_Regs_C); break;
            case 0xB2: MN_OR_r(MN_Regs_D); break;
            case 0xB3: MN_OR_r(MN_Regs_E); break;
            case 0xB4: MN_OR_r(MN_Regs_H); break;
            case 0xB5: MN_OR_r(MN_Regs_L); break;
            case 0xB6: MN_OR_HL(); break;
            case 0xF6: MN_OR_n(); break;

            // XOR n
            case 0xAF: MN_XOR_r(MN_Regs_A); break;
            case 0xA8: MN_XOR_r(MN_Regs_B); break;
            case 0xA9: MN_XOR_r(MN_Regs_C); break;
            case 0xAA: MN_XOR_r(MN_Regs_D); break;
            case 0xAB: MN_XOR_r(MN_Regs_E); break;
            case 0xAC: MN_XOR_r(MN_Regs_H); break;
            case 0xAD: MN_XOR_r(MN_Regs_L); break;
            case 0xAE: MN_XOR_HL(); break;
            case 0xEE: MN_XOR_n(); break;

            // CP n
            case 0xBF: MN_CP_r(MN_Regs_A); break;
            case 0xB8: MN_CP_r(MN_Regs_B); break;
            case 0xB9: MN_CP_r(MN_Regs_C); break;
            case 0xBA: MN_CP_r(MN_Regs_D); break;
            case 0xBB: MN_CP_r(MN_Regs_E); break;
            case 0xBC: MN_CP_r(MN_Regs_H); break;
            case 0xBD: MN_CP_r(MN_Regs_L); break;
            case 0xBE: MN_CP_HL(); break;
            case 0xFE: MN_CP_n(); break;

            // INC n
            case 0x3C: MN_INC_r(MN_Regs_A); break;
            case 0x04: MN_INC_r(MN_Regs_B); break;
            case 0x0C: MN_INC_r(MN_Regs_C); break;
            case 0x14: MN_INC_r(MN_Regs_D); break;
            case 0x1C: MN_INC_r(MN_Regs_E); break;
            case 0x24: MN_INC_r(MN_Regs_H); break;
            case 0x2C: MN_INC_r(MN_Regs_L); break;
            case 0x34: MN_INC_HL(); break;

            // INC rr
            case 0x03: MN_INC_rr(MN_Regs_B, MN_Regs_C); break;
            case 0x13: MN_INC_rr(MN_Regs_D, MN_Regs_E); break;
            case 0x23: MN_INC_rr(MN_Regs_H, MN_Regs_L); break;
            case 0x33: MN_INC_SP(); break;

            // DEC n
            case 0x3D: MN_DEC_r(MN_Regs_A); break;
            case 0x05: MN_DEC_r(MN_Regs_B); break;
            case 0x0D: MN_DEC_r(MN_Regs_C); break;
            case 0x15: MN_DEC_r(MN_Regs_D); break;
            case 0x1D: MN_DEC_r(MN_Regs_E); break;
            case 0x25: MN_DEC_r(MN_Regs_H); break;
            case 0x2D: MN_DEC_r(MN_Regs_L); break;
            case 0x35: MN_DEC_HL(); break;

            // DEC rr
            case 0x0B: MN_DEC_rr(MN_Regs_B, MN_Regs_C); break;
            case 0x1B: MN_DEC_rr(MN_Regs_D, MN_Regs_E); break;
            case 0x2B: MN_DEC_rr(MN_Regs_H, MN_Regs_L); break;
            case 0x3B: MN_DEC_SP(); break;
        }
        // MISC
        {
            // PUSH
            case 0xC5: MN_PUSH(MN_Regs_B, MN_Regs_C); break;
            case 0xD5: MN_PUSH(MN_Regs_D, MN_Regs_E); break;
            case 0xE5: MN_PUSH(MN_Regs_H, MN_Regs_L); break;
            case 0xF5: MN_PUSH(MN_Regs_A, MN_Regs_F); break;

            // POP
            case 0xC1: MN_POP(MN_Regs_B, MN_Regs_C); break;
            case 0xD1: MN_POP(MN_Regs_D, MN_Regs_E); break;
            case 0xE1: MN_POP(MN_Regs_H, MN_Regs_L); break;
            case 0xF1: MN_POP_AF(); break;

            case 0x27: MN_DAA(); break;
            case 0x2F: MN_CPL(); break;
            case 0x3F: MN_CCF(); break;
            case 0x37: MN_SCF(); break;
            case 0x00: MN_NOP(); break;
            case 0x76: MN_HALT(); break;
            case 0x10: MN_STOP(); break;

            case 0xF3: MN_DI(); break;
            case 0xFB: MN_EI(); break;

            // Moment of inertia about the axis of a disc about its center of mass is given by
            // the formula I = (1/2) * m * r^2, where m is the mass of the disc and r is its
            // radius. This formula assumes that the disc is uniform and thin, and that the axis
            // of rotation passes through its center and is perpendicular to its plane. Rotation
            // love
            case 0x07: MN_RLCA(); break;
            case 0x17: MN_RLA(); break;
            case 0x0F: MN_RRCA(); break;
            case 0x1F: MN_RRA(); break;

            // Jumps
            case 0xC3: MN_JP_nn(); break;
            case 0xC2: MN_JP_NZ_nn(); break;
            case 0xCA: MN_JP_Z_nn(); break;
            case 0xD2: MN_JP_NC_nn(); break;
            case 0xDA: MN_JP_C_nn(); break;
            case 0xE9: MN_JP_HL(); break;

            case 0x18: MN_JR_n(); break;
            case 0x20: MN_JR_NZ_n(); break;
            case 0x28: MN_JR_Z_n(); break;
            case 0x30: MN_JR_NC_n(); break;
            case 0x38: MN_JR_C_n(); break;

            // callz
            case 0xCD: MN_CALL_nn(); break;

            case 0xC4: MN_CALL_NZ_nn(); break;
            case 0xCC: MN_CALL_Z_nn(); break;
            case 0xD4: MN_CALL_NC_nn(); break;
            case 0xDC: MN_CALL_C_nn(); break;

            // RST sm crazy shi
            case 0xC7: MN_RST_n(0x0000); break;
            case 0xCF: MN_RST_n(0x0008); break;
            case 0xD7: MN_RST_n(0x0010); break;
            case 0xDF: MN_RST_n(0x0018); break;
            case 0xE7: MN_RST_n(0x0020); break;
            case 0xEF: MN_RST_n(0x0028); break;
            case 0xF7: MN_RST_n(0x0030); break;
            case 0xFF: MN_RST_n(0x0038); break;

            // RET
            case 0xC9: MN_RET(); break;
            case 0xC0: MN_RET_NZ(); break;
            case 0xC8: MN_RET_Z(); break;
            case 0xD0: MN_RET_NC(); break;
            case 0xD8: MN_RET_C(); break;
            case 0xD9: MN_RETI(); break;
        }
        // CB instructions
        {
            case 0xCB: {
                mn_u8 cb_opcode = mn_fetch8_(emu);
                switch (cb_opcode) {
                    // RLC
                    case 0x00: MN_RLC_r(MN_Regs_B); break;
                    case 0x01: MN_RLC_r(MN_Regs_C); break;
                    case 0x02: MN_RLC_r(MN_Regs_D); break;
                    case 0x03: MN_RLC_r(MN_Regs_E); break;
                    case 0x04: MN_RLC_r(MN_Regs_H); break;
                    case 0x05: MN_RLC_r(MN_Regs_L); break;
                    case 0x06: MN_RLC_HL(); break;
                    case 0x07: MN_RLC_r(MN_Regs_A); break;

                    // RRC
                    case 0x08: MN_RRC_r(MN_Regs_B); break;
                    case 0x09: MN_RRC_r(MN_Regs_C); break;
                    case 0x0A: MN_RRC_r(MN_Regs_D); break;
                    case 0x0B: MN_RRC_r(MN_Regs_E); break;
                    case 0x0C: MN_RRC_r(MN_Regs_H); break;
                    case 0x0D: MN_RRC_r(MN_Regs_L); break;
                    case 0x0E: MN_RRC_HL(); break;
                    case 0x0F: MN_RRC_r(MN_Regs_A); break;

                    // RL
                    case 0x10: MN_RL_r(MN_Regs_B); break;
                    case 0x11: MN_RL_r(MN_Regs_C); break;
                    case 0x12: MN_RL_r(MN_Regs_D); break;
                    case 0x13: MN_RL_r(MN_Regs_E); break;
                    case 0x14: MN_RL_r(MN_Regs_H); break;
                    case 0x15: MN_RL_r(MN_Regs_L); break;
                    case 0x16: MN_RL_HL(); break;
                    case 0x17: MN_RL_r(MN_Regs_A); break;

                    // RR
                    case 0x18: MN_RR_r(MN_Regs_B); break;
                    case 0x19: MN_RR_r(MN_Regs_C); break;
                    case 0x1A: MN_RR_r(MN_Regs_D); break;
                    case 0x1B: MN_RR_r(MN_Regs_E); break;
                    case 0x1C: MN_RR_r(MN_Regs_H); break;
                    case 0x1D: MN_RR_r(MN_Regs_L); break;
                    case 0x1E: MN_RR_HL(); break;
                    case 0x1F: MN_RR_r(MN_Regs_A); break;

                    // SLA
                    case 0x20: MN_SLA_r(MN_Regs_B); break;
                    case 0x21: MN_SLA_r(MN_Regs_C); break;
                    case 0x22: MN_SLA_r(MN_Regs_D); break;
                    case 0x23: MN_SLA_r(MN_Regs_E); break;
                    case 0x24: MN_SLA_r(MN_Regs_H); break;
                    case 0x25: MN_SLA_r(MN_Regs_L); break;
                    case 0x26: MN_SLA_HL(); break;
                    case 0x27: MN_SLA_r(MN_Regs_A); break;

                    // SRA
                    case 0x28: MN_SRA_r(MN_Regs_B); break;
                    case 0x29: MN_SRA_r(MN_Regs_C); break;
                    case 0x2A: MN_SRA_r(MN_Regs_D); break;
                    case 0x2B: MN_SRA_r(MN_Regs_E); break;
                    case 0x2C: MN_SRA_r(MN_Regs_H); break;
                    case 0x2D: MN_SRA_r(MN_Regs_L); break;
                    case 0x2E: MN_SRA_HL(); break;
                    case 0x2F: MN_SRA_r(MN_Regs_A); break;

                    // SWAP
                    case 0x30: MN_SWAP_r(MN_Regs_B); break;
                    case 0x31: MN_SWAP_r(MN_Regs_C); break;
                    case 0x32: MN_SWAP_r(MN_Regs_D); break;
                    case 0x33: MN_SWAP_r(MN_Regs_E); break;
                    case 0x34: MN_SWAP_r(MN_Regs_H); break;
                    case 0x35: MN_SWAP_r(MN_Regs_L); break;
                    case 0x36: MN_SWAP_HL(); break;
                    case 0x37: MN_SWAP_r(MN_Regs_A); break;

                    // SRL
                    case 0x38: MN_SRL_r(MN_Regs_B); break;
                    case 0x39: MN_SRL_r(MN_Regs_C); break;
                    case 0x3A: MN_SRL_r(MN_Regs_D); break;
                    case 0x3B: MN_SRL_r(MN_Regs_E); break;
                    case 0x3C: MN_SRL_r(MN_Regs_H); break;
                    case 0x3D: MN_SRL_r(MN_Regs_L); break;
                    case 0x3E: MN_SRL_HL(); break;
                    case 0x3F: MN_SRL_r(MN_Regs_A); break;

                    // BIT b, r
                    case 0x40: MN_BIT_b_r(0, MN_Regs_B); break;
                    case 0x41: MN_BIT_b_r(0, MN_Regs_C); break;
                    case 0x42: MN_BIT_b_r(0, MN_Regs_D); break;
                    case 0x43: MN_BIT_b_r(0, MN_Regs_E); break;
                    case 0x44: MN_BIT_b_r(0, MN_Regs_H); break;
                    case 0x45: MN_BIT_b_r(0, MN_Regs_L); break;
                    case 0x46: MN_BIT_b_HL(0); break;
                    case 0x47: MN_BIT_b_r(0, MN_Regs_A); break;

                    case 0x48: MN_BIT_b_r(1, MN_Regs_B); break;
                    case 0x49: MN_BIT_b_r(1, MN_Regs_C); break;
                    case 0x4A: MN_BIT_b_r(1, MN_Regs_D); break;
                    case 0x4B: MN_BIT_b_r(1, MN_Regs_E); break;
                    case 0x4C: MN_BIT_b_r(1, MN_Regs_H); break;
                    case 0x4D: MN_BIT_b_r(1, MN_Regs_L); break;
                    case 0x4E: MN_BIT_b_HL(1); break;
                    case 0x4F: MN_BIT_b_r(1, MN_Regs_A); break;

                    case 0x50: MN_BIT_b_r(2, MN_Regs_B); break;
                    case 0x51: MN_BIT_b_r(2, MN_Regs_C); break;
                    case 0x52: MN_BIT_b_r(2, MN_Regs_D); break;
                    case 0x53: MN_BIT_b_r(2, MN_Regs_E); break;
                    case 0x54: MN_BIT_b_r(2, MN_Regs_H); break;
                    case 0x55: MN_BIT_b_r(2, MN_Regs_L); break;
                    case 0x56: MN_BIT_b_HL(2); break;
                    case 0x57: MN_BIT_b_r(2, MN_Regs_A); break;

                    case 0x58: MN_BIT_b_r(3, MN_Regs_B); break;
                    case 0x59: MN_BIT_b_r(3, MN_Regs_C); break;
                    case 0x5A: MN_BIT_b_r(3, MN_Regs_D); break;
                    case 0x5B: MN_BIT_b_r(3, MN_Regs_E); break;
                    case 0x5C: MN_BIT_b_r(3, MN_Regs_H); break;
                    case 0x5D: MN_BIT_b_r(3, MN_Regs_L); break;
                    case 0x5E: MN_BIT_b_HL(3); break;
                    case 0x5F: MN_BIT_b_r(3, MN_Regs_A); break;

                    case 0x60: MN_BIT_b_r(4, MN_Regs_B); break;
                    case 0x61: MN_BIT_b_r(4, MN_Regs_C); break;
                    case 0x62: MN_BIT_b_r(4, MN_Regs_D); break;
                    case 0x63: MN_BIT_b_r(4, MN_Regs_E); break;
                    case 0x64: MN_BIT_b_r(4, MN_Regs_H); break;
                    case 0x65: MN_BIT_b_r(4, MN_Regs_L); break;
                    case 0x66: MN_BIT_b_HL(4); break;
                    case 0x67: MN_BIT_b_r(4, MN_Regs_A); break;

                    case 0x68: MN_BIT_b_r(5, MN_Regs_B); break;
                    case 0x69: MN_BIT_b_r(5, MN_Regs_C); break;
                    case 0x6A: MN_BIT_b_r(5, MN_Regs_D); break;
                    case 0x6B: MN_BIT_b_r(5, MN_Regs_E); break;
                    case 0x6C: MN_BIT_b_r(5, MN_Regs_H); break;
                    case 0x6D: MN_BIT_b_r(5, MN_Regs_L); break;
                    case 0x6E: MN_BIT_b_HL(5); break;
                    case 0x6F: MN_BIT_b_r(5, MN_Regs_A); break;

                    case 0x70: MN_BIT_b_r(6, MN_Regs_B); break;
                    case 0x71: MN_BIT_b_r(6, MN_Regs_C); break;
                    case 0x72: MN_BIT_b_r(6, MN_Regs_D); break;
                    case 0x73: MN_BIT_b_r(6, MN_Regs_E); break;
                    case 0x74: MN_BIT_b_r(6, MN_Regs_H); break;
                    case 0x75: MN_BIT_b_r(6, MN_Regs_L); break;
                    case 0x76: MN_BIT_b_HL(6); break;
                    case 0x77: MN_BIT_b_r(6, MN_Regs_A); break;

                    case 0x78: MN_BIT_b_r(7, MN_Regs_B); break;
                    case 0x79: MN_BIT_b_r(7, MN_Regs_C); break;
                    case 0x7A: MN_BIT_b_r(7, MN_Regs_D); break;
                    case 0x7B: MN_BIT_b_r(7, MN_Regs_E); break;
                    case 0x7C: MN_BIT_b_r(7, MN_Regs_H); break;
                    case 0x7D: MN_BIT_b_r(7, MN_Regs_L); break;
                    case 0x7E: MN_BIT_b_HL(7); break;
                    case 0x7F: MN_BIT_b_r(7, MN_Regs_A); break;

                    // RES b, r
                    case 0x80: MN_RES_b_r(0, MN_Regs_B); break;
                    case 0x81: MN_RES_b_r(0, MN_Regs_C); break;
                    case 0x82: MN_RES_b_r(0, MN_Regs_D); break;
                    case 0x83: MN_RES_b_r(0, MN_Regs_E); break;
                    case 0x84: MN_RES_b_r(0, MN_Regs_H); break;
                    case 0x85: MN_RES_b_r(0, MN_Regs_L); break;
                    case 0x86: MN_RES_b_HL(0); break;
                    case 0x87: MN_RES_b_r(0, MN_Regs_A); break;

                    case 0x88: MN_RES_b_r(1, MN_Regs_B); break;
                    case 0x89: MN_RES_b_r(1, MN_Regs_C); break;
                    case 0x8A: MN_RES_b_r(1, MN_Regs_D); break;
                    case 0x8B: MN_RES_b_r(1, MN_Regs_E); break;
                    case 0x8C: MN_RES_b_r(1, MN_Regs_H); break;
                    case 0x8D: MN_RES_b_r(1, MN_Regs_L); break;
                    case 0x8E: MN_RES_b_HL(1); break;
                    case 0x8F: MN_RES_b_r(1, MN_Regs_A); break;

                    case 0x90: MN_RES_b_r(2, MN_Regs_B); break;
                    case 0x91: MN_RES_b_r(2, MN_Regs_C); break;
                    case 0x92: MN_RES_b_r(2, MN_Regs_D); break;
                    case 0x93: MN_RES_b_r(2, MN_Regs_E); break;
                    case 0x94: MN_RES_b_r(2, MN_Regs_H); break;
                    case 0x95: MN_RES_b_r(2, MN_Regs_L); break;
                    case 0x96: MN_RES_b_HL(2); break;
                    case 0x97: MN_RES_b_r(2, MN_Regs_A); break;

                    case 0x98: MN_RES_b_r(3, MN_Regs_B); break;
                    case 0x99: MN_RES_b_r(3, MN_Regs_C); break;
                    case 0x9A: MN_RES_b_r(3, MN_Regs_D); break;
                    case 0x9B: MN_RES_b_r(3, MN_Regs_E); break;
                    case 0x9C: MN_RES_b_r(3, MN_Regs_H); break;
                    case 0x9D: MN_RES_b_r(3, MN_Regs_L); break;
                    case 0x9E: MN_RES_b_HL(3); break;
                    case 0x9F: MN_RES_b_r(3, MN_Regs_A); break;

                    case 0xA0: MN_RES_b_r(4, MN_Regs_B); break;
                    case 0xA1: MN_RES_b_r(4, MN_Regs_C); break;
                    case 0xA2: MN_RES_b_r(4, MN_Regs_D); break;
                    case 0xA3: MN_RES_b_r(4, MN_Regs_E); break;
                    case 0xA4: MN_RES_b_r(4, MN_Regs_H); break;
                    case 0xA5: MN_RES_b_r(4, MN_Regs_L); break;
                    case 0xA6: MN_RES_b_HL(4); break;
                    case 0xA7: MN_RES_b_r(4, MN_Regs_A); break;

                    case 0xA8: MN_RES_b_r(5, MN_Regs_B); break;
                    case 0xA9: MN_RES_b_r(5, MN_Regs_C); break;
                    case 0xAA: MN_RES_b_r(5, MN_Regs_D); break;
                    case 0xAB: MN_RES_b_r(5, MN_Regs_E); break;
                    case 0xAC: MN_RES_b_r(5, MN_Regs_H); break;
                    case 0xAD: MN_RES_b_r(5, MN_Regs_L); break;
                    case 0xAE: MN_RES_b_HL(5); break;
                    case 0xAF: MN_RES_b_r(5, MN_Regs_A); break;

                    case 0xB0: MN_RES_b_r(6, MN_Regs_B); break;
                    case 0xB1: MN_RES_b_r(6, MN_Regs_C); break;
                    case 0xB2: MN_RES_b_r(6, MN_Regs_D); break;
                    case 0xB3: MN_RES_b_r(6, MN_Regs_E); break;
                    case 0xB4: MN_RES_b_r(6, MN_Regs_H); break;
                    case 0xB5: MN_RES_b_r(6, MN_Regs_L); break;
                    case 0xB6: MN_RES_b_HL(6); break;
                    case 0xB7: MN_RES_b_r(6, MN_Regs_A); break;

                    case 0xB8: MN_RES_b_r(7, MN_Regs_B); break;
                    case 0xB9: MN_RES_b_r(7, MN_Regs_C); break;
                    case 0xBA: MN_RES_b_r(7, MN_Regs_D); break;
                    case 0xBB: MN_RES_b_r(7, MN_Regs_E); break;
                    case 0xBC: MN_RES_b_r(7, MN_Regs_H); break;
                    case 0xBD: MN_RES_b_r(7, MN_Regs_L); break;
                    case 0xBE: MN_RES_b_HL(7); break;
                    case 0xBF: MN_RES_b_r(7, MN_Regs_A); break;

                    // SET b, r
                    case 0xC0: MN_SET_b_r(0, MN_Regs_B); break;
                    case 0xC1: MN_SET_b_r(0, MN_Regs_C); break;
                    case 0xC2: MN_SET_b_r(0, MN_Regs_D); break;
                    case 0xC3: MN_SET_b_r(0, MN_Regs_E); break;
                    case 0xC4: MN_SET_b_r(0, MN_Regs_H); break;
                    case 0xC5: MN_SET_b_r(0, MN_Regs_L); break;
                    case 0xC6: MN_SET_b_HL(0); break;
                    case 0xC7: MN_SET_b_r(0, MN_Regs_A); break;

                    case 0xC8: MN_SET_b_r(1, MN_Regs_B); break;
                    case 0xC9: MN_SET_b_r(1, MN_Regs_C); break;
                    case 0xCA: MN_SET_b_r(1, MN_Regs_D); break;
                    case 0xCB: MN_SET_b_r(1, MN_Regs_E); break;
                    case 0xCC: MN_SET_b_r(1, MN_Regs_H); break;
                    case 0xCD: MN_SET_b_r(1, MN_Regs_L); break;
                    case 0xCE: MN_SET_b_HL(1); break;
                    case 0xCF: MN_SET_b_r(1, MN_Regs_A); break;

                    case 0xD0: MN_SET_b_r(2, MN_Regs_B); break;
                    case 0xD1: MN_SET_b_r(2, MN_Regs_C); break;
                    case 0xD2: MN_SET_b_r(2, MN_Regs_D); break;
                    case 0xD3: MN_SET_b_r(2, MN_Regs_E); break;
                    case 0xD4: MN_SET_b_r(2, MN_Regs_H); break;
                    case 0xD5: MN_SET_b_r(2, MN_Regs_L); break;
                    case 0xD6: MN_SET_b_HL(2); break;
                    case 0xD7: MN_SET_b_r(2, MN_Regs_A); break;

                    case 0xD8: MN_SET_b_r(3, MN_Regs_B); break;
                    case 0xD9: MN_SET_b_r(3, MN_Regs_C); break;
                    case 0xDA: MN_SET_b_r(3, MN_Regs_D); break;
                    case 0xDB: MN_SET_b_r(3, MN_Regs_E); break;
                    case 0xDC: MN_SET_b_r(3, MN_Regs_H); break;
                    case 0xDD: MN_SET_b_r(3, MN_Regs_L); break;
                    case 0xDE: MN_SET_b_HL(3); break;
                    case 0xDF: MN_SET_b_r(3, MN_Regs_A); break;

                    case 0xE0: MN_SET_b_r(4, MN_Regs_B); break;
                    case 0xE1: MN_SET_b_r(4, MN_Regs_C); break;
                    case 0xE2: MN_SET_b_r(4, MN_Regs_D); break;
                    case 0xE3: MN_SET_b_r(4, MN_Regs_E); break;
                    case 0xE4: MN_SET_b_r(4, MN_Regs_H); break;
                    case 0xE5: MN_SET_b_r(4, MN_Regs_L); break;
                    case 0xE6: MN_SET_b_HL(4); break;
                    case 0xE7: MN_SET_b_r(4, MN_Regs_A); break;

                    case 0xE8: MN_SET_b_r(5, MN_Regs_B); break;
                    case 0xE9: MN_SET_b_r(5, MN_Regs_C); break;
                    case 0xEA: MN_SET_b_r(5, MN_Regs_D); break;
                    case 0xEB: MN_SET_b_r(5, MN_Regs_E); break;
                    case 0xEC: MN_SET_b_r(5, MN_Regs_H); break;
                    case 0xED: MN_SET_b_r(5, MN_Regs_L); break;
                    case 0xEE: MN_SET_b_HL(5); break;
                    case 0xEF: MN_SET_b_r(5, MN_Regs_A); break;

                    case 0xF0: MN_SET_b_r(6, MN_Regs_B); break;
                    case 0xF1: MN_SET_b_r(6, MN_Regs_C); break;
                    case 0xF2: MN_SET_b_r(6, MN_Regs_D); break;
                    case 0xF3: MN_SET_b_r(6, MN_Regs_E); break;
                    case 0xF4: MN_SET_b_r(6, MN_Regs_H); break;
                    case 0xF5: MN_SET_b_r(6, MN_Regs_L); break;
                    case 0xF6: MN_SET_b_HL(6); break;
                    case 0xF7: MN_SET_b_r(6, MN_Regs_A); break;

                    case 0xF8: MN_SET_b_r(7, MN_Regs_B); break;
                    case 0xF9: MN_SET_b_r(7, MN_Regs_C); break;
                    case 0xFA: MN_SET_b_r(7, MN_Regs_D); break;
                    case 0xFB: MN_SET_b_r(7, MN_Regs_E); break;
                    case 0xFC: MN_SET_b_r(7, MN_Regs_H); break;
                    case 0xFD: MN_SET_b_r(7, MN_Regs_L); break;
                    case 0xFE: MN_SET_b_HL(7); break;
                    case 0xFF: MN_SET_b_r(7, MN_Regs_A); break;
                }
            } break;
        }
        default: break;
    }
}

void mn_emulator_execution_loop(MN_Emu* emu) {
    if (emu->cpu_cycles > 0) {
        emu->cpu_cycles--;
        if (emu->cpu_cycles > 0)
            return;
    }

    if (emu->stopped)
        return;

    mn_u8 pending = emu->mem.interr_en & emu->mem.IO[0x0F] & 0x1F;

    if (emu->halted) {
        if (!pending)
            return;
        emu->halted = MN_FALSE;
        if (!emu->ime)
            emu->halt_bug = MN_TRUE;
    }

    if (emu->ime && pending) {
        mn_u8 bit = 0;
        while (!(pending & (1 << bit)))
            bit++;
        emu->ime = MN_FALSE;
        emu->ime_delay = MN_FALSE;
        emu->mem.IO[0x0F] &= ~(1 << bit);
        mn_push16_(emu, emu->PC);
        emu->PC = 0x40 + bit * 8;
        emu->cpu_cycles += 20;
        return;
    }

    mn_bool was_delayed = emu->ime_delay;
    mn_u8 opcode;
    if (emu->halt_bug) {
        opcode = mn_memory_read(emu, emu->PC);
        emu->halt_bug = MN_FALSE;
    }
    else
        opcode = mn_memory_read(emu, emu->PC++);
    
    mn_emulator_execute_(emu, opcode);

    if (was_delayed && emu->ime_delay) {
        emu->ime = MN_TRUE;
        emu->ime_delay = MN_FALSE;
    }
}
