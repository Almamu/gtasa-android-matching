#pragma once

#include "../../os/mbr/ostypes.h"

typedef struct RwOpenGLVertex RwOpenGLVertex;

struct RwOpenGLVertex
{
    float x;
    float y;
    float z;
    float rhw;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    float s;
    float t;
};

typedef RwOpenGLVertex RwIm2DVertex;

typedef RwUInt16 RxVertexIndex;

typedef RxVertexIndex RwImVertexIndex;
