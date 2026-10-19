#include "PlantSurfPropMgr.h"

CPlantSurfProp *CPlantSurfPropMgr::m_SurfPropPtrTab[178];
CPlantSurfProp CPlantSurfPropMgr::m_SurfPropTab[57] = {};
uint32 CPlantSurfPropMgr::m_countSurfPropsAllocated;

CPlantSurfPropMgr::CPlantSurfPropMgr()
{
}

CPlantSurfPropMgr::~CPlantSurfPropMgr()
{
}

void CPlantSurfPropMgr::Shutdown()
{
}

CPlantSurfProp *CPlantSurfPropMgr::GetSurfProperties(uint16 nSurfaceType)
{
    if (nSurfaceType < 178)
        return m_SurfPropPtrTab[nSurfaceType];

    return NULL;
}
