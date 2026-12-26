#include "internal/inputs.h"

static mn_u8 mn_inputs_lines_(const MN_Emu* emu) {
    mn_u8 lines = 0x0F;
    mn_u8 select = (mn_u8)(emu->mem.IO[0x00] & 0x30);

    if (!(select & 0x10)) {
        if (emu->inputs.DPadR)
            lines &= (mn_u8)~0x01;
        if (emu->inputs.DPadL)
            lines &= (mn_u8)~0x02;
        if (emu->inputs.DPadU)
            lines &= (mn_u8)~0x04;
        if (emu->inputs.DPadD)
            lines &= (mn_u8)~0x08;
    }

    if (!(select & 0x20)) {
        if (emu->inputs.A)
            lines &= (mn_u8)~0x01;
        if (emu->inputs.B)
            lines &= (mn_u8)~0x02;
        if (emu->inputs.Select)
            lines &= (mn_u8)~0x04;
        if (emu->inputs.Start)
            lines &= (mn_u8)~0x08;
    }

    return lines;
}

static void mn_inputs_refresh_(MN_Emu* emu) {
    mn_u8 old_lines = emu->input_lines;
    mn_u8 select = (mn_u8)(emu->mem.IO[0x00] & 0x30);
    mn_u8 lines = mn_inputs_lines_(emu);

    emu->input_lines = lines;
    emu->mem.IO[0x00] = (mn_u8)(0xC0 | select | lines);

    if (old_lines & (mn_u8)~lines)
        emu->mem.IO[0x0F] |= (1 << 4);
}

void mn_inputs_update(MN_Emu* emu, const MN_Inputs* inputs) {
    if (inputs)
        emu->inputs = *inputs;
    mn_inputs_refresh_(emu);
}

mn_u8 mn_inputs_io_read(MN_Emu* emu) {
    mn_inputs_refresh_(emu);
    return emu->mem.IO[0x00];
}

void mn_inputs_io_write(MN_Emu* emu, mn_u8 val) {
    emu->mem.IO[0x00] = (mn_u8)((emu->mem.IO[0x00] & 0x0F) | (val & 0x30));
    mn_inputs_refresh_(emu);
}
