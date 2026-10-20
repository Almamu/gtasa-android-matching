#pragma once

#include "../Core/Endianness.h"
#include "../Maths/Vector.h"
#include "Task.h"
#include "TaskTimer.h"

class CAnimBlendAssociation;
class CEntity;
class CEvent;
class CPed;
class CPointRoute;
class CTask;
class CVector;
class CVehicle;

class CTaskSimpleHitHead : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    CTaskSimpleHitHead();
    virtual ~CTaskSimpleHitHead();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    static void FinishAnimHitHeadCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    void StartAnim(CPed *pPed);
};

class CTaskSimpleEvasiveStep : public CTaskSimple
{
    CEntity *m_pTargetEntity;
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    virtual ~CTaskSimpleEvasiveStep();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    static void FinishAnimEvasiveStepCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTaskSimpleEvasiveStep(CEntity *);
    void StartAnim(CPed *pPed);
    void SetPlayerPadJolt() const;
};

class CTaskComplexEvasiveStep : public CTaskComplex
{
    CVector m_vMoveDir;
    CEntity *m_pTargetEntity;
public:
    CTaskComplexEvasiveStep(CEntity *, const CVector &);
    virtual ~CTaskComplexEvasiveStep();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType) const;
    float ComputeTargetHeading() const;
};

class CTaskSimpleEvasiveDive : public CTaskSimple
{
    CVehicle *m_pTargetVehicle;
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    virtual ~CTaskSimpleEvasiveDive();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    static void FinishAnimEvasiveDiveCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTaskSimpleEvasiveDive(CVehicle *);
    void StartAnim(CPed *pPed);
};

class CTaskComplexEvasiveDiveAndGetUp : public CTaskComplex
{
protected:
    CVehicle *m_pTargetVehicle;
    int m_iUnconsciousTime;
    CVector m_vDiveDir;
    bool m_bAchieveHeadingFirst;
public:
    CTaskComplexEvasiveDiveAndGetUp(CVehicle *, const int, const CVector &, bool);
    virtual ~CTaskComplexEvasiveDiveAndGetUp();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType) const;
    float ComputeTargetHeading() const;
};

class CTaskComplexHitPedWithCar : public CTaskComplex
{
public:
    static const float ms_iDownTime;
    static const float ms_fMinDamageImpulse;
    static const float ms_fMinDieImpulse;
    static const float ms_fMinPlayerDamageImpulse;
    static const float ms_fMinPlayerDieImpulse;
    static const float ms_fMinVertDamageImpulse;
private:
    CVehicle *m_pVehicle;
    float m_fImpulseMagnitude;
    int m_iPedHitSide;
    int m_iDownTime;
    CVector m_vMoveDir;
public:
    CTaskComplexHitPedWithCar(CVehicle *, const float);
    virtual ~CTaskComplexHitPedWithCar();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CVehicle *GetVehicle() const;
    static CVector ComputeEvasiveStepMoveDir(const CPed &ped, CVehicle *pVehicle);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType);
    bool HitKillsPed(CPed *pPed) const;
    bool HitHurtsPed(CPed *pPed) const;
};

class CTaskSimpleKillPedWithCar : public CTaskSimple
{
public:
    static const float ms_fDamage;
private:
    CVehicle *m_pVehicle;
    float m_fImpulseMagnitude;
public:
    virtual ~CTaskSimpleKillPedWithCar();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTaskSimpleKillPedWithCar(CVehicle *, const float);
    void SetPlayerPadJolt() const;
    void DamageCarBonnet(const CPed *pPed) const;
};

class CTaskSimpleHurtPedWithCar : public CTaskSimple
{
public:
    static const float ms_fDamage;
private:
    CVehicle *m_pVehicle;
    float m_fImpulseMagnitude;
    bool m_bWillKillPed;
public:
    virtual ~CTaskSimpleHurtPedWithCar();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    bool WillKillPed() const;
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTaskSimpleHurtPedWithCar(CVehicle *, const float);
};

class CTaskComplexWalkRoundCar : public CTaskComplex
{
public:
    static const int ms_iWalkRoundTimeRunning;
    static const int ms_iWalkRoundTimeWalking;
    static const float ms_fVehiclePosChangedThresholdSq;
    static const float ms_fVehicleDotAngleChangedThreshold;
private:
    int8 m_iMoveState;
    uint8 m_bGoingForDoor : 1;
    uint8 m_bNewVehicle : 1;
    int8 m_iDirectionGoingRoundCar : 4;
    int8 m_iForceThisDirectionRoundCar : 4;
    CVector m_vTargetPos;
    CVehicle *m_pVehicle;
    CPointRoute *m_pPointRoute;
    CTaskTimer m_timer;
    CVector m_VehiclePos;
    CVector m_VehicleForwardsVec;
    CVector m_VehicleRightVec;
    int m_iEnterCarStartTime;
public:
    CTaskComplexWalkRoundCar(const int, const CVector &, const CVehicle *, const bool, const int);
    virtual ~CTaskComplexWalkRoundCar();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    const CVehicle *GetVehicle() const;
    void SetNewVehicle(CVehicle *vehicle, const int iForceThisDirectionRoundCar);
    const bool GoingForDoor() const;
    const int GetDirectionGoingRoundCar();
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    float ComputeRoute(const CPed *pPed);
    float ComputeRouteRoundSmallCar(const CPed *pPed);
    float ComputeRouteRoundBigCar(const CPed *pPed);
    CTask *CreateRouteTask(CPed *pPed);
};

class CTaskComplexWalkRoundBuildingAttempt : public CTaskComplex
{
public:
    static const int ms_iMaxAttempts;
    static const float ms_SmallMovedEpsSqr;
    static const float ms_LargeMovedEpsSqr;
private:
    CPointRoute *m_pRoute;
    CPointRoute *m_pCrapRoute;
protected:
    CVector m_vTarget;
    CVector m_vPos;
    CVector m_vNormal;
    CEntity *m_TargetEntity;
    CVector m_OffsetVector;
    int8 m_iMoveState;
    uint8 m_bIsHeadOnCollision : 1;
    uint8 m_bRouteComplete : 1;
    uint8 m_bTrackingEntity : 1;
    uint8 m_bCrapRouteComplete : 1;
    uint8 m_bGivingUp : 1;
    uint8 m_bRouteTaskHasBeenSet : 1;
private:
    int8 m_iAttempts;
public:
    CTaskComplexWalkRoundBuildingAttempt(const int, const CVector &, const CVector &, const CVector &, const bool);
    CTaskComplexWalkRoundBuildingAttempt(const int, CEntity *, const CVector &, const CVector &, const CVector &,
                                         const bool);
    virtual ~CTaskComplexWalkRoundBuildingAttempt();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed) const;
    void ComputeRoute(const CPed &ped);
    void ComputeMoveDir(const CPed &ped, CVector &vMoveDir) const;
    void AddNormalToMoveDir(CVector &vMoveDir) const;
    void ComputeCrapRoute(const CPed &ped);
};

class CTaskComplexWalkRoundObject : public CTaskComplex
{
public:
    static const int ms_iWalkRoundTimeWalking;
    static const int ms_iWalkRoundTimeRunning;
    static const float ms_fObjectPosChangedThresholdSq;
    static const float ms_fObjectDotAngleChangedThreshold;
private:
    int m_iMoveState;
    CVector m_vTargetPos;
    CEntity *m_pObject;
    CPointRoute *m_pPointRoute;
    CTaskTimer m_timer;
    CVector m_ObjectPos;
    CVector m_ObjectForwardsVec;
    CVector m_ObjectRightVec;
public:
    CTaskComplexWalkRoundObject(const int, const CVector &, CEntity *);
    virtual ~CTaskComplexWalkRoundObject();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    const CEntity *GetObject() const { return m_pObject; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    float ComputeRoute(CPed *pPed);
    CTask *CreateRouteTask(const CPed *pPed) const;
    CTask *CreateSubTask(const int iSubTaskType, const CPed *pPed) const;
};

class CTaskComplexMoveBackAndJump : public CTaskComplex
{
public:
    CTaskComplexMoveBackAndJump();
    virtual ~CTaskComplexMoveBackAndJump();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType) const;
};

class CTaskComplexEvasiveCower : public CTaskComplex
{
    CVector m_vMoveDir;
    CEntity *m_pTargetEntity;
public:
    CTaskComplexEvasiveCower(CEntity *, const CVector &);
    virtual ~CTaskComplexEvasiveCower();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType) const;
    float ComputeTargetHeading() const;
};

class CTaskComplexDiveFromAttachedEntityAndGetUp : public CTaskComplexEvasiveDiveAndGetUp
{
public:
    CTaskComplexDiveFromAttachedEntityAndGetUp(const int);
    virtual ~CTaskComplexDiveFromAttachedEntityAndGetUp();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexWalkRoundFire : public CTaskComplex
{
public:
    static const float ms_fFireRadius;
private:
    const int m_iMoveState;
    CVector m_vFirePos;
    float m_fFireRadius;
    CVector m_vTarget;
    CVector m_vStartPos;
public:
    CTaskComplexWalkRoundFire(const int, const CVector &, const float, const CVector &);
    virtual ~CTaskComplexWalkRoundFire();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    void ComputeDetourTarget(const CPed &ped, CVector &vDetourTarget);
};

inline CVehicle *CTaskComplexHitPedWithCar::GetVehicle() const
{
    return m_pVehicle;
}

inline const CVehicle *CTaskComplexWalkRoundCar::GetVehicle() const
{
    return m_pVehicle;
}

inline const int CTaskComplexWalkRoundCar::GetDirectionGoingRoundCar()
{
    return m_iDirectionGoingRoundCar;
}
