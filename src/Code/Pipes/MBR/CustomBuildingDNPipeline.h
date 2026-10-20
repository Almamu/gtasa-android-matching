// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../../Core/dma.h"

class CCustomBuildingDNPipeline
{
    static float m_fDNBalanceParam;
public:
    // inline (CustomBuildingDNPipeline.h line 60 in the DWARF); the body is from its users (CSkidmarks::Render)
    static float GetDNBalanceParam() { return m_fDNBalanceParam; }
};
