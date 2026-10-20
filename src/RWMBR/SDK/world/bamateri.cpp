#include <string.h>
#include "bamateri.h"
#include "../os/mbr/ostypes.h"
#include "../src/babintex.h"
#include "../src/batextur.h"
#include "../src/plcore/babinary.h"
#include "../src/plcore/baerr.h"
#include "../src/plcore/balibtyp.h"
#include "../src/plcore/bamemory.h"
#include "../src/plcore/bastream.h"
#include "../src/plcore/batkreg.h"

// RenderWare's (not in the DWARF)
#define rwID_STRUCT 1
#define rwID_TEXTURE 6
#define rwID_MATERIAL 7
#define RWMATERIALGLOBAL(var) \
    (((rpMaterialGlobals *)(((RwUInt8 *)RwEngineInstance) + materialModule.globalsOffset))->var)

static RwPluginRegistry materialTKList = {sizeof(RpMaterial), sizeof(RpMaterial), 0, 0, NULL, NULL};

static RwSurfaceProperties defaultSurfaceProperties = {1.0f, 1.0f, 1.0f};

static RwModuleInfo materialModule;

void _rpMaterialSetDefaultSurfaceProperties(const RwSurfaceProperties *surfaceProps)
{
    if (surfaceProps)
        defaultSurfaceProperties = *surfaceProps;
    else
    {
        defaultSurfaceProperties.ambient = 1.0f;
        defaultSurfaceProperties.specular = 1.0f;
        defaultSurfaceProperties.diffuse = 1.0f;
    }
}

static RwInt32 _rpMaterialFreeListBlockSize = 256;
static RwInt32 _rpMaterialFreeListPreallocBlocks = 1;
static RwFreeList _rpMaterialFreeList;

void RpMaterialSetFreeListCreateParams(RwInt32 blockSize, RwInt32 numBlocksToPrealloc)
{
    _rpMaterialFreeListBlockSize = blockSize;
    _rpMaterialFreeListPreallocBlocks = numBlocksToPrealloc;
}

void *_rpMaterialOpen(void *instance, RwInt32 offset, RwInt32 size)
{
    materialModule.globalsOffset = offset;

    RWMATERIALGLOBAL(matFreeList) =
        RwFreeListCreateAndPreallocateSpace(materialTKList.sizeOfStruct, _rpMaterialFreeListBlockSize, sizeof(RwUInt32),
                                            _rpMaterialFreeListPreallocBlocks, &_rpMaterialFreeList);
    if (!RWMATERIALGLOBAL(matFreeList))
        instance = NULL;
    else
        materialModule.numInstances++;

    return instance;
}

void *_rpMaterialClose(void *instance, RwInt32 offset, RwInt32 size)
{
    if (RWMATERIALGLOBAL(matFreeList))
    {
        RwFreeListDestroy(RWMATERIALGLOBAL(matFreeList));
        RWMATERIALGLOBAL(matFreeList) = NULL;
    }

    materialModule.numInstances--;

    return instance;
}

RpMaterial *RpMaterialCreate()
{
    RpMaterial *material;
    RwRGBA color;

    material = (RpMaterial *)RwFreeListAlloc(RWMATERIALGLOBAL(matFreeList), 0);
    if (!material)
        return NULL;

    material->refCount = 1;

    color.red = 255;
    color.green = 255;
    color.blue = 255;
    color.alpha = 255;
    material->color = color;
    material->texture = NULL;

    material->pipeline = NULL;

    material->surfaceProps = defaultSurfaceProperties;

    _rwPluginRegistryInitObject(&materialTKList, material);

    return material;
}

RwBool RpMaterialDestroy(RpMaterial *material)
{
    if (material->refCount == 1)
    {
        _rwPluginRegistryDeInitObject(&materialTKList, material);

        RpMaterialSetTexture(material, NULL);

        RwFreeListFree(RWMATERIALGLOBAL(matFreeList), material);
    }
    else
        material->refCount--;

    return TRUE;
}

RpMaterial *RpMaterialClone(RpMaterial *material)
{
    RpMaterial *newMaterial;
    RwTexture *texture;
    RxPipeline *pipeline;
    const RwSurfaceProperties *surfaceProperties;

    newMaterial = RpMaterialCreate();
    if (!newMaterial)
        return NULL;

    texture = material->texture;
    if (texture)
        RpMaterialSetTexture(newMaterial, texture);

    newMaterial->color = material->color;

    pipeline = material->pipeline;
    newMaterial->pipeline = pipeline;

    surfaceProperties = &material->surfaceProps;
    newMaterial->surfaceProps = *surfaceProperties;

    _rwPluginRegistryCopyObject(&materialTKList, newMaterial, material);

    return newMaterial;
}

RpMaterial *RpMaterialSetTexture(RpMaterial *material, RwTexture *texture)
{
    if (material->texture != texture)
    {
        if (texture)
            texture->refCount++;

        if (material->texture)
            RwTextureDestroy(material->texture);

        material->texture = texture;
    }

    return material;
}

RwInt32 RpMaterialRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB)
{
    return _rwPluginRegistryAddPlugin(&materialTKList, size, pluginID, constructCB, destructCB, copyCB);
}

RwInt32 RpMaterialRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                       RwPluginDataChunkWriteCallBack writeCB,
                                       RwPluginDataChunkGetSizeCallBack getSizeCB)
{
    return _rwPluginRegistryAddPluginStream(&materialTKList, pluginID, readCB, writeCB, getSizeCB);
}

RwInt32 RpMaterialSetStreamAlwaysCallBack(RwUInt32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB)
{
    return _rwPluginRegistryAddPlgnStrmlwysCB(&materialTKList, pluginID, alwaysCB);
}

RwInt32 RpMaterialSetStreamRightsCallBack(RwUInt32 pluginID, RwPluginDataChunkRightsCallBack rightsCB)
{
    return _rwPluginRegistryAddPlgnStrmRightsCB(&materialTKList, pluginID, rightsCB);
}

RwInt32 RpMaterialGetPluginOffset(RwUInt32 pluginID)
{
    return _rwPluginRegistryGetPluginOffset(&materialTKList, pluginID);
}

RwBool RpMaterialValidatePlugins(const RpMaterial *material)
{
    return TRUE;
}

RpMaterialChunkInfo *_rpMaterialChunkInfoRead(RwStream *stream, RpMaterialChunkInfo *materialChunkInfo,
                                              RwInt32 *bytesRead)
{
    RwUInt32 size, readSize;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, NULL))
        return NULL;

    memset(materialChunkInfo, 0, sizeof(RpMaterialChunkInfo));
    readSize = RwStreamRead(stream, materialChunkInfo, size);
    if (readSize != size)
        return NULL;

    *bytesRead = size + rwCHUNKHEADERSIZE;

    {
        RwRGBA color = materialChunkInfo->color;
        RwMemNative32(materialChunkInfo, size);
        materialChunkInfo->color = color;
    }

    if (size <= offsetof(RpMaterialChunkInfo, surfaceProps))
    {
        materialChunkInfo->surfaceProps.ambient = 1.0f;
        materialChunkInfo->surfaceProps.specular = 1.0f;
        materialChunkInfo->surfaceProps.diffuse = 1.0f;
    }
    else
        RwMemFloat32ToReal(&materialChunkInfo->surfaceProps, sizeof(materialChunkInfo->surfaceProps));

    return materialChunkInfo;
}

RpMaterial *RpMaterialStreamRead(RwStream *stream)
{
    RwUInt32 size, version;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version))
        return NULL;

    if (version >= rwLIBRARYBASEVERSION && version <= rwLIBRARYCURRENTVERSION)
    {
        RpMaterial *material;
        _rpMaterial mat;

        memset(&mat, 0, sizeof(mat));
        if (RwStreamRead(stream, &mat, size) != size)
            return NULL;
        RwMemNative32(&mat, sizeof(mat));

        material = RpMaterialCreate();
        if (!material)
            return NULL;

        material->color = mat.color;
        RwMemFloat32ToReal(&mat.surfaceProps, sizeof(mat.surfaceProps));
        material->surfaceProps = mat.surfaceProps;
        material->texture = NULL;

        if (mat.textured)
        {
            if (!RwStreamFindChunk(stream, rwID_TEXTURE, NULL, &version))
            {
                RpMaterialDestroy(material);
                return NULL;
            }

            if (version >= rwLIBRARYBASEVERSION && version <= rwLIBRARYCURRENTVERSION)
                material->texture = RwTextureStreamRead(stream);
            else
            {
                RpMaterialDestroy(material);
                RWERROR((E_RW_BADVERSION));
                return NULL;
            }
        }

        if (!_rwPluginRegistryReadDataChunks(&materialTKList, stream, material))
        {
            RpMaterialDestroy(material);
            return NULL;
        }

        return material;
    }
    else
    {
        RWERROR((E_RW_BADVERSION));
        return NULL;
    }
}

RwUInt32 RpMaterialStreamGetSize(const RpMaterial *material)
{
    RwUInt32 size;

    size = sizeof(RpMaterialChunkInfo) + rwCHUNKHEADERSIZE;
    if (material->texture)
        size += RwTextureStreamGetSize(material->texture) + rwCHUNKHEADERSIZE;
    size += rwCHUNKHEADERSIZE + _rwPluginRegistryGetSize(&materialTKList, material);

    return size;
}

const RpMaterial *RpMaterialStreamWrite(const RpMaterial *material, RwStream *stream)
{
    RpMaterialChunkInfo matChunk;

    if (!RwStreamWriteChunkHeader(stream, rwID_MATERIAL, RpMaterialStreamGetSize(material)))
        return NULL;

    if (!RwStreamWriteChunkHeader(stream, rwID_STRUCT, sizeof(RpMaterialChunkInfo)))
        return NULL;

    matChunk.flags = 0;
    matChunk.textured = material->texture != NULL;
    matChunk.surfaceProps = material->surfaceProps;
    RwMemRealToFloat32(&matChunk.surfaceProps, sizeof(matChunk.surfaceProps));
    RwMemLittleEndian32(&matChunk, sizeof(matChunk));
    matChunk.color = material->color;

    if (!RwStreamWrite(stream, &matChunk, sizeof(matChunk)))
        return NULL;

    if (material->texture)
    {
        if (!RwTextureStreamWrite(material->texture, stream))
            return NULL;
    }

    if (!_rwPluginRegistryWriteDataChunks(&materialTKList, stream, material))
        return NULL;

    return material;
}
