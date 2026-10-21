// Partial: declarations are added as decompiled units need them.
#pragma once

#include "fxList.h"
#include "../Audio/AEFireAudioEntity.h"
#include "../Core/dma.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"
#include "../../RWMBR/SDK/src/plcore/batypes.h"

class CEntity;
class FxPrim_c;
class FxPrtMult_c;
class FxSphere_c;
class FxSystemBP_c;

typedef struct
{
} FxName32_t;

class FxSystem_c : public ListItem_c
{
    FxSystemBP_c *m_bpPtr;
    RwMatrix *m_parentMat;
    CEntity *m_pEntity;
    RwMatrix m_offsetMat;
    int8 m_playStatus;
    int8 m_killStatus;
    bool8 m_useConstTime;
    float m_currTime;
    float m_distToCam;
    uint16 m_constTime_ui16;
    uint16 m_rateMult_ui16;
    uint16 m_timeMult_ui16;
    bool8 m_allocatedParentMat : 1;
    bool8 m_createLocal : 1;
    bool8 m_useZTest : 1;
    bool8 m_stopParticleCreation : 1;
    bool8 m_prevCulled : 1;
    bool8 m_mustCreatePrts : 1;
    float m_loopInterval;
    RwV3d m_velAdd;
    FxSphere_c *m_boundingSphere;
    FxPrim_c **m_fxPrimPtrs;
    CAEFireAudioEntity m_FireAudioEntity;
public:
    void AddParticle(RwV3d *pos, RwV3d *vel, float timeSince, FxPrtMult_c *fxMults, float zRot, float lightMult,
                     float lightMultLimit, bool8 createLocal);
};
