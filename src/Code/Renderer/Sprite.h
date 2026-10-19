// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../../RWMBR/SDK/driver/mbr/drvmodel.h"
#include "../../RWMBR/SDK/src/pipe/p2/mbr/pip2model.h"

typedef struct
{
    RwIm3DVertex m_3d[2048];
    RwIm2DVertex m_2d[2048];
} VertexBuffer;

extern VertexBuffer TempVertexBuffer;
