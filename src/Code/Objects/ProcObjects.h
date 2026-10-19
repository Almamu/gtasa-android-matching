// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Effects/fxList.h"

class CEntity;
class CPlantLocTri;

class EntityItem_c : public ListItem_c
{
public:
    CEntity *pData;
    CPlantLocTri *pLocTri;
    bool8 m_allocatedMatrix;
};

class ProcSurfaceInfo_c
{
    uint8 m_surfaceId;
    int32 m_modelIndex;
    float m_spacing;
    float m_density;
    float m_minDistSq;
    float m_minRot;
    float m_maxRot;
    float m_minScale;
    float m_maxScale;
    float m_minScaleZ;
    float m_maxScaleZ;
    float m_zOffMin;
    float m_zOffMax;
    bool8 m_alignObj;
    float m_useGrid;
    List_c m_entityList;
};

class ProcObjectMan_c
{
public:
    int32 m_numAllocatedMatrices;
private:
    int32 m_numProcSurfaceInfos;
    ProcSurfaceInfo_c m_procSurfaceInfos[128];
    EntityItem_c m_entityItems[512];
    List_c m_entityPool;
public:
    bool8 ProcessTriangleAdded(CPlantLocTri *pLocTri);
    void ProcessTriangleRemoved(CPlantLocTri *pLocTri);
};

// Defined in ProcObjects.cpp; that this header declares it is unconfirmed
extern ProcObjectMan_c g_procObjMan;
