#include "CustomBuildingRenderer.h"
#include "MBR/CustomBuildingPipeline.h"
#include "../Core/Clock.h"

// defined in PipelinePlugin.cpp
const uint32 GetPipelineID(RpAtomic *pAtomic);

CCustomBuildingRenderer::CCustomBuildingRenderer()
{
}

CCustomBuildingRenderer::~CCustomBuildingRenderer()
{
}

RwBool CCustomBuildingRenderer::Initialise()
{
    if (!CCustomBuildingPipeline::CreatePipe())
        return FALSE;

    if (!CCustomBuildingDNPipeline::CreatePipe())
        return FALSE;

    return TRUE;
}

void CCustomBuildingRenderer::Shutdown()
{
    CCustomBuildingPipeline::DestroyPipe();
    CCustomBuildingDNPipeline::DestroyPipe();
}

RwBool CCustomBuildingRenderer::PluginAttach()
{
    if (!CCustomBuildingDNPipeline::ExtraVertColourPluginAttach())
        return FALSE;

    return TRUE;
}

RpAtomic *CCustomBuildingRenderer::AtomicSetup(RpAtomic *pAtomic)
{
    RpGeometry *pGeom = RpAtomicGetGeometry(pAtomic);

    if ((RpGeometryGetFlags(pGeom) & 0x208) == 0x208 ||
        (CCustomBuildingDNPipeline::GetExtraVertColourPtr(pGeom) && pGeom->preLitLum))
        return CCustomBuildingDNPipeline::CustomPipeAtomicSetup(pAtomic);

    return CCustomBuildingPipeline::CustomPipeAtomicSetup(pAtomic);
}

RwBool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic *pAtomic)
{
    const uint32 pipelineID = GetPipelineID(pAtomic);
    RpGeometry *pGeom = RpAtomicGetGeometry(pAtomic);

    if (pipelineID == 0x53F20098 || pipelineID == 0x53F2009C)
        return TRUE;

    if ((RpGeometryGetFlags(pGeom) & 0x208) == 0x208 ||
        (CCustomBuildingDNPipeline::GetExtraVertColourPtr(pGeom) && pGeom->preLitLum))
        return TRUE;

    return FALSE;
}

void CCustomBuildingRenderer::UpdateDayNightBalanceParam()
{
    float minutes = CClock::GetMinutesSinceMidnight();
    float balance;

    if (minutes < 360.0f)
        balance = 1.0f;
    else if (minutes < 420.0f)
        balance = (420.0f - minutes) / 60.0f;
    else if (minutes < 1200.0f)
        balance = 0.0f;
    else if (minutes < 1260.0f)
        balance = 1.0f - (1260.0f - minutes) / 60.0f;
    else
        balance = 1.0f;

    SetDayNightBalanceParam(balance);
}

void CCustomBuildingRenderer::Update()
{
    UpdateDayNightBalanceParam();
}
