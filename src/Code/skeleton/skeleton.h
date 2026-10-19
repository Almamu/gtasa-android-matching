// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../RWMBR/SDK/os/mbr/ostypes.h"

struct RwCamera;
struct RwImage;

// defined in skeleton.cpp; this header declaring them is unconfirmed
RwUInt32 RsTimer();
RwImage *RsGrabScreen(RwCamera *camera);
