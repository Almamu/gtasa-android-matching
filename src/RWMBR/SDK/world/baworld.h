#pragma once

#include "../os/mbr/ostypes.h"
#include "../src/babbox.h"
#include "../src/pipe/p2/p2core.h"
#include "../src/plcore/batype.h"
#include "../src/plcore/batypes.h"
#include "bamatlst.h"
#include "basector.h"
#include "../src/plcore/bamemory.h"
#include "../src/plcore/batkreg.h"
#include "baclump.h"
#include "balight.h"
#include "bamateri.h"
#include "bamesh.h"

enum RpWorldPrivateFlag
{
    rpWORLDSINGLEMALLOC = 1,
    rpWORLDPRIVATEFLAGFORCEENUMSIZEINT = 2147483647,
};

enum RpWorldFlag
{
    rpWORLDTRISTRIP = 1,
    rpWORLDPOSITIONS,
    rpWORLDTEXTURED = 4,
    rpWORLDPRELIT = 8,
    rpWORLDNORMALS = 16,
    rpWORLDLIGHT = 32,
    rpWORLDMODULATEMATERIALCOLOR = 64,
    rpWORLDTEXTURED2 = 128,
    rpWORLDNATIVE = 16777216,
    rpWORLDNATIVEINSTANCE = 33554432,
    rpWORLDFLAGSMASK = 255,
    rpWORLDNATIVEFLAGSMASK = 251658240,
    rpWORLDSECTORSOVERLAP = 1073741824,
    rpWORLDFLAGFORCEENUMSIZEINT = 2147483647,
};

typedef RpWorldFlag RpWorldFlag;

enum RwCriterionWorldID
{
    rwID_NAWORLDID = 1280,
    rwID_MATERIALMODULE,
    rwID_MESHMODULE,
    rwID_GEOMETRYMODULE,
    rwID_CLUMPMODULE,
    rwID_LIGHTMODULE,
    rwID_COLLISIONMODULE,
    rwID_WORLDMODULE,
    rwID_RANDOMMODULE,
    rwID_WORLDOBJMODULE,
    rwID_SECTORMODULE,
    rwID_BINWORLDMODULE,
    rwID_WORLDPIPEMODULE = 1293,
    rwID_BINMESHPLUGIN,
    rwID_RXWORLDDEVICEMODULE,
    rwID_NATIVEDATAPLUGIN,
    rwID_VERTEXFMTPLUGIN,
    rwCRITERIONWORLDIDFORCEENUMSIZEINT = 2147483647,
};

enum RpWorldRenderOrder
{
    rpWORLDRENDERNARENDERORDER,
    rpWORLDRENDERFRONT2BACK,
    rpWORLDRENDERBACK2FRONT,
    rpWORLDRENDERORDERFORCEENUMSIZEINT = 2147483647,
};

typedef RpWorldRenderOrder RpWorldRenderOrder;

typedef RpWorldSector *(*RpWorldSectorCallBackRender)(RpWorldSector *);

typedef struct RpWorld RpWorld;

struct RpWorld
{
    RwObject object;
    RwUInt32 flags;
    RpWorldRenderOrder renderOrder;
    RpMaterialList matList;
    RpSector *rootSector;
    RwInt32 numTexCoordSets;
    RwInt32 numClumpsInWorld;
    RwLLLink *currentClumpLink;
    RwLinkList clumpList;
    RwLinkList lightList;
    RwLinkList directionalLightList;
    RwV3d worldOrigin;
    RwBBox boundingBox;
    RpWorldSectorCallBackRender renderCallBack;
    RxPipeline *pipeline;
};

// RenderWare's (macros, not in the DWARF)
#define RpWorldGetFlags(_world) ((_world)->flags)

// functions (defined in baworld.cpp)
typedef struct RpListedWorld RpListedWorld;

struct RpListedWorld
{
    RpWorld *world;
    RwUInt32 memorySize;
    RwLLLink nextEl;
};

typedef struct rpWorldGlobals rpWorldGlobals;

struct rpWorldGlobals
{
    RwFreeList *worldListFreeList;
    RwLinkList worldListHead;
};

typedef struct rpWorldFindSectorData rpWorldFindSectorData;

struct rpWorldFindSectorData
{
    const RpWorldSector *sector;
    RwBool foundSector;
};

extern "C" RwPluginRegistry worldTKList;

static RpWorldSector *WorldFindSector(RpWorldSector *sector, void *data);

static void WorldSectorRenderAtomics(RpWorldSector *worldSector);

static RpWorldSector *WorldSectorRender(RpWorldSector *sector, void *pData);

static RpWorld *WorldBuildMeshAtomicSector(RpWorld *world, RpBuildMesh *buildMesh, RpWorldSector *worldSector,
                                           RpMaterial **matBase);

static void WorldSectorDeinstanceAll(RpSector *sector);

static void WorldSectorDestroyRecurse(RpSector *sector);

static void *WorldClose(void *instance, RwInt32 offset, RwInt32 size);

// static RwFreeList _rpWorldListFreeList;

static void *WorldOpen(void *instance, RwInt32 offset, RwInt32 size);

RpWorldSector *_rpSectorDefaultRenderCallBack(RpWorldSector *sector);

RwBool _rpWorldForAllGlobalLights(RpLightCallBack callBack, void *pData);

RpWorldSector *_rpWorldSectorForAllLocalLights(RpWorldSector *sector, RpLightCallBack callBack, void *pData);

RwBool _rpWorldFindBBox(RpWorld *world, RwBBox *boundingBox);

RpWorld *_rpWorldSetupSectorBoundingBoxes(RpWorld *world);

void _rpWorldRegisterWorld(RpWorld *world, RwUInt32 memorySize);

void _rpWorldUnregisterWorld(RpWorld *world);

RpWorld *RpWorldLock(RpWorld *world);

RpWorld *RpWorldUnlock(RpWorld *world);

RpWorld *RpWorldSectorGetWorld(const RpWorldSector *sector);

RpWorld *RpWorldRender(RpWorld *world);

RwBool RpWorldDestroy(RpWorld *world);

RpWorld *RpWorldSetSectorRenderCallBack(RpWorld *world, RpWorldSectorCallBackRender fpCallBack);

RpWorldSectorCallBackRender RpWorldGetSectorRenderCallBack(const RpWorld *world);

RpWorld *RpWorldCreate(RwBBox *boundingBox);

static RpWorldSector *WorldSectorInstance(RpWorldSector *sector, void *data);

RwBool RpWorldInstance(RpWorld *world);

RpWorld *RpWorldForAllClumps(RpWorld *world, RpClumpCallBack fpCallBack, void *pData);

RpWorld *RpWorldForAllMaterials(RpWorld *world, RpMaterialCallBack fpCallBack, void *pData);

RpWorld *RpWorldForAllLights(RpWorld *world, RpLightCallBack fpCallBack, void *pData);

RpWorld *RpWorldForAllWorldSectors(RpWorld *world, RpWorldSectorCallBack fpCallBack, void *pData);

RwInt32 RpWorldRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);

RwInt32 RpWorldRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                    RwPluginDataChunkWriteCallBack writeCB, RwPluginDataChunkGetSizeCallBack getSizeCB);

RwInt32 RpWorldSetStreamAlwaysCallBack(RwUInt32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB);

RwInt32 RpWorldSetStreamRightsCallBack(RwUInt32 pluginID, RwPluginDataChunkRightsCallBack rightsCB);

RwInt32 RpWorldGetPluginOffset(RwUInt32 pluginID);

RwBool RpWorldValidatePlugins(RpWorld *world);

RwBool RpWorldPluginAttach();

// defined in RWMBR/SDK/world/baworobj.cpp
struct RpLight;
RpWorld *RpWorldRemoveLight(RpWorld *world, RpLight *light);
