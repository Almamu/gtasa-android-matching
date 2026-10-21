#include "AtomicModelInfo.h"
#include "ModelInfo.h"
#include "TimeModelInfo.h"
#include "../Animation/AnimManager.h"
#include "../Control/tag.h"
#include "../Core/KeyGen.h"
#include "../Pipes/CarFXRenderer.h"
#include "../Pipes/CustomBuildingRenderer.h"
#include "../Renderer/2DEffect.h"
#include <string.h>

bool CDamageAtomicModelInfo::m_bCreateDamagedVersion;

void CAtomicModelInfo::SetAtomic(RpAtomic *pAtomic)
{
    RpGeometry *pGeom;

    if (m_pRwObject)
    {
        pGeom = RpAtomicGetGeometry((RpAtomic *)m_pRwObject);

        m_num2dEffects -= RpGeometryGetNum2dEffects(pGeom);
    }

    m_pRwObject = (RwObject *)pAtomic;

    pGeom = RpAtomicGetGeometry(pAtomic);

    m_num2dEffects += RpGeometryGetNum2dEffects(pGeom);

    AddTexDictionaryRef();
    if (GetAnimFileIndex() != -1)
        CAnimManager::AddAnimBlockRef(GetAnimFileIndex());

    if (CCustomBuildingRenderer::IsCBPCPipelineAttached(pAtomic))
    {
        CCustomBuildingRenderer::AtomicSetup(pAtomic);
    }
    else if (CCarFXRenderer::IsCCPCPipelineAttached(pAtomic))
    {
        CCarFXRenderer::SetCustomFXAtomicRenderPipelinesVMICB(pAtomic, NULL);
    }

    if (!GetIsUpgrade() && GetIsTag())
        CTagManager::SetupAtomic(pAtomic);

    SetHasBeenPreRendered(true);
}

void CAtomicModelInfo::Init()
{
    CBaseModelInfo::Init();
}

void CAtomicModelInfo::DeleteRwObject()
{
    if (m_pRwObject)
    {
        RpGeometry *pGeom = RpAtomicGetGeometry((RpAtomic *)m_pRwObject);

        m_num2dEffects -= RpGeometryGetNum2dEffects(pGeom);

        RwFrame *pFrame = RpAtomicGetFrame((RpAtomic *)m_pRwObject);
        RpAtomicDestroy((RpAtomic *)m_pRwObject);
        RwFrameDestroy(pFrame);
        m_pRwObject = NULL;

        RemoveTexDictionaryRef();
        if (GetAnimFileIndex() != -1)
            CAnimManager::RemoveAnimBlockRef(GetAnimFileIndex());
    }
}

RpAtomic *CAtomicModelInfo::GetAtomicFromDistance(float dist)
{
    if (GetLodDistance() > dist)
        return (RpAtomic *)m_pRwObject;

    return NULL;
}

RwObject *CAtomicModelInfo::CreateInstance(RwMatrix *pMatrix)
{
    if (m_pRwObject == NULL)
        return NULL;

    AddRef();

    RpAtomic *pAtomic = RpAtomicClone((RpAtomic *)m_pRwObject);
    RwFrame *pFrame = RwFrameCreate();
    *RwFrameGetMatrix(pFrame) = *pMatrix;
    RpAtomicSetFrame(pAtomic, pFrame);

    RemoveRef();

    return (RwObject *)pAtomic;
}

RwObject *CAtomicModelInfo::CreateInstance()
{
    if (m_pRwObject == NULL)
        return NULL;

    AddRef();

    RpAtomic *pAtomic = RpAtomicClone((RpAtomic *)m_pRwObject);
    RwFrame *pFrame = RwFrameCreate();
    RpAtomicSetFrame(pAtomic, pFrame);

    RemoveRef();

    return (RwObject *)pAtomic;
}

struct UpgradePrefix
{
    const char *pPrefix;
    int32 id;
};

void CAtomicModelInfo::SetupVehicleUpgradeFlags(const char *pName)
{
    static const UpgradePrefix pUpgradePrefixes[14] = {
        {"bnt_", 0},  {"bntl_", 1}, {"bntr_", 2}, {"spl_", 6},  {"wg_l_", 8},      {"wg_r_", 9},   {"fbb_", 10},
        {"bbb_", 11}, {"lgt_", 12}, {"rf_", 14},  {"nto_", 15}, {"hydralics", 16}, {"stereo", 17}, {NULL, 0},
    };
    static const UpgradePrefix pReplacementPrefixes[9] = {
        {"chss_", 1},    {"wheel_", 2},   {"exh_", 19},    {"fbmp_", 12}, {"rbmp_", 13},
        {"misc_a_", 20}, {"misc_b_", 21}, {"misc_c_", 22}, {NULL, 0},
    };

    if (GetIsUpgrade())
        return;

    m_flags &= 0xff;

    int32 i;
    for (i = 0; pUpgradePrefixes[i].pPrefix != NULL; i++)
    {
        if (!strncmp(pUpgradePrefixes[i].pPrefix, pName, strlen(pUpgradePrefixes[i].pPrefix)))
        {
            m_flags |= MI_IS_UPGRADE | (pUpgradePrefixes[i].id << MI_UPGRADE_ID_SHIFT);
            return;
        }
    }

    for (i = 0; pReplacementPrefixes[i].pPrefix != NULL; i++)
    {
        if (!strncmp(pReplacementPrefixes[i].pPrefix, pName, strlen(pReplacementPrefixes[i].pPrefix)))
        {
            m_flags |= MI_IS_UPGRADE | MI_REPLACEMENT_UPGRADE | (pReplacementPrefixes[i].id << MI_UPGRADE_ID_SHIFT);
            return;
        }
    }
}

CTimeInfo *CTimeInfo::FindOtherTimeModel(const char *pName)
{
    char otherName[24];
    char *pIdentifier;
    int32 i;
    CBaseModelInfo *pModelInfo;
    CTimeInfo *pTimeInfo = NULL;

    strcpy(otherName, pName);

    if ((pIdentifier = strstr(otherName, "_nt")) != NULL)
    {
        strcpy(pIdentifier, "_dy");
    }
    else if ((pIdentifier = strstr(otherName, "_dy")) != NULL)
    {
        strcpy(pIdentifier, "_nt");
    }
    else
    {
        return NULL;
    }

    uint32 key = CKeyGen::GetUppercaseKey(otherName);

    for (i = 0; i < 20000; i++)
    {
        pModelInfo = CModelInfo::GetModelInfo(i);
        if (pModelInfo)
        {
            pTimeInfo = pModelInfo->GetTimeInfo();
            if (pTimeInfo)
            {
                if (pModelInfo->GetHashKey() == key)
                    break;
            }
        }
    }

    if (i == 20000)
        return NULL;

    m_otherModel = i;
    return pTimeInfo;
}

void CDamageAtomicModelInfo::Init()
{
    CAtomicModelInfo::Init();
    m_pDamageAtomic = NULL;
}

void CDamageAtomicModelInfo::SetDamagedAtomic(RpAtomic *pAtomic)
{
    m_pDamageAtomic = pAtomic;

    if (CCustomBuildingRenderer::IsCBPCPipelineAttached(pAtomic))
    {
        CCustomBuildingRenderer::AtomicSetup(pAtomic);
    }
    else if (CCarFXRenderer::IsCCPCPipelineAttached(pAtomic))
    {
        CCarFXRenderer::SetCustomFXAtomicRenderPipelinesVMICB(pAtomic, NULL);
    }
}

RwObject *CDamageAtomicModelInfo::CreateInstance(RwMatrix *pMatrix)
{
    if (m_bCreateDamagedVersion)
    {
        if (m_pDamageAtomic == NULL)
            return NULL;

        RpAtomic *pAtomic = RpAtomicClone(m_pDamageAtomic);
        RwFrame *pFrame = RwFrameCreate();
        *RwFrameGetMatrix(pFrame) = *pMatrix;
        RpAtomicSetFrame(pAtomic, pFrame);
        return (RwObject *)pAtomic;
    }

    return CAtomicModelInfo::CreateInstance(pMatrix);
}

RwObject *CDamageAtomicModelInfo::CreateInstance()
{
    if (m_bCreateDamagedVersion)
    {
        if (m_pDamageAtomic == NULL)
            return NULL;

        RpAtomic *pAtomic = RpAtomicClone(m_pDamageAtomic);
        RwFrame *pFrame = RwFrameCreate();
        RpAtomicSetFrame(pAtomic, pFrame);
        return (RwObject *)pAtomic;
    }

    return CAtomicModelInfo::CreateInstance();
}

void CDamageAtomicModelInfo::DeleteRwObject()
{
    if (m_pDamageAtomic)
    {
        RwFrame *pFrame = RpAtomicGetFrame(m_pDamageAtomic);
        RpAtomicDestroy(m_pDamageAtomic);
        RwFrameDestroy(pFrame);
        m_pDamageAtomic = NULL;
    }

    CAtomicModelInfo::DeleteRwObject();
}
