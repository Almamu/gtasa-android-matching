// Partial: declarations are added as decompiled units need them.
#pragma once

typedef struct RxCamSpace3DVertex RxCamSpace3DVertex;

typedef struct RxMeshStateVector RxMeshStateVector;

enum RxGeometryFlag
{
    rxGEOMETRY_TRISTRIP = 1,
    rxGEOMETRY_POSITIONS,
    rxGEOMETRY_TEXTURED = 4,
    rxGEOMETRY_PRELIT = 8,
    rxGEOMETRY_NORMALS = 16,
    rxGEOMETRY_LIGHT = 32,
    rxGEOMETRY_MODULATE = 64,
    rxGEOMETRY_TEXTURED2 = 128,
    rxGEOMETRY_COLORED = 256,
    rxGEOMETRY_PRELIT2 = 512,
    rxGEOMETRYFLAGFORCEENUMSIZEINT = 2147483647,
};
