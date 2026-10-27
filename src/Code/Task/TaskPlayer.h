// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Animation/AnimManagerData.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "Task.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"

class CEntity;
class CEvent;
class CPed;
class CPlayerPed;
class CTask;
class CVector;
class FxSystem_c;

class CTaskSimpleSwim : public CTaskSimple
{
public:
    bool m_bAddedIdleAnim;
    bool m_bAnimsReferenced;
    int16 m_nSwimState;
    AnimationId m_nSwimAnim;
    float m_fControlSpeed;
    CVector m_vecTargetPos;
    CPed *m_pTargetPed;
    float m_fDiveAngle;
    float m_fRollAngle;
    float m_fPitchTorso;
    float m_fRollTorso;
    float m_fDiveSurfaceSpeed;
    int m_nLastParticleTime;
    CEntity *m_pClimbEnt;
    CVector m_vecEdge;
    float m_fEdgeHeading;
    uint8 m_nEdgeSurfaceType;
    float fDistanceOffset;
    static float SWIM_BREAST_FORCE;
    static float SWIM_CRAWL_FORCE;
    static float SWIM_STOP_TIME;
    static float SWIM_DIVE_UNDER_ANGLE;
    static float SWIM_CRAWL_THRESHOLD;
    static float SWIM_CRAWL_TAPADD;
    static float SWIM_CRAWL_HOLDSUB;
    static float SWIM_CRAWL_RELEASESUB;
    static float SWIM_UWATER_THRESHOLD;
    static float SWIM_UWATER_TAPADD;
    static float SWIM_UWATER_HOLDSUB;
    static float SWIM_UWATER_RELEASESUB;
private:
    float m_fStopTimer;
    uint32 m_nSwimTimer;
    FxSystem_c *m_pFxSys;
    bool8 m_playedDiveSplash;
public:
    CTaskSimpleSwim(const CVector *, CPed *);
    virtual ~CTaskSimpleSwim();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    float GetStopTimer() const;
    void SetStopTimer(float fTime);
    float AddToStopTimer(float fTime);
    void SetTargetPos(CVector &vecTarget) { m_vecTargetPos = vecTarget; }
    void SetSwimSpeed(float fSpeed) { m_fControlSpeed = fSpeed; }
    void SetPlayerSwimToTarget(CVector &vecTarget, uint32 nTime)
    {
        m_vecTargetPos = vecTarget;
        m_nSwimTimer = nTime;
    }
    void ApplyRollAndPitch(CPed *pPed);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    void ProcessControlInput(CPlayerPed *pPlayerPed);
    void ProcessControlAI(CPed *pPed);
    void ProcessSwimAnims(CPed *pPed);
    void ProcessSwimmingResistance(CPed *pPed);
    void ProcessEffects(CPed *pPed);
    void CreateFxSystem(CPed *pPed, RwMatrix *pMat);
    void DestroyFxSystem();
};
