// RenderWare matrices. Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../os/mbr/ostypes.h"
#include "batypes.h"

struct RwMatrixTag
{
    RwV3d right;
    RwUInt32 flags;
    RwV3d up;
    RwUInt32 pad1;
    RwV3d at;
    RwUInt32 pad2;
    RwV3d pos;
    RwUInt32 pad3;
};

typedef struct RwMatrixTag RwMatrix;

RwMatrix *RwMatrixUpdate(RwMatrix *matrix);
RwBool RwMatrixDestroy(RwMatrix *matrix);
