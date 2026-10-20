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
// defined in Sprite.cpp
extern RwImVertexIndex TempBufferRenderIndexList[4096];
extern Int32 TempBufferIndicesStored;
extern Int32 TempBufferVerticesStored;

class CSprite
{
public:
    static bool CalcScreenCoors(const RwV3d &In, RwV3d *pResult, float *pScaleX, float *pScaleY, bool ClipFarPlane,
                                bool ClipNearPlane);
    static void RenderOneXLUSprite(float ScreenX, float ScreenY, float ScreenZ, float SizeX, float SizeY, UInt8 R,
                                   UInt8 G, UInt8 B, Int16 Intensity16, float RecipZ, UInt8 Alpha, bool8 FlipU,
                                   bool8 FlipV, float uvPad1, float uvPad2);
};
