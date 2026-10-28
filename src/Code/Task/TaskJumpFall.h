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
class CColModel;
class CPtrList;
class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlock;
class CEntity;
class CPed;
class CTaskUtilityLineUpPedWithCar;
class CVehicle;
class CEvent;
class CPlayerPed;
class CTask;
class FxSystem_c;
struct RpClump;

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

class CTaskSimpleJetPack : public CTaskSimple
{
    bool8 m_bIsFinished;
    bool8 m_bAddedIdleAnim;
    bool8 m_bAnimsReferenced;
    bool8 m_bAttackButtonPressed;
    bool8 m_bSwitchedWeapons;
    int8 m_nThrustStop;
    int8 m_nThrustFwd;
    float m_fThrustStrafe;
    float m_fThrustAngle;
    float m_fLegSwingFwd;
    float m_fLegSwingSide;
    float m_fLegTwist;
    float m_fLegSwingFwdSpeed;
    float m_fLegSwingSideSpeed;
    float m_fLegTwistSpeed;
    CVector m_vecOldSpeed;
    float m_fOldHeading;
    RpClump *m_pJetPackClump;
    CAnimBlendAssociation *m_pAnim;
    CVector m_vecTargetPos;
    float m_fCruiseHeight;
    int32 m_nHoverTime;
    uint32 m_nStartHover;
    CEntity *m_pTargetEnt;
    FxSystem_c *m_pFxSysL;
    FxSystem_c *m_pFxSysR;
    float m_fxKeyTime;
    static float THRUST_NOMINAL;
    static float THRUST_FULL;
    static float THRUST_STRAFE;
    static float THRUST_STOP;
    static float THRUST_MAX_ANGLE;
    static float THRUST_MOVE_DAMPING;
    static float JETPACK_TURN_RATE;
    static float JETPACK_ANGLE_RATE;
    static float LEG_SWING_MAX_ANGLE;
    static float LEG_SWING_DELTA_V_MULT;
    static float LEG_SWING_GRAVITY_MULT;
    static float LEG_SWING_DAMP_FRAC;
public:
    CTaskSimpleJetPack(const CVector *, float, int32, CEntity *);
    virtual ~CTaskSimpleJetPack();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    static void DeleteAnimJetPackCB(CAnimBlendAssociation *, void *);
    void ApplyRollAndPitch(CPed *pPed);
    void RenderJetPack(CPed *pPed);
    int8 GetThrust();
    void DropJetPack(CPed *pPed);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    void ProcessControlInput(CPlayerPed *pPlayerPed);
    void ProcessControlAI(CPed *pPed);
    bool ProcessAnims(CPed *pPed);
    void ProcessThrust(CPed *pPed);
    void DoJetPackEffect(CPed *pPed);
    void StopJetPackEffect();
};

class CTaskComplexFallAndGetUp : public CTaskComplex
{
    AnimationId m_animID;
    AssocGroupId m_animGroup;
    int m_iDownTime;
public:
    CTaskComplexFallAndGetUp(const AnimationId, const AssocGroupId, const int);
    CTaskComplexFallAndGetUp(const int, const int);
    virtual ~CTaskComplexFallAndGetUp();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetDownTime(const int iDownTime);
    bool IsFalling() const;
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType);
};

class CTaskComplexGetUpAndStandStill : public CTaskComplex
{
public:
    CTaskComplexGetUpAndStandStill();
    virtual ~CTaskComplexGetUpAndStandStill();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType);
};

class CTaskComplexJump : public CTaskComplex
{
    int32 m_nForceClimb;
    bool m_bUsePlayerLaunchForce;
public:
    CTaskComplexJump(int32);
    virtual ~CTaskComplexJump();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetUsePlayerLaunchForce(const bool b) { m_bUsePlayerLaunchForce = b; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
};

class CTaskComplexClimb : public CTaskComplexJump
{
public:
    CTaskComplexClimb()
        : CTaskComplexJump(1)
    {
    }
    virtual ~CTaskComplexClimb();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleClimb : public CTaskSimple
{
public:
    static float ms_fMinForStretchGrab;
private:
    bool m_bIsFinished;
    bool m_bChangeAnimation;
    bool m_bChangePosition;
    bool m_bForceClimb;
    bool m_bInvalidClimb;
    int8 m_nHeightForAnim;
    int8 m_nHeightForPos;
    uint8 m_nSurfaceType;
    int8 m_nFallAfterVault;
    float m_fHandholdHeading;
    CVector m_vecHandholdPos;
    CEntity *m_pClimbEnt;
    int16 m_nGetToPosCounter;
    CAnimBlendAssociation *m_pAnim;
    static float ms_fHangingOffsetHorz;
    static float ms_fHangingOffsetVert;
    static float ms_fAtEdgeOffsetHorz;
    static float ms_fAtEdgeOffsetVert;
    static float ms_fStandUpOffsetHorz;
    static float ms_fStandUpOffsetVert;
    static float ms_fVaultOffsetHorz;
    static float ms_fVaultOffsetVert;
    static CColModel ms_ClimbColModel;
    static CColModel ms_StandupColModel;
    static CColModel ms_VaultColModel;
    static CColModel ms_FindEdgeColModel;
public:
    CTaskSimpleClimb(CEntity *, const CVector &, float, uint8, int8, const bool);
    virtual ~CTaskSimpleClimb();  // vtable 0
    static void Shutdown();
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    static void DeleteAnimClimbCB(CAnimBlendAssociation *pAnim, void *pData);
    void GetCameraTargetPos(CPed *pPed, CVector &vecTarget);
    void GetCameraStickModifier(CPed *pPed, float &fAlpha, float &fBeta, float &fStickAlpha, float &fStickBeta);
    bool GetSkipLegCollision();
    static CEntity *TestForClimb(CPed *pPed, CVector &vecTargetPos, float &fGrabHeading, uint8 &nSurfaceType,
                                 bool bLaunch);
    bool TestForVault(CPed *pPed, CVector &vecHoldPos, float fHoldHeading);
    bool TestForStandUp(CPed *pPed, CVector &vecHoldPos, float fHoldHeading);
    bool WasInvalidClimb();
    static CEntity *ScanToGrab(CPed *pPed, CVector &vecTargetPos, float &fGrabHeading, uint8 &nSurfaceType,
                               bool bLaunch, bool bTestStandup, bool bTestDropOtherSide, CVector *pAbsPos);
    static CEntity *ScanToGrabSectorList(CPtrList &list, CPed *pPed, CVector &vecTargetPos, float &fGrabHeading,
                                         uint8 &nSurfaceType, bool bLaunch, bool bTestStandup, bool bTestDropOtherSide);
    static bool CreateColModel();
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    void StartAnim(CPed *pPed);
    void StartSpeech(CPed *pPed) const;
};
