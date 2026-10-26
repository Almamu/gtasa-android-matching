// effectPipesMBR.cpp: 13 of 14 functions match. Left: _rpMatFXOpenGLAllInOneRenderCB, 392 bytes against 400. The
// original loads the material's matfx data once for the effect switch (`ldr r2, [r0, r1]`, then reuses r2 for the
// switch index) and loads it again in every case (`ldr r3, [r0, r1]`); ours keeps the first load in r3 for the cases.
// Everything before the switch matches (the vertex alpha test only with `instanceData->vertexAlpha` first). Tried:
// the alpha test's orders. Not tried yet: reading the data through RenderWare's matfx macros in each case, a
// volatile or differently typed first read.
#include "effectPipesMBR.h"
#include <string.h>
#include "matfxplatform.h"
#include "../effectPipes.h"
#include "../rpmatfx.h"
#include "../../../driver/mbr/baintogl.h"
#include "../../../driver/mbr/barstate.h"
#include "../../../gl2toes2/emuinternal.h"
#include "../../../gl2toes2/stubbedgl.h"
#include "../../../src/bacamera.h"
#include "../../../src/pipe/p2/p2core.h"
#include "../../../src/pipe/p2/p2define.h"
#include "../../../src/plcore/balibtyp.h"
#include "../../../world/baclump.h"
#include "../../../world/basector.h"
#include "../../../world/pipe/p2/mbr/nodeOpenGLAtomicAllInOne.h"
#include "../../../world/pipe/p2/mbr/nodeOpenGLWorldSectorAllInOne.h"
#include "../../../world/pipe/p2/mbr/opengllights.h"

// defined in Code/win/osw.cpp (its header isn't in the DWARF)
int GetMobileEffectSetting();
// defined in driver/mbr/bautilgl.cpp (its header isn't in the DWARF)
void _rwOpenGLApplyRwMatrix(RwMatrix *matrix);

// RenderWare's (not in the DWARF)
#define rwID_MATERIALEFFECTSPLUGIN 0x120

static RxPipeline *openglMatFXAtomicPipeline;
static RxPipeline *openglMatFXWorldSectorPipeline;
static RwTexCoords *openglBumpMapUVData;

_rpMatFXOpenGLEnvMapRenderCB _rpMatFXOpenGLEnvMapRender;
_rpMatFXOpenGLBumpMapRenderCB _rpMatFXOpenGLBumpMapRender;
_rpMatFXOpenGLDualRenderCB _rpMatFXOpenGLDualRender;
_rpMatFXOpenGLUVAnimRenderCB _rpMatFXOpenGLUVAnimRender;

static RxPipeline *openglMatFXWorldSectorPipelineCreate();
static void openglMatFXEnvMapRenderMP(RxOpenGLMeshInstanceData *instanceData, RwTexture *baseTexture,
                                      const RwUInt32 flags, const void *envMapDataVoid);
static void openglMatFXBumpMapRenderMP(RxOpenGLMeshInstanceData *instanceData, RwTexture *baseTexture,
                                       const RwUInt32 flags, const void *bumpMapDataVoid, const void *envMapDataVoid);
static void openglMatFXDualRenderMP(RxOpenGLMeshInstanceData *instanceData, RwTexture *baseTexture,
                                    const RwUInt32 flags, const void *dualDataVoid);
static void openglUVAnimRender(RxOpenGLMeshInstanceData *instanceData, RwTexture *baseTexture, const RwUInt32 flags,
                               const void *uvanimDataVoid);

RwBool _rpMatFXPipelinesCreate()
{
    openglMatFXAtomicPipeline = _rpMatFXOpenGLAtomicPipelineCreate();
    openglMatFXWorldSectorPipeline = openglMatFXWorldSectorPipelineCreate();

    _rpMatFXOpenGLEnvMapRender = openglMatFXEnvMapRenderMP;
    _rpMatFXOpenGLBumpMapRender = openglMatFXBumpMapRenderMP;
    _rpMatFXOpenGLDualRender = openglMatFXDualRenderMP;
    _rpMatFXOpenGLUVAnimRender = openglUVAnimRender;

    return TRUE;
}

RwBool _rpMatFXPipelinesDestroy()
{
    if (openglBumpMapUVData)
    {
        RwFree(openglBumpMapUVData);
        openglBumpMapUVData = NULL;
    }

    if (openglMatFXAtomicPipeline)
    {
        _rxPipelineDestroy(openglMatFXAtomicPipeline);
        openglMatFXAtomicPipeline = NULL;
    }

    if (openglMatFXWorldSectorPipeline)
    {
        _rxPipelineDestroy(openglMatFXWorldSectorPipeline);
        openglMatFXWorldSectorPipeline = NULL;
    }

    return TRUE;
}

RpAtomic *_rpMatFXPipelineAtomicSetup(RpAtomic *atomic)
{
    RpAtomicSetPipeline(atomic, openglMatFXAtomicPipeline);

    return atomic;
}

RpWorldSector *_rpMatFXPipelineWorldSectorSetup(RpWorldSector *worldSector)
{
    worldSector->pipeline = openglMatFXWorldSectorPipeline;

    return worldSector;
}

RwTexture *_rpMatFXSetupBumpMapTexture(const RwTexture *baseTexture, const RwTexture *effectTexture)
{
    RwTexture *texture;

    texture = _rpMatFXTextureMaskCreate(baseTexture, effectTexture);

    return texture;
}

RwBool _rpMatFXSetupDualRenderState(MatFXDualData *dualData, RwRenderState nState)
{
    return TRUE;
}

RxPipeline *RpMatFXGetOpenGLPipeline(RpMatFXOpenGLPipeline openglPipeline)
{
    RxPipeline *pipeline;

    switch (openglPipeline)
    {
    case rpMATFXOPENGLATOMICPIPELINE:
        pipeline = openglMatFXAtomicPipeline;
        break;

    case rpMATFXOPENGLWORLDSECTORPIPELINE:
        pipeline = openglMatFXWorldSectorPipeline;
        break;

    default:
        pipeline = NULL;
        break;
    }

    return pipeline;
}

void _rpMatFXOpenGLAllInOneRenderCB(RwResEntry *repEntry, void *object, const RwUInt8 type, const RwUInt32 flags)
{
    RxOpenGLResEntryHeader *resEntryHeader;
    RxOpenGLMeshInstanceData *instanceData;
    RwUInt16 numMeshes;

    resEntryHeader = (RxOpenGLResEntryHeader *)(repEntry + 1);
    instanceData = (RxOpenGLMeshInstanceData *)(resEntryHeader + 1);
    numMeshes = resEntryHeader->numMeshes;

    while (numMeshes--)
    {
        const RwRGBA *matColor = RpMaterialGetColor(instanceData->material);
        const rpMatFXMaterialData *matfxData;
        RpMatFXMaterialFlags effectType;

        if (instanceData->vertexAlpha || 0xFF != matColor->alpha)
        {
            if (0 == matColor->alpha)
            {
                instanceData++;
                continue;
            }

            _rwOpenGLSetRenderState(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
        }
        else
        {
            _rwOpenGLSetRenderState(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
        }

        if (_rwOpenGLLightingEnabled)
        {
            _rwOpenGLLightsSetMaterialProperties(instanceData->material, flags);
        }
        else
        {
            if (_rwOpenGLColorMaterialEnabled)
            {
                emu_glDisable(GL_COLOR_MATERIAL);
                _rwOpenGLColorMaterialEnabled = FALSE;
            }

            if (!(flags & rpGEOMETRYPRELIT))
            {
                emu_glColor4fv(_rwOpenGLOpaqueBlack);
            }
        }

        matfxData = *MATFXMATERIALGETDATA(instanceData->material);

        if (!matfxData)
        {
            effectType = rpMATFXEFFECTNULL;
        }
        else
        {
            effectType = matfxData->flags;
        }

        switch (effectType)
        {
        case rpMATFXEFFECTBUMPMAP:
        {
            const MatFXBumpMapData *bumpMapData = &matfxData->data[rpSECONDPASS].data.bumpMap;

            _rpMatFXOpenGLBumpMapRender(instanceData, instanceData->material->texture, flags, bumpMapData, NULL);
            break;
        }

        case rpMATFXEFFECTENVMAP:
        {
            const MatFXEnvMapData *envMapData = &matfxData->data[rpSECONDPASS].data.envMap;

            _rpMatFXOpenGLEnvMapRender(instanceData, instanceData->material->texture, flags, envMapData);
            break;
        }

        case rpMATFXEFFECTBUMPENVMAP:
        {
            const MatFXEnvMapData *envMapData = &matfxData->data[rpTHIRDPASS].data.envMap;
            const MatFXBumpMapData *bumpMapData = &matfxData->data[rpSECONDPASS].data.bumpMap;

            _rpMatFXOpenGLBumpMapRender(instanceData, instanceData->material->texture, flags, bumpMapData, envMapData);
            break;
        }

        case rpMATFXEFFECTDUAL:
        {
            const MatFXDualData *dualData = &matfxData->data[rpSECONDPASS].data.dual;

            _rpMatFXOpenGLDualRender(instanceData, instanceData->material->texture, flags, dualData);
            break;
        }

        case rpMATFXEFFECTUVTRANSFORM:
        {
            const MatFXUVAnimData *uvanimData = &matfxData->data[rpSECONDPASS].data.uvAnim;

            _rpMatFXOpenGLUVAnimRender(instanceData, instanceData->material->texture, flags, uvanimData);
            break;
        }

        default:
            _rpMatFXOpenGLDefaultRender(instanceData, instanceData->material->texture, flags);
            break;
        }

        instanceData++;
    }
}

RxPipeline *_rpMatFXOpenGLAtomicPipelineCreate()
{
    RxPipeline *pipe;

    pipe = RxPipelineCreate();

    if (pipe)
    {
        RxLockedPipe *lockedPipe;

        pipe->pluginId = rwID_MATERIALEFFECTSPLUGIN;

        lockedPipe = RxPipelineLock(pipe);

        if (lockedPipe)
        {
            RxNodeDefinition *allinoneNodeDef = RxNodeDefinitionGetOpenGLAtomicAllInOne();
            RxPipelineNode *allinonePipeNode;

            lockedPipe = RxLockedPipeAddFragment(lockedPipe, NULL, allinoneNodeDef, NULL);
            lockedPipe = RxLockedPipeUnlock(lockedPipe);

            allinonePipeNode = RxPipelineFindNodeByName(pipe, allinoneNodeDef->name, NULL, NULL);

            RxOpenGLAllInOneSetRenderCallBack(allinonePipeNode, _rpMatFXOpenGLAllInOneRenderCB);
            RxOpenGLAllInOneSetInstanceDLandVA(allinonePipeNode, TRUE);

            return pipe;
        }

        _rxPipelineDestroy(pipe);
    }

    return NULL;
}

void _rpMatFXOpenGLDefaultRender(RxOpenGLMeshInstanceData *instanceData, RwTexture *baseTexture, const RwUInt32 flags)
{
    if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2))
    {
        if (baseTexture)
        {
            RwRaster *baseRaster = RwTextureGetRaster(baseTexture);

            _rwOpenGLSetRenderStateNoExtras(rwRENDERSTATETEXTURERASTER, (void *)baseRaster);
            _rwOpenGLSetRenderState(rwRENDERSTATETEXTUREFILTER, (void *)RwTextureGetFilterMode(baseTexture));
        }
        else
        {
            _rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER, NULL);
        }
    }
    else
    {
        _rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER, NULL);
    }

    instanceData->DrawStored();
}

static RxPipeline *openglMatFXWorldSectorPipelineCreate()
{
    RxPipeline *pipe;

    pipe = RxPipelineCreate();

    if (pipe)
    {
        RxLockedPipe *lockedPipe;

        pipe->pluginId = rwID_MATERIALEFFECTSPLUGIN;

        lockedPipe = RxPipelineLock(pipe);

        if (lockedPipe)
        {
            RxNodeDefinition *allinoneNodeDef;
            RxPipelineNode *allinonePipeNode;

            lockedPipe =
                RxLockedPipeAddFragment(lockedPipe, NULL, RxNodeDefinitionGetOpenGLWorldSectorAllInOne(), NULL);
            lockedPipe = RxLockedPipeUnlock(lockedPipe);

            allinoneNodeDef = RxNodeDefinitionGetOpenGLWorldSectorAllInOne();
            allinonePipeNode = RxPipelineFindNodeByName(pipe, allinoneNodeDef->name, NULL, NULL);

            RxOpenGLAllInOneSetRenderCallBack(allinonePipeNode, _rpMatFXOpenGLAllInOneRenderCB);
            RxOpenGLAllInOneSetInstanceDLandVA(allinonePipeNode, TRUE);

            return pipe;
        }

        _rxPipelineDestroy(pipe);
    }

    return NULL;
}

static void openglMatFXApplyEnvMapES2(RxOpenGLMeshInstanceData *instanceData, const MatFXEnvMapData *envMapData)
{
    static const RwMatrix texMat = {{0.5f, 0.0f, 0.0f}, 0, {0.0f, -0.5f, 0.0f}, 0,
                                    {0.0f, 0.0f, 1.0f}, 0, {0.5f, 0.5f, 0.0f},  0};

    // FAKEMATCH (#503): a local the DWARF doesn't have; the raster has to be read before GetMobileEffectSetting()
    RwRaster *envRaster = RwTextureGetRaster(envMapData->texture);

    if (GetMobileEffectSetting())
    {
        emu_SetEnvMap(RASTEREXTFROMRASTER(envRaster)->tex, envMapData->coef, 0);
    }

    emu_glMatrixMode(GL_TEXTURE);
    emu_glPushMatrix();
    emu_glLoadIdentity();

    if (envMapData->frame && !emu_ArraysGetShareResource())
    {
        RwMatrix *tmpMatrix = RwMatrixCreate();
        RwMatrix *result = RwMatrixCreate();
        RwFrame *camFrame = RwCameraGetFrame(RwCameraGetCurrentCamera());
        RwMatrix *camLTM = RwFrameGetLTM(camFrame);

        *tmpMatrix = *camLTM;
        tmpMatrix->flags = 0;
        tmpMatrix->pos.x = 0.5f;
        tmpMatrix->pos.y = 0.5f;
        tmpMatrix->pos.z = 0.0f;

        RwMatrixMultiply(result, tmpMatrix, &texMat);
        _rwOpenGLApplyRwMatrix(result);

        RwMatrixDestroy(tmpMatrix);
        RwMatrixDestroy(result);
    }
}

static RwBool openglMatFXCalcBumpUVs(RxOpenGLMeshInstanceData *instanceData, const MatFXBumpMapData *bumpMapData)
{
    static RwUInt32 lastBumpUVDataSize = 0;
    RwUInt32 numVerts;
    RwUInt8 *processedFlags;
    RwUInt32 texCoordsOffset;

    numVerts = instanceData->numVertices;

    processedFlags = (RwUInt8 *)RwMalloc(numVerts, 0);
    memset(processedFlags, 0, numVerts);

    if (numVerts > lastBumpUVDataSize)
    {
        if (openglBumpMapUVData)
        {
            RwFree(openglBumpMapUVData);
        }

        openglBumpMapUVData = (RwTexCoords *)RwMalloc(numVerts * sizeof(RwTexCoords), 0);
        lastBumpUVDataSize = numVerts;
    }

    RwFree(processedFlags);

    return TRUE;
}

static void openglMatFXEnvMapRenderMP(RxOpenGLMeshInstanceData *instanceData, RwTexture *baseTexture,
                                      const RwUInt32 flags, const void *envMapDataVoid)
{
    const MatFXEnvMapData *envMapData = (const MatFXEnvMapData *)envMapDataVoid;
    RwTexture *envMapTexture = envMapData->texture;

    if (envMapTexture)
    {
        openglMatFXApplyEnvMapES2(instanceData, envMapData);

        {
            RwRaster *matRaster;

            _rpMatFXOpenGLDefaultRender(instanceData, baseTexture, flags);
        }

        emu_ResetEnvMap();
        emu_glPopMatrix();
        emu_glMatrixMode(GL_MODELVIEW);
    }
    else
    {
        _rpMatFXOpenGLDefaultRender(instanceData, baseTexture, flags);
    }
}

static void openglMatFXBumpMapRenderMP(RxOpenGLMeshInstanceData *instanceData, RwTexture *baseTexture,
                                       const RwUInt32 flags, const void *bumpMapDataVoid, const void *envMapDataVoid)
{
    const MatFXBumpMapData *bumpMapData = (const MatFXBumpMapData *)bumpMapDataVoid;
    const MatFXEnvMapData *envMapData = (const MatFXEnvMapData *)envMapDataVoid;
    RwTexture *bumpTexture = bumpMapData->texture;
    RwTexture *envMapTexture;
    RwUInt32 envMapCoeff;
    RwBool vertexAlphaEnabled;
    RwBlendFunction srcBlend;
    RwBlendFunction destBlend;
    RwBool zWriteEnabled;
    GLboolean alphaTestEnabled;

    if (bumpTexture)
    {
        RwRaster *bumpRaster = RwTextureGetRaster(bumpTexture);

        _rwOpenGLSetRenderStateNoExtras(rwRENDERSTATETEXTURERASTER, (void *)bumpRaster);
        _rwOpenGLSetRenderState(rwRENDERSTATETEXTUREFILTER, (void *)RwTextureGetFilterMode(bumpTexture));

        _rwOpenGLGetRenderState(rwRENDERSTATEVERTEXALPHAENABLE, (void *)&vertexAlphaEnabled);
        _rwOpenGLGetRenderState(rwRENDERSTATESRCBLEND, (void *)&srcBlend);
        _rwOpenGLGetRenderState(rwRENDERSTATEDESTBLEND, (void *)&destBlend);

        _rwOpenGLSetRenderState(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
        _rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND, (void *)rwBLENDINVSRCALPHA);
        _rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND, (void *)rwBLENDZERO);

        alphaTestEnabled = emu_glIsEnabled(GL_ALPHA_TEST);
        emu_glDisable(GL_ALPHA_TEST);

        instanceData->DrawStored();

        _rwOpenGLGetRenderState(rwRENDERSTATEZWRITEENABLE, (void *)&zWriteEnabled);

        _rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        _rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
        _rwOpenGLSetRenderState(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);

        openglMatFXCalcBumpUVs(instanceData, bumpMapData);

        instanceData->DrawStored();

        if (alphaTestEnabled)
        {
            emu_glEnable(GL_ALPHA_TEST);
        }

        _rwOpenGLSetRenderState(rwRENDERSTATEVERTEXALPHAENABLE, (void *)vertexAlphaEnabled);
        _rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND, (void *)srcBlend);
        _rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND, (void *)destBlend);
        _rwOpenGLSetRenderState(rwRENDERSTATEZWRITEENABLE, (void *)zWriteEnabled);
    }
    else
    {
        _rpMatFXOpenGLDefaultRender(instanceData, baseTexture, flags);
    }
}

static void openglMatFXDualRenderMP(RxOpenGLMeshInstanceData *instanceData, RwTexture *baseTexture,
                                    const RwUInt32 flags, const void *dualDataVoid)
{
    const MatFXDualData *dualData = (const MatFXDualData *)dualDataVoid;
    RwTexture *dualTexture;

    _rpMatFXOpenGLDefaultRender(instanceData, baseTexture, flags);

    dualTexture = dualData->texture;

    if (dualTexture)
    {
        RwBool vertexAlphaEnabled;
        RwBlendFunction srcBlend;
        RwBlendFunction destBlend;
        RwBool zWriteEnabled;

        _rwOpenGLGetRenderState(rwRENDERSTATEVERTEXALPHAENABLE, (void *)&vertexAlphaEnabled);
        _rwOpenGLGetRenderState(rwRENDERSTATESRCBLEND, (void *)&srcBlend);
        _rwOpenGLGetRenderState(rwRENDERSTATEDESTBLEND, (void *)&destBlend);
        _rwOpenGLGetRenderState(rwRENDERSTATEZWRITEENABLE, (void *)&zWriteEnabled);

        _rwOpenGLSetRenderState(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
        _rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND, (void *)dualData->srcBlendMode);
        _rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND, (void *)dualData->dstBlendMode);
        _rwOpenGLSetRenderState(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);

        if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2))
        {
            RwRaster *dualRaster = RwTextureGetRaster(dualTexture);

            _rwOpenGLSetRenderStateNoExtras(rwRENDERSTATETEXTURERASTER, (void *)dualRaster);
            _rwOpenGLSetRenderState(rwRENDERSTATETEXTUREFILTER, (void *)RwTextureGetFilterMode(dualTexture));
        }
        else
        {
            _rwOpenGLSetRenderState(rwRENDERSTATETEXTURERASTER, NULL);
        }

        instanceData->DrawStored();

        _rwOpenGLSetRenderState(rwRENDERSTATEVERTEXALPHAENABLE, (void *)vertexAlphaEnabled);
        _rwOpenGLSetRenderState(rwRENDERSTATESRCBLEND, (void *)srcBlend);
        _rwOpenGLSetRenderState(rwRENDERSTATEDESTBLEND, (void *)destBlend);
        _rwOpenGLSetRenderState(rwRENDERSTATEZWRITEENABLE, (void *)zWriteEnabled);
    }
}

static void openglUVAnimRender(RxOpenGLMeshInstanceData *instanceData, RwTexture *baseTexture, const RwUInt32 flags,
                               const void *uvanimDataVoid)
{
    const MatFXUVAnimData *uvanimData = (const MatFXUVAnimData *)uvanimDataVoid;

    if (uvanimData->baseTransform && !rwMatrixTestFlags(uvanimData->baseTransform, rwMATRIXINTERNALIDENTITY))
    {
        emu_SetTextureMatrixEnabled((float *)uvanimData->baseTransform, TRUE);
        _rpMatFXOpenGLDefaultRender(instanceData, baseTexture, flags);
        emu_SetTextureMatrixEnabled(NULL, FALSE);
    }
    else
    {
        _rpMatFXOpenGLDefaultRender(instanceData, baseTexture, flags);
    }
}
