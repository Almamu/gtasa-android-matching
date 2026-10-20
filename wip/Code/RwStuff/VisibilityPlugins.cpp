// Waiting in wip/: 85 of 89 functions match. Left:
// - RenderVehicleHiDetailAlphaCB, RenderTrainHiDetailAlphaCB and RenderVehicleHiDetailAlphaCB_BigVehicle (4 bytes
//   short each): the original tests `gVehicleDistanceFromCamera > ms_cullCompsDist` first and `dot > 0.0f` under
//   it (an if-converted `vcmpegt`). Ours folds the two into one `and` early, and Reassociate puts `dot > 0.0f`
//   first: the GetDotProductWithCameraVector call comes before the two loads, so its compare ranks lower. Swapping
//   the operands, nesting the ifs, `0.0` and loading the globals before the call don't change it. The original
//   still loads both globals after the call.
// - RenderObjNormalAtomic (same size): the original loads `up` before `camToObj` for the dot product (and still
//   multiplies camToObj * up); ours loads camToObj first whatever the source order.
#include "VisibilityPlugins.h"
#include "handy.h"
#include "lights.h"
#include "../Core/Camera.h"
#include "../Core/Entity.h"
#include "../Core/Game.h"
#include "../Core/ModelIndices.h"
#include "../Core/World.h"
#include "../FrontEnd/MobileSettings.h"
#include "../Core/Renderer.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/BaseModelInfo.h"
#include "../ModelInfo/ClumpModelInfo.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIK.h"
#include "../Weapons/WeaponInfo.h"
#include "../../RWMBR/SDK/gl2toes2/emuinternal.h"
#include "../../RWMBR/SDK/plugin/hanim/rphanim.h"
#include "../../RWMBR/SDK/src/plcore/baimmedi.h"
#include "../../RWMBR/SDK/src/plcore/bavector.h"
#include "../../RWMBR/SDK/world/bamateri.h"
#include "../../RWMBR/SDK/world/pipe/p2/mbr/openglpipe.h"

#define SQR(x) ((x) * (x))

#define rwID_VISIBILITYATOMIC 0x0253F200
#define rwID_VISIBILITYCLUMP 0x0253F201
#define rwID_VISIBILITYFRAME 0x0253F202

typedef RwBool (*ClumpVisibilityCallback)(RpClump *);

struct AtomicVisibilityPlugin
{
    int16 m_modelId;
    uint16 m_flags;
};

struct FrameVisibilityPlugin
{
    u_native m_hierarchyId;
};

struct ClumpVisibilityPlugin
{
    ClumpVisibilityCallback m_visibilityCB;
    int32 m_alpha;
};

#define ATOMICPLG(atom, var) (RWPLUGINOFFSET(AtomicVisibilityPlugin, atom, ms_atomicPluginOffset)->var)
#define FRAMEPLG(frame, var) (RWPLUGINOFFSET(FrameVisibilityPlugin, frame, ms_framePluginOffset)->var)
#define CLUMPPLG(clump, var) (RWPLUGINOFFSET(ClumpVisibilityPlugin, clump, ms_clumpPluginOffset)->var)

RwInt32 CVisibilityPlugins::ms_atomicPluginOffset = -1;
RwInt32 CVisibilityPlugins::ms_framePluginOffset = -1;
RwInt32 CVisibilityPlugins::ms_clumpPluginOffset = -1;
RpAtomicCallBackRender CVisibilityPlugins::ms_defaultRenderer;
RwCamera *CVisibilityPlugins::ms_pCamera;
RwV3d *CVisibilityPlugins::ms_pCameraPosn;
CLinkList<CVisibilityPlugins::AlphaObjectInfo> CVisibilityPlugins::m_alphaList;
CLinkList<CVisibilityPlugins::AlphaObjectInfo> CVisibilityPlugins::m_alphaBoatAtomicList;
CLinkList<CVisibilityPlugins::AlphaObjectInfo> CVisibilityPlugins::m_alphaEntityList;
CLinkList<CVisibilityPlugins::AlphaObjectInfo> CVisibilityPlugins::m_alphaUnderwaterEntityList;
CLinkList<CVisibilityPlugins::AlphaObjectInfo> CVisibilityPlugins::m_alphaReallyDrawLastList;
float CVisibilityPlugins::ms_vehicleLod0RenderMultiPassDist;
float CVisibilityPlugins::ms_vehicleLod0Dist;
float CVisibilityPlugins::ms_vehicleLod1Dist;
float CVisibilityPlugins::ms_bigVehicleLod0Dist;
float CVisibilityPlugins::ms_pedLodDist;
float CVisibilityPlugins::ms_pedFadeDist;
float CVisibilityPlugins::ms_cullCompsDist;
float CVisibilityPlugins::ms_cullBigCompsDist;
CLinkList<CPed *> CVisibilityPlugins::ms_weaponPedsForPC;

float gVehicleDistanceFromCamera;
bool preAlloc;
static float gAngleWithHorizontal;

inline float GetPedDistMult()
{
    return MobileSettings::Get(MS_Visuals) == 0 ? 0.75f : 1.0f;
}

inline void CVisibilityPlugins::RenderVehicleCB_ControlRenderMultiPassLOD(RpAtomic *pAtomic,
                                                                          float vehicleDistanceFromCamera)
{
    if (vehicleDistanceFromCamera < ms_vehicleLod0RenderMultiPassDist)
        ClearAtomicFlag(pAtomic, VEHICLE_ATOMIC_PIPE_NO_EXTRA_PASSES_LOD);
    else
        SetAtomicFlag(pAtomic, VEHICLE_ATOMIC_PIPE_NO_EXTRA_PASSES_LOD);
}

void *CVisibilityPlugins::AtomicConstructor(void *atom, RwInt32 offset, RwInt32 size)
{
    ATOMICPLG(atom, m_modelId) = -1;
    ATOMICPLG(atom, m_flags) = 0;
    return atom;
}

void *CVisibilityPlugins::AtomicCopyConstructor(void *pDestAtom, const void *pSrcAtom, RwInt32 offset, RwInt32 size)
{
    ATOMICPLG(pDestAtom, m_modelId) = ATOMICPLG(pSrcAtom, m_modelId);
    ATOMICPLG(pDestAtom, m_flags) = ATOMICPLG(pSrcAtom, m_flags);
    return pDestAtom;
}

void *CVisibilityPlugins::AtomicDestructor(void *atom, RwInt32 offset, RwInt32 size)
{
    return atom;
}

void *CVisibilityPlugins::FrameConstructor(void *pFrame, RwInt32 offset, RwInt32 size)
{
    FRAMEPLG(pFrame, m_hierarchyId) = 0;
    return pFrame;
}

void *CVisibilityPlugins::FrameCopyConstructor(void *pDestFrame, const void *pSrcFrame, RwInt32 offset, RwInt32 size)
{
    FRAMEPLG(pDestFrame, m_hierarchyId) = FRAMEPLG(pSrcFrame, m_hierarchyId);
    return pDestFrame;
}

void *CVisibilityPlugins::FrameDestructor(void *pFrame, RwInt32 offset, RwInt32 size)
{
    return pFrame;
}

void *CVisibilityPlugins::ClumpConstructor(void *pClump, RwInt32 offset, RwInt32 size)
{
    CLUMPPLG(pClump, m_visibilityCB) = DefaultVisibilityCB;
    CLUMPPLG(pClump, m_alpha) = 255;
    return pClump;
}

void *CVisibilityPlugins::ClumpCopyConstructor(void *pDestClump, const void *pSrcClump, RwInt32 offset, RwInt32 size)
{
    CLUMPPLG(pDestClump, m_visibilityCB) = CLUMPPLG(pSrcClump, m_visibilityCB);
    return pDestClump;
}

void *CVisibilityPlugins::ClumpDestructor(void *pClump, RwInt32 offset, RwInt32 size)
{
    return pClump;
}

RwBool CVisibilityPlugins::PluginAttach()
{
    ms_atomicPluginOffset = RpAtomicRegisterPlugin(sizeof(AtomicVisibilityPlugin), rwID_VISIBILITYATOMIC,
                                                   AtomicConstructor, AtomicDestructor, AtomicCopyConstructor);

    ms_framePluginOffset = RwFrameRegisterPlugin(sizeof(FrameVisibilityPlugin), rwID_VISIBILITYFRAME, FrameConstructor,
                                                 FrameDestructor, FrameCopyConstructor);

    ms_clumpPluginOffset = RpClumpRegisterPlugin(sizeof(ClumpVisibilityPlugin), rwID_VISIBILITYCLUMP, ClumpConstructor,
                                                 ClumpDestructor, ClumpCopyConstructor);

    return ms_atomicPluginOffset != -1 && ms_clumpPluginOffset != -1;
}

void CVisibilityPlugins::Initialise()
{
    m_alphaList.Init(20);
    m_alphaList.GetFirst()->item.dist = 0.0f;
    m_alphaList.GetLast()->item.dist = 100000000.0f;

    m_alphaBoatAtomicList.Init(20);
    m_alphaBoatAtomicList.GetFirst()->item.dist = 0.0f;
    m_alphaBoatAtomicList.GetLast()->item.dist = 100000000.0f;

    m_alphaEntityList.Init(200);
    m_alphaEntityList.GetFirst()->item.dist = 0.0f;
    m_alphaEntityList.GetLast()->item.dist = 100000000.0f;

    m_alphaUnderwaterEntityList.Init(100);
    m_alphaUnderwaterEntityList.GetFirst()->item.dist = 0.0f;
    m_alphaUnderwaterEntityList.GetLast()->item.dist = 100000000.0f;

    m_alphaReallyDrawLastList.Init(50);
    m_alphaReallyDrawLastList.GetFirst()->item.dist = 0.0f;
    m_alphaReallyDrawLastList.GetLast()->item.dist = 100000000.0f;

    ms_weaponPedsForPC.Init(100);
}

void CVisibilityPlugins::Shutdown()
{
    m_alphaList.Shutdown();
    m_alphaBoatAtomicList.Shutdown();
    m_alphaEntityList.Shutdown();
    m_alphaUnderwaterEntityList.Shutdown();
    m_alphaReallyDrawLastList.Shutdown();
    ms_weaponPedsForPC.Shutdown();
}

void CVisibilityPlugins::RenderWeaponPedsForPC()
{
    CLink<CPed *> *pLink = ms_weaponPedsForPC.GetLast()->GetPrevious();

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);

    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)20);

    for (; pLink != ms_weaponPedsForPC.GetFirst(); pLink = pLink->GetPrevious())
    {
        CPed *pPed = pLink->item;

        if (pPed && pPed->m_pWeaponClump)
        {
            pPed->SetupLighting();

            int32 boneId = 24;
            if (pPed->GetWeapon()->GetWeaponType() == WEAPONTYPE_PARACHUTE)
                boneId = 3;

            RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)pPed->m_pRwObject);
            RwMatrix *pBoneMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[RpHAnimIDGetIndex(pHierarchy, boneId)];

            RwFrame *pFrame = RpClumpGetFrame(pPed->m_pWeaponClump);
            RwMatrix *pMatrix = RwFrameGetMatrix(pFrame);

            *pMatrix = *pBoneMatrix;

            if (pPed->GetWeapon()->GetWeaponType() == WEAPONTYPE_PARACHUTE)
            {
                static RwV3d parachuteOffset = {0.1f, -0.15f, 0.0f};
                RwMatrixTranslate(pMatrix, &parachuteOffset, rwCOMBINEPRECONCAT);
                RwMatrixRotate(pMatrix, &CPedIK::YaxisIK, 90.0f, rwCOMBINEPRECONCAT);
            }

            pPed->SetGunFlashAlpha(false);
            RwFrameUpdateObjects(pFrame);
            RpClumpRender(pPed->m_pWeaponClump);

            if (CWeaponInfo::GetWeaponInfo(pPed->GetWeapon()->GetWeaponType(), pPed->GetWeaponSkill())
                    ->IsWeaponFlagSet(WEAPONINFO_TWIN_PISTOL))
            {
                *pMatrix = RpHAnimHierarchyGetMatrixArray(pHierarchy)[RpHAnimIDGetIndex(pHierarchy, 34)];

                static RwV3d axis = {1.0f, 0.0f, 0.0f};
                RwMatrixRotate(pMatrix, &axis, 180.0f, rwCOMBINEPRECONCAT);

                static RwV3d trans = {0.04f, -0.05f, 0.0f};
                RwMatrixTranslate(pMatrix, &trans, rwCOMBINEPRECONCAT);

                pPed->SetGunFlashAlpha(true);
                RwFrameUpdateObjects(pFrame);
                RpClumpRender(pPed->m_pWeaponClump);
            }

            pPed->ResetGunFlashAlpha();
        }
    }
}

void CVisibilityPlugins::SetModelInfoIndex(RpAtomic *pAtomic, int32 index)
{
    ATOMICPLG(pAtomic, m_modelId) = index;
}

int32 CVisibilityPlugins::GetModelInfoIndex(RpAtomic *pAtomic)
{
    return ATOMICPLG(pAtomic, m_modelId);
}

CBaseModelInfo *CVisibilityPlugins::GetModelInfo(RpAtomic *pAtomic)
{
    int32 index = ATOMICPLG(pAtomic, m_modelId);
    if (index == -1)
        return NULL;

    return CModelInfo::GetModelInfo(index);
}

void CVisibilityPlugins::SetAtomicId(RpAtomic *pAtomic, int32 id)
{
    ATOMICPLG(pAtomic, m_flags) = id;
}

void CVisibilityPlugins::SetAtomicFlag(RpAtomic *pAtomic, uint16 flag)
{
    ATOMICPLG(pAtomic, m_flags) |= flag;
}

static RpAtomic *setClumpForAllAtomicsFlagCB(RpAtomic *pAtomic, void *data)
{
    CVisibilityPlugins::SetAtomicFlag(pAtomic, (u_native)data);
    return pAtomic;
}

void CVisibilityPlugins::SetClumpForAllAtomicsFlag(RpClump *pClump, int32 id)
{
    RpClumpForAllAtomics(pClump, setClumpForAllAtomicsFlagCB, (void *)id);
}

void CVisibilityPlugins::ClearAtomicFlag(RpAtomic *pAtomic, uint16 flag)
{
    ATOMICPLG(pAtomic, m_flags) &= ~flag;
}

static RpAtomic *clearClumpForAllAtomicsFlagCB(RpAtomic *pAtomic, void *data)
{
    CVisibilityPlugins::ClearAtomicFlag(pAtomic, (u_native)data);
    return pAtomic;
}

void CVisibilityPlugins::ClearClumpForAllAtomicsFlag(RpClump *pClump, int32 id)
{
    RpClumpForAllAtomics(pClump, clearClumpForAllAtomicsFlagCB, (void *)id);
}

int32 CVisibilityPlugins::GetAtomicId(RpAtomic *pAtomic)
{
    return ATOMICPLG(pAtomic, m_flags);
}

void CVisibilityPlugins::SetUserValue(RpAtomic *pAtomic, uint16 value)
{
    ATOMICPLG(pAtomic, m_flags) = value;
}

uint16 CVisibilityPlugins::GetUserValue(RpAtomic *pAtomic)
{
    return ATOMICPLG(pAtomic, m_flags);
}

void CVisibilityPlugins::SetupVehicleVariables(RpClump *pClump)
{
    if (RwObjectGetType(pClump) != rpCLUMP)
        return;

    RwFrame *pFrame = RpClumpGetFrame(pClump);

    gVehicleDistanceFromCamera = GetDistanceSquaredFromCamera(pFrame);

    RwV3d diff;
    RwV3dSub(&diff, ms_pCameraPosn, RwMatrixGetPos(RwFrameGetMatrix(pFrame)));

    gAngleWithHorizontal = CMaths::ATan2(diff.z, CMaths::Sqrt(diff.x * diff.x + diff.y * diff.y));
}

RpMaterial *SetAlphaCB(RpMaterial *pMaterial, void *pData)
{
    RpMaterialGetColor(pMaterial)->alpha = (RwUInt8)(u_native)pData;
    return pMaterial;
}

RpAtomic *CVisibilityPlugins::RenderWheelAtomicCB(RpAtomic *pAtomic)
{
    AtomicDefaultRenderCallBack(pAtomic);
    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderObjNormalAtomic(RpAtomic *pAtomic)
{
    RwMatrix *pMatrix = RwFrameGetLTM(RpAtomicGetFrame(pAtomic));

    RwV3d camToObj;
    RwV3dSub(&camToObj, RwMatrixGetPos(pMatrix), ms_pCameraPosn);

    float dist = RwV3dLength(&camToObj);

    float dot = RwV3dDotProduct(RwMatrixGetUp(pMatrix), &camToObj);
    if (dist > 8.0f && dot < -0.3f * dist)
        return pAtomic;

    AtomicDefaultRenderCallBack(pAtomic);
    return pAtomic;
}

void CVisibilityPlugins::RenderAtomicWithAlpha(RpAtomic *pAtomic, int32 alpha)
{
    emu_EnableAlphaModulate(alpha / 255.0f);

    AtomicDefaultRenderCallBack(pAtomic);

    emu_DisableAlphaModulate();
}

int32 CVisibilityPlugins::CalculateFadingAtomicAlpha(CBaseModelInfo *pModelInfo, CEntity *pEntity, float dist)
{
    float fadeDist = GetFadeDistMult() * 22.0f;
    float lodDist = CMaths::Min(pModelInfo->GetLodDistance(),
                                CRenderer::ms_fFarClipPlane + pModelInfo->GetColModel().GetBoundRadius());

    if (!pEntity->GetLod())
    {
        float distance = CMaths::Min(pModelInfo->GetLodDistanceUnscaled(), lodDist);
        if (distance > 150.0f)
            fadeDist = distance / 15.0f + 10.0f;

        if (pEntity->m_nFlags.bIsBIGBuilding)
            lodDist *= CRenderer::GetLowLodDistanceScale();
    }

    float alpha = (lodDist + GetFadeDistMult() * 22.0f - dist) / fadeDist * 0.8f;
    alpha = CMaths::Min(alpha, 1.0f);

    return alpha * pModelInfo->GetAlpha();
}

void CVisibilityPlugins::SetupRenderFadingAtomic(CBaseModelInfo *pModelInfo, int32 alpha)
{
    if (pModelInfo->GetDrawAdditive())
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
}

void CVisibilityPlugins::ResetRenderFadingAtomic(CBaseModelInfo *pModelInfo)
{
    if (pModelInfo->GetDrawAdditive())
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
}

void CVisibilityPlugins::RenderFadingAtomic(CBaseModelInfo *pModelInfo, RpAtomic *pAtomic, int32 alpha)
{
    SetupRenderFadingAtomic(pModelInfo, alpha);
    RenderAtomicWithAlpha(pAtomic, alpha);
    ResetRenderFadingAtomic(pModelInfo);
}

RpAtomic *CVisibilityPlugins::RenderAtomicWithAlphaCB(RpAtomic *pAtomic, void *pAlpha)
{
    if (RpAtomicGetFlags(pAtomic) & rpATOMICRENDER)
        RenderAtomicWithAlpha(pAtomic, *(int32 *)pAlpha);

    return pAtomic;
}

void CVisibilityPlugins::RenderFadingClump(CBaseModelInfo *pModelInfo, RpClump *pClump, int32 alpha)
{
    SetupRenderFadingAtomic(pModelInfo, alpha);
    RpClumpForAllAtomics(pClump, RenderAtomicWithAlphaCB, &alpha);
    ResetRenderFadingAtomic(pModelInfo);
}

RpAtomic *CVisibilityPlugins::RenderVehicleReallyLowDetailCB(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera >= ms_vehicleLod0Dist)
    {
        SetAtomicFlag(pAtomic, VEHICLE_ATOMIC_PIPE_NO_EXTRA_PASSES_LOD);

        int32 alpha = GetClumpAlpha(RpAtomicGetClump(pAtomic));

        if (alpha == 255)
            AtomicDefaultRenderCallBack(pAtomic);
        else
            RenderAtomicWithAlpha(pAtomic, alpha);
    }

    return pAtomic;
}

float CVisibilityPlugins::GetDotProductWithCameraVector(RwMatrix *pMatrix, RwMatrix *pCarMatrix, uint32 atomicId)
{
    RwV3d camToObj;
    float dotProduct1;
    float dotProduct2;

    RwV3dSub(&camToObj, RwMatrixGetPos(pMatrix), ms_pCameraPosn);

    if (atomicId & (VEHICLE_ATOMIC_FRONT | VEHICLE_ATOMIC_REAR))
        dotProduct1 = RwV3dDotProduct(&camToObj, RwMatrixGetUp(pCarMatrix));
    else if (atomicId & (VEHICLE_ATOMIC_LEFT | VEHICLE_ATOMIC_RIGHT))
        dotProduct1 = RwV3dDotProduct(&camToObj, RwMatrixGetRight(pCarMatrix));
    else
        dotProduct1 = 0.0f;

    if (atomicId & (VEHICLE_ATOMIC_REAR | VEHICLE_ATOMIC_LEFT))
        dotProduct1 = -dotProduct1;

    uint32 doorFlags = atomicId & (VEHICLE_ATOMIC_REARDOOR | VEHICLE_ATOMIC_FRONTDOOR);

    if (atomicId & VEHICLE_ATOMIC_TOP)
    {
        float dotProduct3 = RwV3dDotProduct(&camToObj, RwMatrixGetAt(pCarMatrix));

        if (doorFlags)
            dotProduct1 += dotProduct3 * 0.25f;
        else
            return dotProduct1 + dotProduct3 * 2.5f;
    }

    if (doorFlags)
    {
        if (atomicId & VEHICLE_ATOMIC_REARDOOR)
            dotProduct2 = -RwV3dDotProduct(&camToObj, RwMatrixGetUp(pCarMatrix));
        else if (atomicId & VEHICLE_ATOMIC_FRONTDOOR)
            dotProduct2 = RwV3dDotProduct(&camToObj, RwMatrixGetUp(pCarMatrix));

        if (dotProduct1 < 0.0f && dotProduct2 < 0.0f)
            dotProduct1 += dotProduct2;

        if (dotProduct1 > 0.0f && dotProduct2 > 0.0f)
            dotProduct1 += dotProduct2;
    }

    return dotProduct1;
}

RpAtomic *CVisibilityPlugins::RenderVehicleHiDetailCB(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_vehicleLod0Dist)
    {
        RenderVehicleCB_ControlRenderMultiPassLOD(pAtomic, gVehicleDistanceFromCamera);

        RwFrame *pCarFrame = RpClumpGetFrame(RpAtomicGetClump(pAtomic));
        uint32 flags = GetAtomicId(pAtomic);

        if (gVehicleDistanceFromCamera > ms_cullCompsDist && !(flags & VEHICLE_ATOMIC_DONTCULL) &&
            gAngleWithHorizontal < 0.2f)
        {
            RwMatrix *pMatrix = RwFrameGetLTM(RpAtomicGetFrame(pAtomic));
            float dot = GetDotProductWithCameraVector(pMatrix, RwFrameGetLTM(pCarFrame), flags);

            if (dot > 0.0f && ((flags & VEHICLE_ATOMIC_FLAT) || dot * dot > gVehicleDistanceFromCamera * 0.1f))
                return pAtomic;
        }

        AtomicDefaultRenderCallBack(pAtomic);
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderVehicleHiDetailAlphaCB(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_vehicleLod0Dist)
    {
        RenderVehicleCB_ControlRenderMultiPassLOD(pAtomic, gVehicleDistanceFromCamera);

        RpClump *pClump = RpAtomicGetClump(pAtomic);
        RwFrame *pCarFrame = RpClumpGetFrame(pClump);
        RwFrame *pFrame = RpAtomicGetFrame(pAtomic);

        RwMatrix *pMatrix = RwFrameGetLTM(pFrame);
        uint32 flags = GetAtomicId(pAtomic);
        float dot = GetDotProductWithCameraVector(pMatrix, RwFrameGetLTM(pCarFrame), flags);

        if (gVehicleDistanceFromCamera > ms_cullCompsDist && dot > 0.0f && !(flags & VEHICLE_ATOMIC_DONTCULL) &&
            gAngleWithHorizontal < 0.2f)
        {
            if ((flags & VEHICLE_ATOMIC_FLAT) || dot * dot > gVehicleDistanceFromCamera * 0.1f)
                return pAtomic;
        }

        if (flags & VEHICLE_ATOMIC_ALPHA)
        {
            if (!InsertAtomicIntoSortedList(pAtomic, gVehicleDistanceFromCamera - 0.0001f))
                AtomicDefaultRenderCallBack(pAtomic);
        }
        else
        {
            if (!InsertAtomicIntoSortedList(pAtomic, gVehicleDistanceFromCamera + dot))
                AtomicDefaultRenderCallBack(pAtomic);
        }
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderHeliRotorAlphaCB(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_bigVehicleLod0Dist)
    {
        RpClump *pClump = RpAtomicGetClump(pAtomic);
        RwFrame *pCarFrame = RpClumpGetFrame(pClump);
        RwFrame *pFrame = RpAtomicGetFrame(pAtomic);

        RwMatrix *pMatrix = RwFrameGetLTM(pFrame);
        RwMatrix *pCarMatrix = RwFrameGetLTM(pCarFrame);

        RwV3d camToObj;
        RwV3dSub(&camToObj, RwMatrixGetPos(pMatrix), ms_pCameraPosn);
        float dot = RwV3dDotProduct(&camToObj, RwMatrixGetAt(pCarMatrix));

        if (!InsertAtomicIntoSortedList(pAtomic, gVehicleDistanceFromCamera + dot * 20.0f))
            AtomicDefaultRenderCallBack(pAtomic);
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderHeliTailRotorAlphaCB(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_vehicleLod0Dist)
    {
        RpClump *pClump = RpAtomicGetClump(pAtomic);
        RwFrame *pCarFrame = RpClumpGetFrame(pClump);
        RwFrame *pFrame = RpAtomicGetFrame(pAtomic);

        RwMatrix *pMatrix = RwFrameGetLTM(pFrame);
        RwMatrix *pCarMatrix = RwFrameGetLTM(pCarFrame);

        RwV3d camToObj;
        RwV3dSub(&camToObj, RwMatrixGetPos(pMatrix), ms_pCameraPosn);
        float dot = -RwV3dDotProduct(&camToObj, RwMatrixGetRight(pCarMatrix)) -
                    RwV3dDotProduct(&camToObj, RwMatrixGetUp(pCarMatrix));

        if (!InsertAtomicIntoSortedList(pAtomic, gVehicleDistanceFromCamera + dot))
            AtomicDefaultRenderCallBack(pAtomic);
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderTrainHiDetailCB(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_bigVehicleLod0Dist)
    {
        RenderVehicleCB_ControlRenderMultiPassLOD(pAtomic, gVehicleDistanceFromCamera);

        RwFrame *pCarFrame = RpClumpGetFrame(RpAtomicGetClump(pAtomic));
        uint32 flags = GetAtomicId(pAtomic);

        if (gVehicleDistanceFromCamera > ms_cullCompsDist && !(flags & VEHICLE_ATOMIC_DONTCULL) &&
            gAngleWithHorizontal < 0.2f)
        {
            RwMatrix *pMatrix = RwFrameGetLTM(RpAtomicGetFrame(pAtomic));
            float dot = GetDotProductWithCameraVector(pMatrix, RwFrameGetLTM(pCarFrame), flags);

            if (dot > 0.0f && ((flags & VEHICLE_ATOMIC_FLAT) || dot * dot > gVehicleDistanceFromCamera * 0.1f))
                return pAtomic;
        }

        AtomicDefaultRenderCallBack(pAtomic);
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderTrainHiDetailAlphaCB(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_bigVehicleLod0Dist)
    {
        RenderVehicleCB_ControlRenderMultiPassLOD(pAtomic, gVehicleDistanceFromCamera);

        RpClump *pClump = RpAtomicGetClump(pAtomic);
        RwFrame *pCarFrame = RpClumpGetFrame(pClump);
        RwFrame *pFrame = RpAtomicGetFrame(pAtomic);

        RwMatrix *pMatrix = RwFrameGetLTM(pFrame);
        uint32 flags = GetAtomicId(pAtomic);
        float dot = GetDotProductWithCameraVector(pMatrix, RwFrameGetLTM(pCarFrame), flags);

        if (gVehicleDistanceFromCamera > ms_cullCompsDist && dot > 0.0f && !(flags & VEHICLE_ATOMIC_DONTCULL) &&
            gAngleWithHorizontal < 0.2f)
        {
            if ((flags & VEHICLE_ATOMIC_FLAT) || dot * dot > gVehicleDistanceFromCamera * 0.1f)
                return pAtomic;
        }

        if (flags & VEHICLE_ATOMIC_ALPHA)
        {
            if (!InsertAtomicIntoSortedList(pAtomic, gVehicleDistanceFromCamera))
                AtomicDefaultRenderCallBack(pAtomic);
        }
        else
        {
            if (!InsertAtomicIntoSortedList(pAtomic, gVehicleDistanceFromCamera + dot))
                AtomicDefaultRenderCallBack(pAtomic);
        }
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderVehicleReallyLowDetailCB_BigVehicle(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera >= ms_bigVehicleLod0Dist)
        AtomicDefaultRenderCallBack(pAtomic);

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderVehicleHiDetailCB_BigVehicle(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_bigVehicleLod0Dist)
    {
        RenderVehicleCB_ControlRenderMultiPassLOD(pAtomic, gVehicleDistanceFromCamera);

        RpClump *pClump = RpAtomicGetClump(pAtomic);
        RwFrame *pCarFrame = RpClumpGetFrame(pClump);

        if (gVehicleDistanceFromCamera > ms_cullBigCompsDist && !(GetAtomicId(pAtomic) & VEHICLE_ATOMIC_DONTCULL) &&
            gAngleWithHorizontal < 0.2f)
        {
            RwMatrix *pMatrix = RwFrameGetLTM(RpAtomicGetFrame(pAtomic));

            if (GetDotProductWithCameraVector(pMatrix, RwFrameGetLTM(pCarFrame), GetAtomicId(pAtomic)) > 0.0f)
                return pAtomic;
        }

        AtomicDefaultRenderCallBack(pAtomic);
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderVehicleHiDetailAlphaCB_BigVehicle(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_bigVehicleLod0Dist)
    {
        RenderVehicleCB_ControlRenderMultiPassLOD(pAtomic, gVehicleDistanceFromCamera);

        RpClump *pClump = RpAtomicGetClump(pAtomic);
        RwFrame *pCarFrame = RpClumpGetFrame(pClump);
        RwFrame *pFrame = RpAtomicGetFrame(pAtomic);

        RwMatrix *pMatrix = RwFrameGetLTM(pFrame);
        uint32 flags = GetAtomicId(pAtomic);
        float dot = GetDotProductWithCameraVector(pMatrix, RwFrameGetLTM(pCarFrame), flags);

        if (gVehicleDistanceFromCamera > ms_cullBigCompsDist && dot > 0.0f && !(flags & VEHICLE_ATOMIC_DONTCULL) &&
            gAngleWithHorizontal < 0.2f)
        {
            if ((flags & VEHICLE_ATOMIC_FLAT) || dot * dot > gVehicleDistanceFromCamera * 0.1f)
                return pAtomic;
        }

        if (flags & VEHICLE_ATOMIC_ALPHA)
        {
            if (!InsertAtomicIntoSortedList(pAtomic, gVehicleDistanceFromCamera - 0.0001f))
                AtomicDefaultRenderCallBack(pAtomic);
        }
        else
        {
            if (!InsertAtomicIntoSortedList(pAtomic, gVehicleDistanceFromCamera + dot))
                AtomicDefaultRenderCallBack(pAtomic);
        }
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderVehicleLoDetailCB_Boat(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera >= ms_vehicleLod0Dist)
    {
        SetAtomicFlag(pAtomic, VEHICLE_ATOMIC_PIPE_NO_EXTRA_PASSES_LOD);

        RpClump *pClump = RpAtomicGetClump(pAtomic);
        int32 alpha = GetClumpAlpha(pClump);

        if (alpha == 255)
            AtomicDefaultRenderCallBack(pAtomic);
        else
            RenderAtomicWithAlpha(pAtomic, alpha);
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderVehicleHiDetailCB_Boat(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_vehicleLod0Dist)
    {
        RenderVehicleCB_ControlRenderMultiPassLOD(pAtomic, gVehicleDistanceFromCamera);

        AtomicDefaultRenderCallBack(pAtomic);
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderVehicleHiDetailAlphaCB_Boat(RpAtomic *pAtomic)
{
    if (gVehicleDistanceFromCamera < ms_vehicleLod0Dist)
    {
        RenderVehicleCB_ControlRenderMultiPassLOD(pAtomic, gVehicleDistanceFromCamera);

        if (GetAtomicId(pAtomic) & VEHICLE_ATOMIC_ALPHA)
        {
            if (!InsertAtomicIntoBoatSortedList(pAtomic, gVehicleDistanceFromCamera))
                AtomicDefaultRenderCallBack(pAtomic);
        }
        else
        {
            AtomicDefaultRenderCallBack(pAtomic);
        }
    }

    return pAtomic;
}

RpMaterial *SetTextureCB(RpMaterial *pMaterial, void *pData)
{
    RpMaterialSetTexture(pMaterial, (RwTexture *)pData);
    return pMaterial;
}

RpAtomic *CVisibilityPlugins::RenderPlayerCB(RpAtomic *pAtomic)
{
    RwTexture *pTexture = CWorld::Players[0].m_pSkinTexture;
    if (pTexture)
        RpGeometryForAllMaterials(RpAtomicGetGeometry(pAtomic), SetTextureCB, pTexture);

    AtomicDefaultRenderCallBack(pAtomic);
    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderPedCB(RpAtomic *pAtomic)
{
    RpClump *pClump = RpAtomicGetClump(pAtomic);
    float dist = GetDistanceSquaredFromCamera(RpClumpGetFrame(pClump));

    if (dist < ms_pedLodDist)
    {
        int32 alpha = GetClumpAlpha(pClump);

        if (alpha == 255)
            AtomicDefaultRenderCallBack(pAtomic);
        else
            RenderAtomicWithAlpha(pAtomic, alpha);
    }

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderFadingClumpCB(RpAtomic *pAtomic)
{
    RpClump *pClump = RpAtomicGetClump(pAtomic);
    int32 alpha = GetClumpAlpha(pClump);

    if (alpha == 255)
        AtomicDefaultRenderCallBack(pAtomic);
    else
        RenderAtomicWithAlpha(pAtomic, alpha);

    return pAtomic;
}

RpAtomic *CVisibilityPlugins::RenderWeaponCB(RpAtomic *pAtomic)
{
    RpClump *pClump = RpAtomicGetClump(pAtomic);
    CClumpModelInfo *pModelInfo = GetClumpModelInfo(pClump);
    float len = GetDistanceSquaredFromCamera(RpClumpGetFrame(pClump));
    float lodDist = pModelInfo->GetLodDistance();

    if (len < lodDist * lodDist)
        AtomicDefaultRenderCallBack(pAtomic);

    return pAtomic;
}

void CVisibilityPlugins::SetAtomicRenderCallback(RpAtomic *pAtomic, RpAtomicCallBackRender renderCB)
{
    if (renderCB == NULL)
        renderCB = AtomicDefaultRenderCallBack;

    RpAtomicSetRenderCallBack(pAtomic, renderCB);
}

void CVisibilityPlugins::SetRenderWareCamera(RwCamera *pCamera)
{
    ms_pCamera = pCamera;
    ms_pCameraPosn = RwMatrixGetPos(RwFrameGetMatrix(RwCameraGetFrame(pCamera)));

    ms_cullCompsDist = SQR(TheCamera.LODDistMultiplier * 20.0f);
    ms_cullBigCompsDist = SQR(TheCamera.LODDistMultiplier * 50.0f);

    ms_vehicleLod0RenderMultiPassDist = 2.0f * SQR(TheCamera.GenerationDistMultiplier * 45.0f);
    ms_vehicleLod0Dist = 2.0f * SQR(TheCamera.GenerationDistMultiplier * 70.0f);
    ms_vehicleLod1Dist = 2.0f * SQR(TheCamera.GenerationDistMultiplier * 150.0f);
    ms_bigVehicleLod0Dist = 2.0f * SQR(TheCamera.GenerationDistMultiplier * 150.0f);

    ms_pedLodDist = 2.0f * SQR(TheCamera.LODDistMultiplier * (60.0f * GetPedDistMult()));
    ms_pedFadeDist = 2.0f * SQR(TheCamera.LODDistMultiplier * (70.0f * GetPedDistMult()));
}

RwBool CVisibilityPlugins::IsAtomicVisible(RpAtomic *pAtomic)
{
    RwSphere sphere = *RpAtomicGetBoundingSphere(pAtomic);
    RwV3dTransformPoints(&sphere.center, &sphere.center, 1, RwFrameGetMatrix(RpAtomicGetFrame(pAtomic)));
    return RwCameraFrustumTestSphere(ms_pCamera, &sphere) != rwSPHEREOUTSIDE;
}

void CVisibilityPlugins::SetFrameHierarchyId(RwFrame *pFrame, u_native value)
{
    FRAMEPLG(pFrame, m_hierarchyId) = value;
}

u_native CVisibilityPlugins::GetFrameHierarchyId(RwFrame *pFrame)
{
    return FRAMEPLG(pFrame, m_hierarchyId);
}

RwBool CVisibilityPlugins::DefaultVisibilityCB(RpClump *pClump)
{
    return TRUE;
}

RwBool CVisibilityPlugins::FrustumSphereCB(RpClump *pClump)
{
    // FAKEMATCH: the original's sphere is 16-aligned on the stack (the copy stores with :128 after realigning sp);
    // the DWARF only says RwSphere
    RwSphere sphere __attribute__((aligned(16)));
    RwFrame *pFrame = RpClumpGetFrame(pClump);
    CClumpModelInfo *pModel = (CClumpModelInfo *)GetFrameHierarchyId(pFrame);

    sphere = *(RwSphere *)&pModel->GetColModel().GetBoundOffset();

    RwV3dTransformPoints(&sphere.center, &sphere.center, 1, RwFrameGetLTM(pFrame));

    return RwCameraFrustumTestSphere(ms_pCamera, &sphere) != rwSPHEREOUTSIDE;
}

RwBool CVisibilityPlugins::VehicleVisibilityCB(RpClump *pClump)
{
    if (GetDistanceSquaredFromCamera(RpClumpGetFrame(pClump)) > ms_vehicleLod1Dist)
        return FALSE;

    return FrustumSphereCB(pClump);
}

RwBool CVisibilityPlugins::VehicleVisibilityCB_BigVehicle(RpClump *pClump)
{
    return FrustumSphereCB(pClump);
}

void CVisibilityPlugins::SetClumpModelInfo(RpClump *pClump, CClumpModelInfo *pModelInfo)
{
    SetFrameHierarchyId(RpClumpGetFrame(pClump), (u_native)pModelInfo);

    if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
    {
        VehicleType type = ((CVehicleModelInfo *)pModelInfo)->GetVehicleClass();

        if (type == VEHICLE_TYPE_TRAIN || type == VEHICLE_TYPE_FAKE_PLANE)
            CLUMPPLG(pClump, m_visibilityCB) = VehicleVisibilityCB_BigVehicle;
        else
            CLUMPPLG(pClump, m_visibilityCB) = VehicleVisibilityCB;
    }
}

CClumpModelInfo *CVisibilityPlugins::GetClumpModelInfo(RpClump *pClump)
{
    return (CClumpModelInfo *)GetFrameHierarchyId(RpClumpGetFrame(pClump));
}

RwBool CVisibilityPlugins::IsClumpVisible(RpClump *pClump)
{
    return CLUMPPLG(pClump, m_visibilityCB)(pClump);
}

void CVisibilityPlugins::SetClumpAlpha(RpClump *pClump, int32 alpha)
{
    CLUMPPLG(pClump, m_alpha) = alpha;
}

int32 CVisibilityPlugins::GetClumpAlpha(RpClump *pClump)
{
    return CLUMPPLG(pClump, m_alpha);
}

void CVisibilityPlugins::InitAlphaAtomicList()
{
    m_alphaList.Clear();
}

void CVisibilityPlugins::InitAlphaEntityList()
{
    m_alphaEntityList.Clear();
    m_alphaBoatAtomicList.Clear();
    m_alphaUnderwaterEntityList.Clear();
    m_alphaReallyDrawLastList.Clear();
}

bool CVisibilityPlugins::InsertAtomicIntoSortedList(RpAtomic *pAtomic, float dist)
{
    AlphaObjectInfo info;
    info.pObj = pAtomic;
    info.RenderFn = RenderAtomic;
    info.dist = dist;

    return m_alphaList.InsertSorted(info) != NULL;
}

bool CVisibilityPlugins::InsertAtomicIntoBoatSortedList(RpAtomic *pAtomic, float dist)
{
    AlphaObjectInfo info;
    info.pObj = pAtomic;
    info.RenderFn = RenderAtomic;
    info.dist = dist;

    return m_alphaBoatAtomicList.InsertSorted(info) != NULL;
}

bool CVisibilityPlugins::InsertEntityIntoSortedList(CEntity *pEntity, float dist)
{
    AlphaObjectInfo info;
    info.pObj = pEntity;
    info.RenderFn = RenderEntity;
    info.dist = dist;

    if (pEntity->GetModelIndex() == MI_GRASSHOUSE || pEntity->GetModelIndex() == MI_GASSTATION)
    {
        if (InsertEntityIntoReallyDrawLastList(pEntity, dist))
            return true;
    }

    if (pEntity->m_nFlags.bUnderwater)
        return m_alphaUnderwaterEntityList.InsertSorted(info) != NULL;

    return m_alphaEntityList.InsertSorted(info) != NULL;
}

bool CVisibilityPlugins::InsertEntityIntoUnderwaterList(CEntity *pEntity, float dist)
{
    AlphaObjectInfo info;
    info.pObj = pEntity;
    info.RenderFn = RenderEntity;
    info.dist = dist;

    return m_alphaUnderwaterEntityList.InsertSorted(info) != NULL;
}

bool CVisibilityPlugins::InsertObjectIntoSortedList(void *pObj, float dist, RenderFunction fn)
{
    AlphaObjectInfo info;
    info.pObj = pObj;
    info.RenderFn = fn;
    info.dist = dist;

    return m_alphaEntityList.InsertSorted(info) != NULL;
}

bool CVisibilityPlugins::InsertAtomicIntoReallyDrawLastList(RpAtomic *pAtomic, float dist)
{
    AlphaObjectInfo info;
    info.pObj = pAtomic;
    info.RenderFn = RenderAtomic;
    info.dist = dist;

    return m_alphaReallyDrawLastList.InsertSorted(info) != NULL;
}

bool CVisibilityPlugins::InsertEntityIntoReallyDrawLastList(CEntity *pEntity, float dist)
{
    AlphaObjectInfo info;
    info.pObj = pEntity;
    info.RenderFn = RenderEntity;
    info.dist = dist;

    return m_alphaReallyDrawLastList.InsertSorted(info) != NULL;
}

void CVisibilityPlugins::RenderAlphaAtomics()
{
    RenderOrderedList(m_alphaList);
}

void CVisibilityPlugins::RenderBoatAlphaAtomics()
{
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    RenderOrderedList(m_alphaBoatAtomicList);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLBACK);
}

void CVisibilityPlugins::RenderAtomic(void *pObj, float dist)
{
    AtomicDefaultRenderCallBack((RpAtomic *)pObj);
}

void CVisibilityPlugins::RenderEntity(void *pObj, float dist)
{
    CEntity *pEntity = (CEntity *)pObj;

    if (!pEntity->GetRwObject())
        return;

    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(pEntity->GetModelIndex());
    if (pModelInfo->GetDontWriteZBuffer())
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);

    if (pEntity->m_nFlags.bDistanceFade)
    {
        RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)0);

        int32 alpha = CalculateFadingAtomicAlpha(pModelInfo, pEntity, dist);

        pEntity->m_nFlags.bImBeingRendered = true;

        if (!pEntity->m_nFlags.bBackfaceCulled)
            RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);

        bool bLightingSetup = pEntity->SetupLighting();

        if (RwObjectGetType(pEntity->GetRwObject()) == rpATOMIC)
            RenderFadingAtomic(pModelInfo, (RpAtomic *)pEntity->GetRwObject(), alpha);
        else
            RenderFadingClump(pModelInfo, (RpClump *)pEntity->GetRwObject(), alpha);

        pEntity->RemoveLighting(bLightingSetup);

        pEntity->m_nFlags.bImBeingRendered = false;

        if (!pEntity->m_nFlags.bBackfaceCulled)
            RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLBACK);
    }
    else
    {
        if (!CGame::currArea && !pModelInfo->GetDontWriteZBuffer())
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)100);
        else
            RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)0);

        CRenderer::RenderOneNonRoad(pEntity);
    }

    if (pModelInfo->GetDontWriteZBuffer())
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
}

void CVisibilityPlugins::RenderOrderedList(CLinkList<AlphaObjectInfo> &list)
{
    for (CLink<AlphaObjectInfo> *pLink = list.GetLast()->GetPrevious(); pLink != list.GetFirst();
         pLink = pLink->GetPrevious())
        pLink->item.RenderFn(pLink->item.pObj, pLink->item.dist);
}

void CVisibilityPlugins::RenderFadingEntities()
{
    if (MobileSettings::Get(MS_Visuals) == 3)
    {
        _rpSkipBlendRender(true);
        _rpSkipNonblendRender(false);

        RenderOrderedList(m_alphaEntityList);

        _rpSkipBlendRender(false);
        _rpSkipNonblendRender(true);

        RenderOrderedList(m_alphaEntityList);

        _rpSkipNonblendRender(false);
    }
    else
    {
        RenderOrderedList(m_alphaEntityList);
    }

    RenderBoatAlphaAtomics();
}

void CVisibilityPlugins::RenderFadingUnderwaterEntities()
{
    RenderOrderedList(m_alphaUnderwaterEntityList);
}

void CVisibilityPlugins::RenderReallyDrawLastObjects()
{
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);

    SetAmbientColours();
    DeActivateDirectional();

    RenderOrderedList(m_alphaReallyDrawLastList);

    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
}

float CVisibilityPlugins::GetDistanceSquaredFromCamera(RwFrame *pFrame)
{
    RwMatrix *pMatrix = RwFrameGetLTM(pFrame);
    RwV3d *pAtomPosn = RwMatrixGetPos(pMatrix);
    RwV3d result;

    RwV3dSub(&result, pAtomPosn, ms_pCameraPosn);
    return RwV3dDotProduct(&result, &result);
}

float CVisibilityPlugins::GetDistanceSquaredFromCamera(RwV3d *pVec)
{
    RwV3d result;

    RwV3dSub(&result, pVec, ms_pCameraPosn);
    return RwV3dDotProduct(&result, &result);
}
