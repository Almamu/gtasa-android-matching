// Partial: declarations are added as decompiled units need them.
#pragma once

#include "dma.h"
#include "../../OSWrapper/arch64define.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"

class CBaseModelInfo;
class CEntity;
class CVector;

extern float FadeDistMult;

inline float GetFadeDistMult()
{
    return FadeDistMult;
}

class CRenderer
{
public:
    static float ms_fFarClipPlane;
protected:
    static float ms_lodDistScale;
    static float ms_lowLodDistScale;
public:
    static bool m_loadingPriority;
    static void RenderOneNonRoad(CEntity *pEntity);
    static void SetIsLoadingPriority(bool pri);
    static void RequestObjectsInDirection(const CVector &posn, float heading, int32 flags);
    static int32 GetObjectsInFrustum(CEntity **pEntityList, float farPlane, RwMatrix *pMatrix);
    static void SetLodDistanceScale(float scale) { ms_lodDistScale = scale; }
    static float GetLodDistanceScale() { return ms_lodDistScale; }
    static float GetLowLodDistanceScale() { return ms_lowLodDistScale; }
};

inline void CRenderer::SetIsLoadingPriority(bool pri)
{
    m_loadingPriority = pri;
}
