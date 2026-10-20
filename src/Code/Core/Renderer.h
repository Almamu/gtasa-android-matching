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
    static void RenderOneNonRoad(CEntity *pEntity);
    static void SetLodDistanceScale(float scale) { ms_lodDistScale = scale; }
    static float GetLodDistanceScale() { return ms_lodDistScale; }
    static float GetLowLodDistanceScale() { return ms_lowLodDistScale; }
};
