// Partial: declarations are added as decompiled units need them.
#pragma once

#include "Endianness.h"
#include "dma.h"
#include "../Maths/Vector.h"
#include "../Maths/matrix.h"

typedef struct
{
    UInt32 nColour;
    int32 PoolIndex;
    CVector position;
    UInt16 ReferenceIndex;
    float fBlipMarkerScale;
    int16 nBlipScale;
    fakePtr pEntryExit;
    Int8 nBlipSprite;
    UInt8 bBright : 1;
    UInt8 bTrackingBlip : 1;
    UInt8 bShortRange : 1;
    UInt8 bFriendly : 1;
    UInt8 bBlipRemain : 1;
    UInt8 bBlipFade : 1;
    UInt8 nCoordBlipAppearance : 2;
    UInt8 nBlipDisplayFlag : 2;
    UInt8 BlipType : 4;
} sRadarTraceSerialize;
