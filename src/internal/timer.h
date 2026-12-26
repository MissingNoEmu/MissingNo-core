#ifndef TIMER_H
#define TIMER_H

#include "MissingNo/MissingNo.h"

typedef struct MN_Emu MN_Emu;

void mn_timer_tick(MN_Emu* emu);
void mn_timer_io_write(MN_Emu* emu, mn_u16 loc, mn_u8 val);

#endif
