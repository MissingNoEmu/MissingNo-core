#ifndef INPUTS_H
#define INPUTS_H

#include "MissingNo/MissingNo.h"
#include "emulator.h"

void mn_inputs_update(MN_Emu* emu, const MN_Inputs* inputs);
mn_u8 mn_inputs_io_read(MN_Emu* emu);
void mn_inputs_io_write(MN_Emu* emu, mn_u8 val);

#endif
