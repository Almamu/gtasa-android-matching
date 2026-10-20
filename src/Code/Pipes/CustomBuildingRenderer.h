// Partial: declarations are added as decompiled units need them.
#pragma once

#include "MBR/CustomBuildingDNPipeline.h"

class CCustomBuildingRenderer
{
public:
    // inline (CustomBuildingRenderer.h line 54 in the DWARF); the body is from its users (CSkidmarks::Render)
    static float GetDayNightBalanceParam() { return CCustomBuildingDNPipeline::GetDNBalanceParam(); }
};

// inline (line 93 in the DWARF)
inline float cbrGetDayNightBalanceParam()
{
    return CCustomBuildingRenderer::GetDayNightBalanceParam();
}
