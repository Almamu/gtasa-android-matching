#pragma once

#include "../../Core/Endianness.h"
#include "../../Core/dma.h"
#include "../../../RWMBR/SDK/src/plcore/bacolor.h"

struct CPlantSurfPropPlantData
{
    uint16 m_nModelID;
    uint16 m_nTextureID;
    RwRGBA m_rgbaColor;
    uint8 m_nIntensity;
    uint8 m_nIntensityVar;
    float m_fScaleXY;
    float m_fScaleZ;
    float m_fScaleVarXY;
    float m_fScaleVarZ;
    float m_fDensity;
    float m_fWindBendScale;
    float m_fWindBendVar;
};

struct CPlantSurfProp
{
    uint16 m_nPlantSlotID;
    CPlantSurfPropPlantData m_PlantData[3];
};

class CPlantSurfPropMgr
{
    static CPlantSurfProp *m_SurfPropPtrTab[178];
    static CPlantSurfProp m_SurfPropTab[];
    static uint32 m_countSurfPropsAllocated;
public:
    CPlantSurfPropMgr();
    ~CPlantSurfPropMgr();
    static bool8 Initialise();
    static void Shutdown();
    static CPlantSurfProp *GetSurfProperties(uint16 nSurfaceType);
    static CPlantSurfProp *AllocSurfProperties(uint16 nSurfaceType, bool8 restartAlloc);
private:
    static bool8 LoadPlantsDat(const char *pFilename);
};
