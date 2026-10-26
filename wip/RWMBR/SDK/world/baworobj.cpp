// Not matching yet (chunk #30): 56 of 62 functions match (tools/funcdiff.py against the piece). Left:
// - WorldCameraSync (WorldSyncCamera and SectorsInFrustumAddSpace inlined): 584 bytes against 580. The structure
//   follows the line table (a do-while walk, renderOrder read once, the near/far child picked with selects); what
//   differs is register allocation: ours spills the plane array and the render order inside the loop and needs two
//   more spill slots (frame 0x14c against 0x144).
// - RpWorldSectorForAllLights: in the directional-light loop the dummy link's removal is hoisted above the
//   callback's result test (2 bytes short). The original's failure paths share one removal block; a shared `goto`
//   label made it longer.
// - RwCameraForAllClumpsInFrustum: block order of the per-sector loops differs (4 bytes).
// - WorldInitAtomicExt, WorldInitLightExt and WorldInitCameraExt only differ in their PC-relative offsets to the
//   sync callbacks, which follow from the sizes above.
#include "../../../../src/RWMBR/SDK/world/baworobj.h"
#include "../../../../src/RWMBR/SDK/world/babinwor.h"
#include "../../../../src/RWMBR/SDK/world/bageomet.h"
#include "../../../../src/RWMBR/SDK/world/bamesh.h"
#include "../../../../src/RWMBR/SDK/world/pipe/p2/bapipew.h"
#include "../../../../src/RWMBR/SDK/world/pipe/p2/mbr/native.h"
#include "../../../../src/RWMBR/SDK/include/mbr/rpworld.rpe.h"
#include "../../../../src/RWMBR/SDK/src/baframe.h"
#include "../../../../src/RWMBR/SDK/src/plcore/badevice.h"
#include "../../../../src/RWMBR/SDK/src/plcore/baerr.h"
#include "../../../../src/RWMBR/SDK/src/plcore/balibtyp.h"
#include "../../../../src/RWMBR/SDK/src/plcore/bamatrix.h"

// RenderWare's (not in the DWARF)
#define rpLIGHTPOINT 0x80
#define GETCOORD(vect, y) (*(RwReal *)(((RwUInt8 *)(&(vect))) + (y)))
#define RWWORLDOBJGLOBAL(var) (RWPLUGINOFFSET(rpWorldObjGlobals, RwEngineInstance, worldObjModule.globalsOffset)->var)
#define WORLDCAMERAEXTFROMCAMERA(camera) ((RpWorldCameraExt *)(((RwUInt8 *)(camera)) + cameraExtOffset))
#define WORLDATOMICEXTFROMATOMIC(atomic) ((RpWorldAtomicExt *)(((RwUInt8 *)(atomic)) + atomicExtOffset))
#define WORLDCLUMPEXTFROMCLUMP(clump) ((RpWorldClumpExt *)(((RwUInt8 *)(clump)) + clumpExtOffset))
#define WORLDLIGHTEXTFROMLIGHT(light) ((RpWorldLightExt *)(((RwUInt8 *)(light)) + lightExtOffset))

typedef struct RpWorldCameraExt RpWorldCameraExt;

struct RpWorldCameraExt
{
    RpWorldSector **frustumSectors;
    RwInt32 space;
    RwInt32 position;
    RpWorld *world;
    RwCameraBeginUpdateFunc oldBeginUpdate;
    RwCameraEndUpdateFunc oldEndUpdate;
    RwObjectHasFrameSyncFunction oldSync;
};

typedef struct RpWorldAtomicExt RpWorldAtomicExt;

struct RpWorldAtomicExt
{
    RpWorld *world;
    RwObjectHasFrameSyncFunction oldSync;
};

typedef struct RpWorldClumpExt RpWorldClumpExt;

struct RpWorldClumpExt
{
    RpWorld *world;
};

typedef struct RpWorldLightExt RpWorldLightExt;

struct RpWorldLightExt
{
    RpWorld *world;
    RwObjectHasFrameSyncFunction oldSync;
};

typedef struct rpWorldObjGlobals rpWorldObjGlobals;

struct rpWorldObjGlobals
{
    RwFreeList *tieFreeList;
    RwFreeList *lightTieFreeList;
};

static RwModuleInfo worldObjModule;

static RwInt32 cameraExtOffset;
static RwInt32 atomicExtOffset;
static RwInt32 clumpExtOffset;
static RwInt32 lightExtOffset;

static RwInt32 _rpTieFreeListBlockSize = 128;
static RwInt32 _rpTieFreeListPreallocBlocks = 1;
static RwFreeList _rpTieFreeList;

void RpTieSetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc)
{
    _rpTieFreeListBlockSize = blockSize;
    _rpTieFreeListPreallocBlocks = numBlocksToPrealloc;
}

static RwInt32 _rpLightTieFreeListBlockSize = 128;
static RwInt32 _rpLightTieFreeListPreallocBlocks = 1;
static RwFreeList _rpLightTieFreeList;

void RpLightTieSetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc)
{
    _rpLightTieFreeListBlockSize = blockSize;
    _rpLightTieFreeListPreallocBlocks = numBlocksToPrealloc;
}

static void *WorldObjectOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    worldObjModule.globalsOffset = offset;

    RWWORLDOBJGLOBAL(tieFreeList) = RwFreeListCreateAndPreallocateSpace(
        sizeof(RpTie), _rpTieFreeListBlockSize, sizeof(RwUInt32), _rpTieFreeListPreallocBlocks, &_rpTieFreeList);
    if (!RWWORLDOBJGLOBAL(tieFreeList))
    {
        return NULL;
    }

    RWWORLDOBJGLOBAL(lightTieFreeList) =
        RwFreeListCreateAndPreallocateSpace(sizeof(RpLightTie), _rpLightTieFreeListBlockSize, sizeof(RwUInt32),
                                            _rpLightTieFreeListPreallocBlocks, &_rpLightTieFreeList);
    if (!RWWORLDOBJGLOBAL(lightTieFreeList))
    {
        RwFreeListDestroy(RWWORLDOBJGLOBAL(tieFreeList));
        RWWORLDOBJGLOBAL(tieFreeList) = NULL;
        return NULL;
    }

    RWSRCGLOBAL(renderFrame) = 1;

    worldObjModule.numInstances++;

    return instance;
}

static void *WorldObjectClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RWWORLDOBJGLOBAL(lightTieFreeList))
    {
        RwFreeListDestroy(RWWORLDOBJGLOBAL(lightTieFreeList));
        RWWORLDOBJGLOBAL(lightTieFreeList) = NULL;
    }

    if (RWWORLDOBJGLOBAL(tieFreeList))
    {
        RwFreeListDestroy(RWWORLDOBJGLOBAL(tieFreeList));
        RWWORLDOBJGLOBAL(tieFreeList) = NULL;
    }

    worldObjModule.numInstances--;

    return instance;
}

static RwBool SectorsInFrustumDeinitialise(RpWorldCameraExt *cameraExt)
{
    if (cameraExt->frustumSectors)
    {
        RwFree(cameraExt->frustumSectors);
    }

    cameraExt->frustumSectors = NULL;
    cameraExt->space = 0;
    cameraExt->position = 0;

    return TRUE;
}

static RwBool SectorsInFrustumAddSpace(RpWorldCameraExt *cameraExt, RwInt32 nNum)
{
    RwUInt32 memSize;
    RpWorldSector **newFrustumSectors;

    memSize = (cameraExt->space + nNum) * sizeof(RpWorldSector *);
    if (cameraExt->frustumSectors)
    {
        newFrustumSectors = (RpWorldSector **)RwRealloc(cameraExt->frustumSectors, memSize, 0);
    }
    else
    {
        newFrustumSectors = (RpWorldSector **)RwMalloc(memSize, 0);
    }

    if (!newFrustumSectors)
    {
        RWERROR((E_RW_NOMEM, memSize));
        return FALSE;
    }

    cameraExt->frustumSectors = newFrustumSectors;
    cameraExt->space += nNum;

    return TRUE;
}

static RwCamera *WorldCameraBeginUpdate(RwCamera *camera)
{
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);

    RWSRCGLOBAL(curWorld) = cameraExt->world;
    RWSRCGLOBAL(renderFrame)++;

    return cameraExt->oldBeginUpdate(camera);
}

static RwCamera *WorldCameraEndUpdate(RwCamera *camera)
{
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);

    RWSRCGLOBAL(curWorld) = NULL;

    return cameraExt->oldEndUpdate(camera);
}

static RpWorld *WorldSyncCamera(RpWorld *world, RwCamera *camera);

static RwObjectHasFrame *WorldCameraSync(RwObjectHasFrame *object)
{
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(object);

    if (cameraExt->oldSync(object))
    {
        RwCamera *camera = (RwCamera *)object;
        RpWorld *world = cameraExt->world;

        if (world)
        {
            WorldSyncCamera(world, camera);
        }

        return object;
    }

    return NULL;
}

static void *WorldInitCameraExt(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    RwCamera *camera = (RwCamera *)object;
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);

    cameraExt->frustumSectors = NULL;
    cameraExt->space = 0;
    cameraExt->position = 0;

    cameraExt->oldBeginUpdate = camera->beginUpdate;
    cameraExt->oldEndUpdate = camera->endUpdate;
    cameraExt->oldSync = camera->object.sync;

    camera->beginUpdate = WorldCameraBeginUpdate;
    camera->endUpdate = WorldCameraEndUpdate;
    camera->object.sync = WorldCameraSync;

    cameraExt->world = NULL;

    return object;
}

static void *WorldCopyCameraExt(void *dstObject, const void *srcObject, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    RpWorldCameraExt *dstCameraExt = WORLDCAMERAEXTFROMCAMERA(dstObject);
    const RpWorldCameraExt *srcCameraExt = WORLDCAMERAEXTFROMCAMERA(srcObject);

    dstCameraExt->frustumSectors = NULL;
    dstCameraExt->space = 0;
    dstCameraExt->position = 0;

    if (srcCameraExt->world)
    {
        RpWorldAddCamera(srcCameraExt->world, (RwCamera *)dstObject);
    }

    return dstObject;
}

static void *WorldDeInitCameraExt(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    RwCamera *camera = (RwCamera *)object;
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);

    SectorsInFrustumDeinitialise(cameraExt);

    camera->beginUpdate = cameraExt->oldBeginUpdate;
    camera->endUpdate = cameraExt->oldEndUpdate;
    camera->object.sync = cameraExt->oldSync;

    return object;
}

RwBool _rpLightTieDestroy(RpLightTie *tie)
{
    rwLinkListRemoveLLLink(&tie->WorldSectorInLight);
    rwLinkListRemoveLLLink(&tie->lightInWorldSector);

    RwFreeListFree(RWWORLDOBJGLOBAL(lightTieFreeList), tie);

    return TRUE;
}

RwBool _rpTieDestroy(RpTie *tie)
{
    if (tie->apAtom && tie->worldSector)
    {
        rwLinkListRemoveLLLink(&tie->lWorldSectorInAtomic);
        rwLinkListRemoveLLLink(&tie->lAtomicInWorldSector);

        RwFreeListFree(RWWORLDOBJGLOBAL(tieFreeList), tie);
    }

    return TRUE;
}

static void AtomicDestroyTies(RpAtomic *atomic)
{
    RwLLLink *cur, *end;
    RpTie *tie;

    cur = rwLinkListGetFirstLLLink(&atomic->llWorldSectorsInAtomic);
    end = rwLinkListGetTerminator(&atomic->llWorldSectorsInAtomic);
    while (cur != end)
    {
        tie = rwLLLinkGetData(cur, RpTie, lWorldSectorInAtomic);
        cur = rwLLLinkGetNext(cur);
        _rpTieDestroy(tie);
    }
}

static void WorldAttachAtomicSphere(RpWorld *world, RpAtomic *atomic)
{
    RpSector *spaStack[64];
    RwInt32 nStack;
    const RwSphere *worldSphere;
    RpSector *spSect;
    RwV3d inf, sup;

    worldSphere = RpAtomicGetWorldBoundingSphere(atomic);
    inf = worldSphere->center;
    sup = worldSphere->center;
    inf.x -= worldSphere->radius;
    inf.y -= worldSphere->radius;
    inf.z -= worldSphere->radius;
    sup.x += worldSphere->radius;
    sup.y += worldSphere->radius;
    sup.z += worldSphere->radius;

    spSect = world->rootSector;
    nStack = 0;

    while (nStack >= 0)
    {
        if (spSect->type < 0)
        {
            RpTie *tie = (RpTie *)RwFreeListAlloc(RWWORLDOBJGLOBAL(tieFreeList), 0);

            tie->worldSector = (RpWorldSector *)spSect;
            tie->apAtom = atomic;

            if (rwObjectTestFlags(atomic, rpATOMICCOLLISIONTEST))
            {
                rwLinkListAddLLLink(&((RpWorldSector *)spSect)->collAtomicsInWorldSector, &tie->lAtomicInWorldSector);
            }
            else
            {
                rwLinkListAddLLLink(&((RpWorldSector *)spSect)->noCollAtomicsInWorldSector, &tie->lAtomicInWorldSector);
            }

            rwLinkListAddLLLink(&atomic->llWorldSectorsInAtomic, &tie->lWorldSectorInAtomic);

            spSect = spaStack[nStack--];
        }
        else
        {
            RpPlaneSector *pspPlane = (RpPlaneSector *)spSect;

            if (GETCOORD(inf, pspPlane->type) < pspPlane->leftValue)
            {
                spSect = pspPlane->leftSubTree;
                if (pspPlane->rightValue < GETCOORD(sup, pspPlane->type))
                {
                    spaStack[++nStack] = pspPlane->rightSubTree;
                }
            }
            else if (pspPlane->rightValue < GETCOORD(sup, pspPlane->type))
            {
                spSect = pspPlane->rightSubTree;
            }
            else
            {
                spSect = spaStack[nStack--];
            }
        }
    }
}

static RwObjectHasFrame *WorldAtomicSync(RwObjectHasFrame *type)
{
    RpAtomic *atomic = (RpAtomic *)type;
    RpWorldAtomicExt *atomicExt = WORLDATOMICEXTFROMATOMIC(atomic);

    if (!atomicExt->oldSync(type))
    {
        return NULL;
    }

    {
        RpWorld *world = atomicExt->world;

        if (world)
        {
            AtomicDestroyTies(atomic);
            WorldAttachAtomicSphere(world, atomic);
        }
    }

    return type;
}

static void *WorldInitAtomicExt(void *object, RwInt32 offset, RwInt32 size)
{
    RpAtomic *atomic = (RpAtomic *)object;
    RpWorldAtomicExt *atomicExt = WORLDATOMICEXTFROMATOMIC(atomic);

    atomicExt->world = NULL;
    atomic->renderFrame = RWSRCGLOBAL(renderFrame) - 1;

    atomicExt->oldSync = atomic->object.sync;
    atomic->object.sync = WorldAtomicSync;

    return object;
}

static void *WorldCopyAtomicExt(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size)
{
    return dstObject;
}

static void *WorldDeInitAtomicExt(void *object, RwInt32 offset, RwInt32 size)
{
    RpAtomic *atomic = (RpAtomic *)object;
    RpWorldAtomicExt *atomicExt = WORLDATOMICEXTFROMATOMIC(atomic);

    AtomicDestroyTies(atomic);

    atomic->object.sync = atomicExt->oldSync;

    return object;
}

static void *WorldInitClumpExt(void *object, RwInt32 offset, RwInt32 size)
{
    WORLDCLUMPEXTFROMCLUMP(object)->world = NULL;

    return object;
}

static void *WorldCopyClumpExt(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size)
{
    const RpWorldClumpExt *srcClumpExt = WORLDCLUMPEXTFROMCLUMP(srcObject);

    if (srcClumpExt->world)
    {
        RpWorldAddClump(srcClumpExt->world, (RpClump *)dstObject);
    }

    return dstObject;
}

static void *WorldDeInitClumpExt(void *object, RwInt32 offset, RwInt32 size)
{
    return object;
}

static void LightDestroyTies(RpLight *light)
{
    RwLLLink *cur, *end;
    RpLightTie *lightTie;

    cur = rwLinkListGetFirstLLLink(&light->WorldSectorsInLight);
    end = rwLinkListGetTerminator(&light->WorldSectorsInLight);
    while (cur != end)
    {
        lightTie = rwLLLinkGetData(cur, RpLightTie, WorldSectorInLight);
        cur = rwLLLinkGetNext(cur);
        _rpLightTieDestroy(lightTie);
    }
}

static RwObjectHasFrame *WorldLightSync(RwObjectHasFrame *object)
{
    RpLight *light = (RpLight *)object;
    RpWorldLightExt *lightExt = WORLDLIGHTEXTFROMLIGHT(light);

    if (lightExt->oldSync(object))
    {
        RpWorld *world;
        RwFrame *lightFrame;
        RpLightType type = RpLightGetType(light);

        if (type >= rpLIGHTPOINT)
        {
            world = lightExt->world;
            lightFrame = RpLightGetFrame(light);

            if (world && lightFrame)
            {
                RpSector *sect;
                RpSector *spaStack[64];
                RwInt32 nStack;
                RwV3d inf, sup;
                RwReal radius;

                radius = light->radius;

                LightDestroyTies(light);

                sup = inf = RwFrameGetLTM(lightFrame)->pos;
                sup.x += radius;
                sup.y += radius;
                sup.z += radius;
                inf.x -= radius;
                inf.y -= radius;
                inf.z -= radius;

                sect = world->rootSector;
                nStack = 0;

                while (nStack >= 0)
                {
                    if (sect->type < 0)
                    {
                        RpLightTie *tie = (RpLightTie *)RwFreeListAlloc(RWWORLDOBJGLOBAL(lightTieFreeList), 0);

                        tie->sect = (RpWorldSector *)sect;
                        tie->light = light;

                        rwLinkListAddLLLink(&((RpWorldSector *)sect)->lightsInWorldSector, &tie->lightInWorldSector);
                        rwLinkListAddLLLink(&light->WorldSectorsInLight, &tie->WorldSectorInLight);

                        sect = spaStack[nStack--];
                    }
                    else
                    {
                        RpPlaneSector *pspPlane = (RpPlaneSector *)sect;

                        if (GETCOORD(inf, pspPlane->type) < pspPlane->leftValue)
                        {
                            sect = pspPlane->leftSubTree;
                            if (pspPlane->rightValue < GETCOORD(sup, pspPlane->type))
                            {
                                spaStack[++nStack] = pspPlane->rightSubTree;
                            }
                        }
                        else if (pspPlane->rightValue < GETCOORD(sup, pspPlane->type))
                        {
                            sect = pspPlane->rightSubTree;
                        }
                        else
                        {
                            sect = spaStack[nStack--];
                        }
                    }
                }
            }
        }

        return object;
    }

    RWERROR((E_RW_NULLP));
    return object;
}

static void *WorldInitLightExt(void *object, RwInt32 offset, RwInt32 size)
{
    RpLight *light = (RpLight *)object;
    RpWorldLightExt *lightExt = WORLDLIGHTEXTFROMLIGHT(light);

    lightExt->world = NULL;

    lightExt->oldSync = light->object.sync;
    light->object.sync = WorldLightSync;

    return object;
}

static void *WorldCopyLightExt(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size)
{
    const RpWorldLightExt *srcLightExt = WORLDLIGHTEXTFROMLIGHT(srcObject);

    if (srcLightExt->world)
    {
        RpWorldAddLight(srcLightExt->world, (RpLight *)dstObject);
    }

    return dstObject;
}

static void *WorldDeInitLightExt(void *object, RwInt32 offset, RwInt32 size)
{
    LightDestroyTies((RpLight *)object);

    return object;
}

static RpWorld *WorldSyncCamera(RpWorld *world, RwCamera *camera)
{
    RpSector *spaStack[64];
    RwInt32 nStack;
    RwInt32 position;
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);
    RpSector *spSect;
    RwV3d pos, inf, sup;
    RpWorldRenderOrder renderOrder;

    pos = RwFrameGetLTM(RwCameraGetFrame(camera))->pos;
    inf = camera->frustumBoundBox.inf;
    sup = camera->frustumBoundBox.sup;

    renderOrder = world->renderOrder;
    position = 0;
    nStack = 0;
    spSect = cameraExt->world->rootSector;

    do
    {
        if (spSect->type < 0)
        {
            RwInt32 i;

            for (i = 0; i < 6; i++)
            {
                RwV3d vCorner;
                RwSplitBits sbSide;
                const RwFrustumPlane *frustumPlane = &camera->frustumPlanes[i];
                const RwV3d *box = (const RwV3d *)&((RpWorldSector *)spSect)->boundingBox;

                vCorner.x = box[frustumPlane->closestX].x;
                vCorner.y = box[frustumPlane->closestY].y;
                vCorner.z = box[frustumPlane->closestZ].z;

                sbSide.nReal = vCorner.x * frustumPlane->plane.normal.x + vCorner.y * frustumPlane->plane.normal.y +
                               vCorner.z * frustumPlane->plane.normal.z - frustumPlane->plane.distance;
                if (sbSide.nInt > 0)
                {
                    break;
                }
            }

            if (i >= 6)
            {
                if (position >= cameraExt->space)
                {
                    RwInt32 nNum = 50;

                    if (!SectorsInFrustumAddSpace(cameraExt, nNum))
                    {
                        break;
                    }
                }

                cameraExt->frustumSectors[position++] = (RpWorldSector *)spSect;
            }

            spSect = spaStack[nStack--];
        }
        else
        {
            RpPlaneSector *pspPlane = (RpPlaneSector *)spSect;
            RwSplitBits sbLeft, sbRight;

            sbLeft.nReal = GETCOORD(inf, pspPlane->type) - pspPlane->leftValue;
            sbRight.nReal = pspPlane->rightValue - GETCOORD(sup, pspPlane->type);

            if (sbLeft.nInt < 0 && sbRight.nInt < 0)
            {
                RwBool rightFirst =
                    (GETCOORD(pos, pspPlane->type) > pspPlane->value) ^ (renderOrder == rpWORLDRENDERBACK2FRONT);

                spaStack[++nStack] = rightFirst ? pspPlane->leftSubTree : pspPlane->rightSubTree;
                spSect = rightFirst ? pspPlane->rightSubTree : pspPlane->leftSubTree;
            }
            else
            {
                spSect = (sbLeft.nInt < 0) ? pspPlane->leftSubTree : pspPlane->rightSubTree;
            }
        }
    } while (nStack >= 0);

    cameraExt->position = position;

    return world;
}

static RpAtomic *WorldAddClumpAtomic(RpAtomic *atomic, void *data)
{
    RpWorldAddAtomic((RpWorld *)data, atomic);

    return atomic;
}

static RpAtomic *WorldRemoveClumpAtomic(RpAtomic *atomic, void *data)
{
    RpWorld *const world = (RpWorld *)data;
    RpWorldAtomicExt *atomicExt = WORLDATOMICEXTFROMATOMIC(atomic);

    if (atomicExt && atomicExt->world == world)
    {
        RpWorldRemoveAtomic(world, atomic);
    }

    return atomic;
}

static RpLight *WorldAddClumpLight(RpLight *light, void *data)
{
    RpWorldAddLight((RpWorld *)data, light);

    return light;
}

static RpLight *WorldRemoveClumpLight(RpLight *light, void *data)
{
    RpWorld *const world = (RpWorld *)data;
    RpWorldLightExt *lightExt = WORLDLIGHTEXTFROMLIGHT(light);

    if (lightExt && lightExt->world == world)
    {
        RpWorldRemoveLight(world, light);
    }

    return light;
}

static RwCamera *WorldAddClumpCamera(RwCamera *camera, void *data)
{
    RpWorldAddCamera((RpWorld *)data, camera);

    return camera;
}

static RwCamera *WorldRemoveClumpCamera(RwCamera *camera, void *data)
{
    RpWorld *const world = (RpWorld *)data;
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);

    if (cameraExt && cameraExt->world == world)
    {
        RpWorldRemoveCamera(world, camera);
    }

    return camera;
}

static RwStream *writeGeometryMesh(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offsetInObject,
                                   RwInt32 sizeInObject)
{
    const RpGeometry *geometry = (const RpGeometry *)object;

    return _rpMeshWrite(geometry->mesh, geometry, stream, &geometry->matList);
}

static RwStream *readGeometryMesh(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offsetInObject,
                                  RwInt32 sizeInObject)
{
    RpGeometry *geometry = (RpGeometry *)object;

    geometry->mesh = _rpMeshRead(stream, geometry, &geometry->matList);
    if (!geometry->mesh)
    {
        return NULL;
    }

    return stream;
}

static RwInt32 sizeGeometryMesh(const void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    const RpGeometry *geometry = (const RpGeometry *)object;

    return _rpMeshSize(geometry->mesh, geometry);
}

static RwStream *writeGeometryNative(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offsetInObject,
                                     RwInt32 sizeInObject)
{
    return _rpGeometryNativeWrite(stream, (const RpGeometry *)object);
}

static RwStream *readGeometryNative(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offsetInObject,
                                    RwInt32 sizeInObject)
{
    if (!_rpGeometryNativeRead(stream, (RpGeometry *)object))
    {
        return NULL;
    }

    return stream;
}

static RwInt32 sizeGeometryNative(const void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    return _rpGeometryNativeSize((const RpGeometry *)object);
}

static RwStream *writeWorldSectorNative(RwStream *stream, RwInt32 binaryLength, const void *object,
                                        RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    return _rpWorldSectorNativeWrite(stream, (const RpWorldSector *)object);
}

static RwStream *readWorldSectorNative(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offsetInObject,
                                       RwInt32 sizeInObject)
{
    if (!_rpWorldSectorNativeRead(stream, (RpWorldSector *)object))
    {
        return NULL;
    }

    return stream;
}

static RwInt32 sizeWorldSectorNative(const void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    return _rpWorldSectorNativeSize((const RpWorldSector *)object);
}

static RwStream *writeSectorMesh(RwStream *stream, RwInt32 binaryLength, const void *object, RwInt32 offsetInObject,
                                 RwInt32 sizeInObject)
{
    const RpWorldSector *sector = (const RpWorldSector *)object;
    const RpWorld *world = RpWorldSectorGetWorld(sector);

    return _rpMeshWrite(sector->mesh, world, stream, &world->matList);
}

static RwStream *readSectorMesh(RwStream *stream, RwInt32 binaryLength, void *object, RwInt32 offsetInObject,
                                RwInt32 sizeInObject)
{
    RpWorldSector *sector = (RpWorldSector *)object;
    const RpWorld *world = RpWorldSectorGetWorld(sector);

    sector->mesh = _rpMeshRead(stream, world, &world->matList);
    if (!sector->mesh)
    {
        return NULL;
    }

    return stream;
}

static RwInt32 sizeSectorMesh(const void *object, RwInt32 offsetInObject, RwInt32 sizeInObject)
{
    const RpWorldSector *sector = (const RpWorldSector *)object;

    return _rpMeshSize(sector->mesh, RpWorldSectorGetWorld(sector));
}

RwBool _rpWorldObjRegisterExtensions()
{
    RwInt32 status;

    status = RwEngineRegisterPlugin(sizeof(rpWorldObjGlobals), rwID_WORLDOBJMODULE, WorldObjectOpen, WorldObjectClose);

    cameraExtOffset = RwCameraRegisterPlugin(sizeof(RpWorldCameraExt), rwID_WORLDOBJMODULE, WorldInitCameraExt,
                                             WorldDeInitCameraExt, WorldCopyCameraExt);
    status |= cameraExtOffset;

    atomicExtOffset = RpAtomicRegisterPlugin(sizeof(RpWorldAtomicExt), rwID_WORLDOBJMODULE, WorldInitAtomicExt,
                                             WorldDeInitAtomicExt, WorldCopyAtomicExt);
    status |= atomicExtOffset;

    clumpExtOffset = RpClumpRegisterPlugin(sizeof(RpWorldClumpExt), rwID_WORLDOBJMODULE, WorldInitClumpExt,
                                           WorldDeInitClumpExt, WorldCopyClumpExt);
    status |= clumpExtOffset;

    lightExtOffset = RpLightRegisterPlugin(sizeof(RpWorldLightExt), rwID_WORLDOBJMODULE, WorldInitLightExt,
                                           WorldDeInitLightExt, WorldCopyLightExt);
    status |= lightExtOffset;

    status |= RpGeometryRegisterPlugin(0, rwID_BINMESHPLUGIN, NULL, NULL, NULL);
    status |= RpWorldSectorRegisterPlugin(0, rwID_BINMESHPLUGIN, NULL, NULL, NULL);
    status |= RpGeometryRegisterPluginStream(rwID_BINMESHPLUGIN, readGeometryMesh, writeGeometryMesh, sizeGeometryMesh);
    status |= RpWorldSectorRegisterPluginStream(rwID_BINMESHPLUGIN, readSectorMesh, writeSectorMesh, sizeSectorMesh);

    status |= RpGeometryRegisterPlugin(0, rwID_NATIVEDATAPLUGIN, NULL, NULL, NULL);
    status |= RpWorldSectorRegisterPlugin(0, rwID_NATIVEDATAPLUGIN, NULL, NULL, NULL);
    status |= RpGeometryRegisterPluginStream(rwID_NATIVEDATAPLUGIN, readGeometryNative, writeGeometryNative,
                                             sizeGeometryNative);
    status |= RpWorldSectorRegisterPluginStream(rwID_NATIVEDATAPLUGIN, readWorldSectorNative, writeWorldSectorNative,
                                                sizeWorldSectorNative);

    status |= RpAtomicRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    status |= RpAtomicRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadAtomicRights, _rpWriteAtomicRights,
                                           _rpSizeAtomicRights);
    status |= RpWorldRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    status |=
        RpWorldRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadWorldRights, _rpWriteWorldRights, _rpSizeWorldRights);
    status |= RpWorldSectorRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    status |=
        RpWorldSectorRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadSectRights, _rpWriteSectRights, _rpSizeSectRights);

    if (status < 0)
    {
        return FALSE;
    }

    if (!_rpWorldPipeAttach())
    {
        return FALSE;
    }

    return TRUE;
}

RpWorld *RpWorldAddCamera(RpWorld *world, RwCamera *camera)
{
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);
    RwFrame *frame = RwCameraGetFrame(camera);

    if (frame)
    {
        RwFrameUpdateObjects(frame);
    }

    cameraExt->world = world;

    return world;
}

RpWorld *RpWorldRemoveCamera(RpWorld *world, RwCamera *camera)
{
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);

    if (!cameraExt->world)
    {
        return NULL;
    }

    SectorsInFrustumDeinitialise(cameraExt);
    cameraExt->world = NULL;

    return world;
}

RpWorld *RwCameraGetWorld(const RwCamera *camera)
{
    return WORLDCAMERAEXTFROMCAMERA(camera)->world;
}

RpWorld *RpWorldAddAtomic(RpWorld *world, RpAtomic *atomic)
{
    RpWorldAtomicExt *atomicExt = WORLDATOMICEXTFROMATOMIC(atomic);
    RwFrame *frame = RpAtomicGetFrame(atomic);

    if (frame)
    {
        RwFrameUpdateObjects(frame);
    }

    atomicExt->world = world;

    return world;
}

RpWorld *RpWorldRemoveAtomic(RpWorld *world, RpAtomic *atomic)
{
    RpWorldAtomicExt *atomicExt = WORLDATOMICEXTFROMATOMIC(atomic);

    if (atomic->repEntry)
    {
        RwResourcesFreeResEntry(atomic->repEntry);
    }

    AtomicDestroyTies(atomic);

    atomicExt->world = NULL;

    return world;
}

RpWorld *RpAtomicGetWorld(const RpAtomic *atomic)
{
    return WORLDATOMICEXTFROMATOMIC(atomic)->world;
}

RpAtomic *RpAtomicForAllWorldSectors(RpAtomic *atomic, RpWorldSectorCallBack callback, void *data)
{
    RwLLLink *cur, *end, *next;

    cur = rwLinkListGetFirstLLLink(&atomic->llWorldSectorsInAtomic);
    end = rwLinkListGetTerminator(&atomic->llWorldSectorsInAtomic);
    while (cur != end)
    {
        RpTie *tie = rwLLLinkGetData(cur, RpTie, lWorldSectorInAtomic);

        next = rwLLLinkGetNext(cur);
        if (!callback(tie->worldSector, data))
        {
            break;
        }
        cur = next;
    }

    return atomic;
}

RpWorldSector *RpWorldSectorForAllAtomics(RpWorldSector *sector, RpAtomicCallBack callback, void *data)
{
    RwLLLink *cur, *end;
    RpTie dummyTie;

    dummyTie.apAtom = NULL;
    dummyTie.worldSector = NULL;

    cur = rwLinkListGetFirstLLLink(&sector->collAtomicsInWorldSector);
    end = rwLinkListGetTerminator(&sector->collAtomicsInWorldSector);
    while (cur != end)
    {
        RpTie *tie = rwLLLinkGetData(cur, RpTie, lAtomicInWorldSector);

        dummyTie.lAtomicInWorldSector.next = cur->next;
        dummyTie.lAtomicInWorldSector.prev = cur;
        cur->next->prev = &dummyTie.lAtomicInWorldSector;
        cur->next = &dummyTie.lAtomicInWorldSector;

        if (tie->apAtom)
        {
            if (!callback(tie->apAtom, data))
            {
                rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
                return sector;
            }
        }

        cur = dummyTie.lAtomicInWorldSector.next;
        rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
    }

    cur = rwLinkListGetFirstLLLink(&sector->noCollAtomicsInWorldSector);
    end = rwLinkListGetTerminator(&sector->noCollAtomicsInWorldSector);
    while (cur != end)
    {
        RpTie *tie = rwLLLinkGetData(cur, RpTie, lAtomicInWorldSector);

        dummyTie.lAtomicInWorldSector.next = cur->next;
        dummyTie.lAtomicInWorldSector.prev = cur;
        cur->next->prev = &dummyTie.lAtomicInWorldSector;
        cur->next = &dummyTie.lAtomicInWorldSector;

        if (tie->apAtom)
        {
            if (!callback(tie->apAtom, data))
            {
                rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
                return sector;
            }
        }

        cur = dummyTie.lAtomicInWorldSector.next;
        rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
    }

    return sector;
}

RpWorldSector *RpWorldSectorForAllCollisionAtomics(RpWorldSector *sector, RpAtomicCallBack callback, void *data)
{
    RwLLLink *cur, *end;
    RpTie dummyTie;

    dummyTie.apAtom = NULL;
    dummyTie.worldSector = NULL;

    cur = rwLinkListGetFirstLLLink(&sector->collAtomicsInWorldSector);
    end = rwLinkListGetTerminator(&sector->collAtomicsInWorldSector);
    while (cur != end)
    {
        RpTie *tie = rwLLLinkGetData(cur, RpTie, lAtomicInWorldSector);

        dummyTie.lAtomicInWorldSector.next = cur->next;
        dummyTie.lAtomicInWorldSector.prev = cur;
        cur->next->prev = &dummyTie.lAtomicInWorldSector;
        cur->next = &dummyTie.lAtomicInWorldSector;

        if (tie->apAtom)
        {
            if (!callback(tie->apAtom, data))
            {
                rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
                return sector;
            }
        }

        cur = dummyTie.lAtomicInWorldSector.next;
        rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
    }

    return sector;
}

RpWorldSector *RpWorldSectorForAllLights(RpWorldSector *sector, RpLightCallBack callback, void *data)
{
    RwLLLink *cur, *end;
    RpWorld *world;
    RpLightTie dummyTie;

    dummyTie.light = NULL;
    dummyTie.sect = NULL;

    cur = rwLinkListGetFirstLLLink(&sector->lightsInWorldSector);
    end = rwLinkListGetTerminator(&sector->lightsInWorldSector);
    while (cur != end)
    {
        RpLightTie *lightTie = rwLLLinkGetData(cur, RpLightTie, lightInWorldSector);

        dummyTie.lightInWorldSector.next = cur->next;
        dummyTie.lightInWorldSector.prev = cur;
        cur->next->prev = &dummyTie.lightInWorldSector;
        cur->next = &dummyTie.lightInWorldSector;

        if (lightTie->light)
        {
            if (!callback(lightTie->light, data))
            {
                rwLinkListRemoveLLLink(&dummyTie.lightInWorldSector);
                return sector;
            }
        }

        cur = dummyTie.lightInWorldSector.next;
        rwLinkListRemoveLLLink(&dummyTie.lightInWorldSector);
    }

    world = RpWorldSectorGetWorld(sector);
    if (world)
    {
        cur = rwLinkListGetFirstLLLink(&world->directionalLightList);
        end = rwLinkListGetTerminator(&world->directionalLightList);
        while (cur != end)
        {
            RpLight *light = rwLLLinkGetData(cur, RpLight, inWorld);

            dummyTie.lightInWorldSector.next = cur->next;
            dummyTie.lightInWorldSector.prev = cur;
            cur->next->prev = &dummyTie.lightInWorldSector;
            cur->next = &dummyTie.lightInWorldSector;

            if (!callback(light, data))
            {
                rwLinkListRemoveLLLink(&dummyTie.lightInWorldSector);
                return sector;
            }

            cur = dummyTie.lightInWorldSector.next;
            rwLinkListRemoveLLLink(&dummyTie.lightInWorldSector);
        }
    }

    return sector;
}

RpWorld *RpWorldAddClump(RpWorld *world, RpClump *clump)
{
    RpWorldClumpExt *clumpExt = WORLDCLUMPEXTFROMCLUMP(clump);
    RwFrame *frame;

    if (clumpExt->world)
    {
        RWERROR((E_RP_WORLD_CLUMPINWORLD));
        return NULL;
    }

    frame = RpClumpGetFrame(clump);
    rwLinkListAddLLLink(&world->clumpList, &clump->inWorldLink);
    world->numClumpsInWorld++;
    clumpExt->world = world;

    RpClumpForAllAtomics(clump, WorldAddClumpAtomic, world);
    RpClumpForAllLights(clump, WorldAddClumpLight, world);
    RpClumpForAllCameras(clump, WorldAddClumpCamera, world);

    if (frame)
    {
        RwMatrixOptimize(RwFrameGetMatrix(frame), NULL);
        RwFrameUpdateObjects(frame);
    }

    return world;
}

RpWorld *RpWorldRemoveClump(RpWorld *world, RpClump *clump)
{
    RpWorldClumpExt *clumpExt = WORLDCLUMPEXTFROMCLUMP(clump);

    if (clumpExt->world)
    {
        clumpExt->world->numClumpsInWorld--;

        if (&clump->inWorldLink == clumpExt->world->currentClumpLink)
        {
            clumpExt->world->currentClumpLink = rwLLLinkGetNext(&clump->inWorldLink);
        }

        rwLinkListRemoveLLLink(&clump->inWorldLink);

        RpClumpForAllAtomics(clump, WorldRemoveClumpAtomic, world);
        RpClumpForAllLights(clump, WorldRemoveClumpLight, world);
        RpClumpForAllCameras(clump, WorldRemoveClumpCamera, world);

        clumpExt->world = NULL;

        return world;
    }

    RWERROR((E_RP_WORLD_CLUMPNOTINWORLD));
    return NULL;
}

RwCamera *RwCameraForAllSectorsInFrustum(RwCamera *camera, RpWorldSectorCallBack callback, void *data)
{
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);
    RpWorldSector **frustumSectors;
    RwInt32 i;

    i = cameraExt->position;
    frustumSectors = cameraExt->frustumSectors;
    for (; i; i--)
    {
        if (!callback(*frustumSectors, data))
        {
            break;
        }
        frustumSectors++;
    }

    return camera;
}

RpWorld *RpClumpGetWorld(const RpClump *clump)
{
    return WORLDCLUMPEXTFROMCLUMP(clump)->world;
}

RwCamera *RwCameraForAllClumpsInFrustum(RwCamera *camera, void *data)
{
    RpWorldCameraExt *cameraExt = WORLDCAMERAEXTFROMCAMERA(camera);
    RpWorld *world = RwCameraGetWorld(camera);

    if (world)
    {
        RpWorldSector **frustumSectors;
        RwInt32 i;
        RwUInt16 renderFrame;

        renderFrame = ++RWSRCGLOBAL(renderFrame);
        camera->renderFrame = renderFrame;

        i = cameraExt->position;
        frustumSectors = cameraExt->frustumSectors;
        for (; i; i--)
        {
            RpWorldSector *sector = *frustumSectors;
            RwLLLink *cur, *end;
            RpTie dummyTie;

            dummyTie.apAtom = NULL;
            dummyTie.worldSector = NULL;

            cur = rwLinkListGetFirstLLLink(&sector->collAtomicsInWorldSector);
            end = rwLinkListGetTerminator(&sector->collAtomicsInWorldSector);
            while (cur != end)
            {
                RpTie *tie = rwLLLinkGetData(cur, RpTie, lAtomicInWorldSector);
                RpClump *clump = tie->apAtom->clump;

                dummyTie.lAtomicInWorldSector.next = cur->next;
                dummyTie.lAtomicInWorldSector.prev = cur;
                cur->next->prev = &dummyTie.lAtomicInWorldSector;
                cur->next = &dummyTie.lAtomicInWorldSector;

                if (clump && clump->renderFrame != renderFrame)
                {
                    if (RwCameraFrustumTestSphere(camera, RpAtomicGetWorldBoundingSphere(tie->apAtom)))
                    {
                        clump->renderFrame = renderFrame;
                        if (!clump->callback(clump, data))
                        {
                            rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
                            return camera;
                        }
                    }
                }

                cur = dummyTie.lAtomicInWorldSector.next;
                rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
            }

            cur = rwLinkListGetFirstLLLink(&sector->noCollAtomicsInWorldSector);
            end = rwLinkListGetTerminator(&sector->noCollAtomicsInWorldSector);
            while (cur != end)
            {
                RpTie *tie = rwLLLinkGetData(cur, RpTie, lAtomicInWorldSector);
                RpClump *clump = tie->apAtom->clump;

                dummyTie.lAtomicInWorldSector.next = cur->next;
                dummyTie.lAtomicInWorldSector.prev = cur;
                cur->next->prev = &dummyTie.lAtomicInWorldSector;
                cur->next = &dummyTie.lAtomicInWorldSector;

                if (clump->renderFrame != renderFrame)
                {
                    if (RwCameraFrustumTestSphere(camera, RpAtomicGetWorldBoundingSphere(tie->apAtom)))
                    {
                        clump->renderFrame = renderFrame;
                        if (!clump->callback(clump, data))
                        {
                            rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
                            return camera;
                        }
                    }
                }

                cur = dummyTie.lAtomicInWorldSector.next;
                rwLinkListRemoveLLLink(&dummyTie.lAtomicInWorldSector);
            }

            frustumSectors++;
        }
    }

    return camera;
}

RwCamera *RwCameraForAllClumpsNotInFrustum(RwCamera *camera, RwInt32 numClumps, void *data)
{
    RpWorld *world = RwCameraGetWorld(camera);

    if (world)
    {
        RwLLLink *cur, *end;
        RwUInt16 renderFrame;

        if (world->numClumpsInWorld < numClumps)
        {
            numClumps = world->numClumpsInWorld;
        }

        cur = world->currentClumpLink;
        end = rwLinkListGetTerminator(&world->clumpList);
        renderFrame = camera->renderFrame;

        while (numClumps--)
        {
            RwLLLink *next = rwLLLinkGetNext(cur);

            if (end != cur)
            {
                RpClump *clump = rwLLLinkGetData(cur, RpClump, inWorldLink);

                if (clump->renderFrame != renderFrame)
                {
                    world->currentClumpLink = cur;
                    if (!clump->callback(clump, data))
                    {
                        return camera;
                    }
                }
            }

            cur = next;
        }

        world->currentClumpLink = cur;
    }

    return camera;
}

RpWorld *RpWorldAddLight(RpWorld *world, RpLight *light)
{
    RpWorldLightExt *lightExt = WORLDLIGHTEXTFROMLIGHT(light);

    lightExt->world = world;

    if (RpLightGetType(light) < rpLIGHTPOINT)
    {
        rwLinkListAddLLLink(&world->directionalLightList, &light->inWorld);
    }
    else
    {
        RwFrame *frame = RpLightGetFrame(light);

        if (frame)
        {
            RwFrameUpdateObjects(frame);
        }

        rwLinkListAddLLLink(&world->lightList, &light->inWorld);
    }

    return world;
}

RpWorld *RpWorldRemoveLight(RpWorld *world, RpLight *light)
{
    RpWorldLightExt *lightExt = WORLDLIGHTEXTFROMLIGHT(light);

    lightExt->world = NULL;

    LightDestroyTies(light);

    rwLinkListRemoveLLLink(&light->inWorld);

    return world;
}

RpWorld *RpLightGetWorld(const RpLight *light)
{
    return WORLDLIGHTEXTFROMLIGHT(light)->world;
}

RpLight *RpLightForAllWorldSectors(RpLight *light, RpWorldSectorCallBack callback, void *data)
{
    if (RpLightGetType(light) < rpLIGHTPOINT)
    {
        RpWorld *world = WORLDLIGHTEXTFROMLIGHT(light)->world;

        if (world)
        {
            if (!RpWorldForAllWorldSectors(world, callback, data))
            {
                return NULL;
            }
        }
    }
    else
    {
        RwLLLink *cur, *end, *next;

        cur = rwLinkListGetFirstLLLink(&light->WorldSectorsInLight);
        end = rwLinkListGetTerminator(&light->WorldSectorsInLight);
        while (cur != end)
        {
            RpLightTie *lightTie = rwLLLinkGetData(cur, RpLightTie, WorldSectorInLight);

            next = rwLLLinkGetNext(cur);
            if (!callback(lightTie->sect, data))
            {
                break;
            }
            cur = next;
        }
    }

    return light;
}
