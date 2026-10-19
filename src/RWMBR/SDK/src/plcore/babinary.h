// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../os/mbr/ostypes.h"
#include "bastream.h"

// defined in babinary.cpp
RwStream *RwStreamWriteReal(RwStream *stream, const RwReal *reals, RwUInt32 numBytes);
RwStream *RwStreamWriteInt32(RwStream *stream, const RwInt32 *ints, RwUInt32 numBytes);
RwStream *RwStreamReadReal(RwStream *stream, RwReal *reals, RwUInt32 numBytes);
RwStream *RwStreamReadInt32(RwStream *stream, RwInt32 *ints, RwUInt32 numBytes);
