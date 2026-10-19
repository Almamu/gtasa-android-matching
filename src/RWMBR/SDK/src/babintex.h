// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "batextur.h"
#include "plcore/bastream.h"

// defined in babintex.cpp
RwUInt32 RwTextureStreamGetSize(const RwTexture *texture);
const RwTexture *RwTextureStreamWrite(const RwTexture *texture, RwStream *stream);
RwTexture *RwTextureStreamRead(RwStream *stream);
