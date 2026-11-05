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

    // geometry with night colours as well as day ones goes through the day and night pipeline
    if ((RpGeometryGetFlags(pGeom) & (rpGEOMETRYPRELIT2 | rpGEOMETRYPRELIT)) ==
            (rpGEOMETRYPRELIT2 | rpGEOMETRYPRELIT) ||
        (CCustomBuildingDNPipeline::GetExtraVertColourPtr(pGeom) && pGeom->preLitLum))
        return CCustomBuildingDNPipeline::CustomPipeAtomicSetup(pAtomic);

    return CCustomBuildingPipeline::CustomPipeAtomicSetup(pAtomic);
}

RwBool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic *pAtomic)
{
    const uint32 pipelineID = GetPipelineID(pAtomic);
    RpGeometry *pGeom = RpAtomicGetGeometry(pAtomic);

    if (pipelineID == CUSTOM_BUILDING_DN_PIPE_ID || pipelineID == CUSTOM_BUILDING_PIPE_ID)
        return TRUE;

    if ((RpGeometryGetFlags(pGeom) & (rpGEOMETRYPRELIT2 | rpGEOMETRYPRELIT)) ==
            (rpGEOMETRYPRELIT2 | rpGEOMETRYPRELIT) ||
        (CCustomBuildingDNPipeline::GetExtraVertColourPtr(pGeom) && pGeom->preLitLum))
        return TRUE;

    return FALSE;
}

void CCustomBuildingRenderer::UpdateDayNightBalanceParam()
{
    float minutes = CClock::GetMinutesSinceMidnight();
    float balance;

    // 1 is night and 0 day: night until 6:00, fading to day by 7:00, day until 20:00, fading to night by 21:00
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
