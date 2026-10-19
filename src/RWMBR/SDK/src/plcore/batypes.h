#pragma once

#include "../../os/mbr/ostypes.h"

// RenderWare's (macros, not in the DWARF)
#ifndef FALSE
#define FALSE 0
#endif
#ifndef TRUE
#define TRUE !FALSE
#endif

typedef union RwSplitBits RwSplitBits;

union RwSplitBits
{
    RwReal nReal;
    volatile RwInt32 nInt;
    volatile RwUInt32 nUInt;
};

typedef struct RwV2d RwV2d;

struct RwV2d
{
    RwReal x;
    RwReal y;
};

typedef struct RwV3d RwV3d;

struct RwV3d
{
    RwReal x;
    RwReal y;
    RwReal z;
};

struct RwV4d
{
    RwReal x;
    RwReal y;
    RwReal z;
    RwReal w;
};

typedef struct RwV4d RwV4d;

typedef struct RwRect RwRect;

struct RwRect
{
    RwInt32 x;
    RwInt32 y;
    RwInt32 w;
    RwInt32 h;
};

typedef struct RwSphere RwSphere;

struct RwSphere
{
    RwV3d center;
    RwReal radius;
};

enum RwTextureCoordinateIndex
{
    rwNARWTEXTURECOORDINATEINDEX,
    rwTEXTURECOORDINATEINDEX0,
    rwTEXTURECOORDINATEINDEX1,
    rwTEXTURECOORDINATEINDEX2,
    rwTEXTURECOORDINATEINDEX3,
    rwTEXTURECOORDINATEINDEX4,
    rwTEXTURECOORDINATEINDEX5,
    rwTEXTURECOORDINATEINDEX6,
    rwTEXTURECOORDINATEINDEX7,
    rwTEXTURECOORDINATEINDEXFORCEENUMSIZEINT = 2147483647,
};

typedef struct RwTexCoords RwTexCoords;

struct RwTexCoords
{
    RwReal u;
    RwReal v;
};

typedef struct RwLLLink RwLLLink;

struct RwLLLink
{
    RwLLLink *next;
    RwLLLink *prev;
};

typedef struct RwLinkList RwLinkList;

struct RwLinkList
{
    RwLLLink link;
};

typedef struct RwSurfaceProperties RwSurfaceProperties;

struct RwSurfaceProperties
{
    RwReal ambient;
    RwReal specular;
    RwReal diffuse;
};

typedef struct RwPlane RwPlane;

struct RwPlane
{
    RwV3d normal;
    RwReal distance;
};
