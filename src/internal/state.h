#ifndef STATE_H
#define STATE_H

#include "MissingNo/MissingNo.h"

mn_size mn_state_size(void);
mn_bool mn_state_serialize(const MissingNoCore* ctx, mn_u8* buffer, mn_size size);
mn_bool mn_state_deserialize(MissingNoCore* ctx, const mn_u8* buffer, mn_size size);

#endif
