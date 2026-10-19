// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "../../../driver/mbr/drvmodel.h"
#include "mbr/pip2model.h"
#include "../../plcore/baimmedi.h"
#include "../../plcore/bamatrix.h"

enum RwIm3DTransformFlags
{
    rwIM3D_VERTEXUV = 1,
    rwIM3D_ALLOPAQUE,
    rwIM3D_NOCLIP = 4,
    rwIM3D_VERTEXXYZ = 8,
    rwIM3D_VERTEXRGBA = 16,
    rwIM3DTRANSFORMFLAGSFORCEENUMSIZEINT = 2147483647,
};

void *RwIm3DTransform(RxObjSpace3DVertex *pVerts, RwUInt32 numVerts, RwMatrix *ltm, RwUInt32 flags);
RwBool RwIm3DEnd();
RwBool RwIm3DRenderIndexedPrimitive(RwPrimitiveType primType, RwImVertexIndex *indices, RwInt32 numIndices);

// The vertex macros: RenderWare's, with the temporaries the DWARF records (tempRGBA, tempV3d in CPlaneTrail::Render)
#define RwIm3DVertexSetRGBA(vert, r, g, b, a)    \
    do                                           \
    {                                            \
        RwRGBA tempRGBA;                         \
        tempRGBA.red = (RwUInt8)(r);             \
        tempRGBA.green = (RwUInt8)(g);           \
        tempRGBA.blue = (RwUInt8)(b);            \
        tempRGBA.alpha = (RwUInt8)(a);           \
        (vert)->color = tempRGBA;                \
    } while (0)

#define RwIm3DVertexSetPos(vert, imx, imy, imz)  \
    do                                           \
    {                                            \
        RwV3d tempV3d;                           \
        tempV3d.x = (imx);                       \
        tempV3d.y = (imy);                       \
        tempV3d.z = (imz);                       \
        (vert)->position = tempV3d;              \
    } while (0)

#define RwIm3DVertexSetU(vert, imu) ((vert)->texCoords.u = (imu))
#define RwIm3DVertexSetV(vert, imv) ((vert)->texCoords.v = (imv))
