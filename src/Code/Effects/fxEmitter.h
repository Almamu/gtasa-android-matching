// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../../RWMBR/SDK/src/baraster.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"

// defined in fxEmitter.cpp; that this header declares them is unconfirmed
void RenderBegin(RwRaster *pRaster, RwMatrix *pMatrix, UInt32 rwFlags);
void RenderAddTri(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3, float u1,
                  float v1, float u2, float v2, float u3, float v3, int32 r1, int32 g1, int32 b1, int32 a1, int32 r2,
                  int32 g2, int32 b2, int32 a2, int32 r3, int32 g3, int32 b3, int32 a3);
void RenderEnd();
