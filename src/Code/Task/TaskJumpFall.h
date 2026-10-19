// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Animation/AnimManagerData.h"
#include "../Animation/AnimBlendAssociation.h"
#include "Task.h"
#include "TaskTimer.h"

class CAccident;
class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlock;
class CEntity;
class CPed;
class CTaskUtilityLineUpPedWithCar;
class CVehicle;

class CTaskSimpleFall : public CTaskSimple
{
public:
    static const float ms_fFallingLoopStart;
    static const float ms_fFallingLoopEnd;
private:
    bool m_bIsFinished;
    AnimationId m_animID;
    AssocGroupId m_animGroup;
    CAnimBlendAssociation *m_pAnim;
    uint32 m_nPauseLength;
    uint32 m_nPauseCountdown;
public:
    CTaskSimpleFall(const AnimationId, const AssocGroupId, uint32);
    virtual ~CTaskSimpleFall();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    CAnimBlendAssociation *GetAnim();
    bool GetIsFinished();
    static void FinishAnimFallCB(CAnimBlendAssociation *pAnim, void *pData);
    void SetDownTime(const int nPauseLength);
private:
    bool StartAnim(CPed *pPed);
    void ProcessFall(CPed *pPed);
};

class CTaskSimpleGetUp : public CTaskSimple
{
    bool m_bHasPedGotUp;
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    CTaskSimpleGetUp();
    virtual ~CTaskSimpleGetUp();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    bool HasPedGotUp() const;
    CAnimBlendAssociation *GetAnim();
    static void FinishAnimGetUpCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    bool StartAnim(CPed *pPed);
};

class CTaskSimpleInAir : public CTaskSimple
{
public:
    static int ms_iNumStuckFallingFramesBeforeQuitting;
    static float ms_fMaxStuckVelocity;
    CVector m_vecEdge;
    float m_fEdgeHeading;
    uint8 m_nEdgeSurfaceType;
private:
    CAnimBlendAssociation *m_pAnim;
    float m_fFallVel;
    uint8 m_bIsJumping : 1;
    uint8 m_bIsFallingToDeath : 1;
    uint8 m_bTumbleWhilstFalling : 1;
    int m_iNumStuckFrames;
    CTaskTimer m_FallScreamTimer;
    CEntity *m_pClimbEnt;
public:
    virtual ~CTaskSimpleInAir();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    CEntity *HasPedFoundEdge() const;
    float GetFallVelocity();
    static void DeleteInAirAnimCB(CAnimBlendAssociation *pAnim, void *pData);
    void ApplyRollAndPitch(CPed *pPed);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    CTaskSimpleInAir(bool, bool, bool);
};

class CTaskSimpleJump : public CTaskSimple
{
public:
    static const float ms_fMinJumpSpeed;
    static const float ms_fRunJumpSpeed;
    static const float ms_fSprintJumpSpeed;
    static const float ms_fPedJumpForce;
    static const float ms_fPlayerPedJumpForce;
    CVector m_vecEdge;
    float m_fEdgeHeading;
    uint8 m_nEdgeSurfaceType;
    CEntity *m_pClimbEnt;
private:
    bool m_bIsFinished;
    bool m_bHasHitHead;
    bool m_bFacingWall;
    bool m_bHasPedJumped;
    bool m_bForceEdgeSearch;
    bool m_bUsePlayerLaunchForce;
    CAnimBlendAssociation *m_pAnim;
public:
    virtual ~CTaskSimpleJump();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    void SetUsePlayerLaunchForce(const bool b);
    virtual bool ProcessPed(CPed *pPed);
    static void FinishAnimLaunchCB(CAnimBlendAssociation *pAnim, void *pData);
    bool HasPedJumped() const;
    bool HasPedHitHead() const;
    CEntity *HasPedFoundEdge() const;
    virtual void Serialize();
    static CTask *CreateTask();
private:
    CTaskSimpleJump(const bool);
    bool StartLaunchAnim(CPed *pPed);
    void Launch(CPed *pPed);
    bool HasPedHitHead(CPed *pPed);
};

class CTaskSimpleLand : public CTaskSimple
{
    CAnimBlendAssociation *m_pAnim;
    AnimationId m_animID;
    uint8 m_bIsFinished : 1;
    uint8 m_bDontPlayAnim : 1;
    uint8 m_bFirstTime : 1;
public:
    virtual ~CTaskSimpleLand();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    static void FinishAnimLandCB(CAnimBlendAssociation *pAnim, void *pData);
    bool8 LeftFootLanded();
    bool8 RightFootLanded();
    virtual void Serialize();
    static CTask *CreateTask();
private:
    CTaskSimpleLand(const AnimationId);
};
