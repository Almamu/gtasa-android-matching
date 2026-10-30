#pragma once

#include "../Control/pathfind.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "Task.h"
#include "TaskAnims.h"
#include "TaskTimer.h"

class CColSphere;
class CEntity;
class CEntryExit;
class CEvent;
class CNodeAddress;
class CNodeRoute;
class CObject;
class CPatrolRoute;
class CPed;
class CPedAttractor;
class CPointRoute;
class CTask;
class CTaskComplexWander;
class CTaskSimpleGoToPoint;
class CVector;
class CVehicle;

class CTaskSimpleGoTo : public CTaskSimple
{
    // CEventPotentialWalkIntoVehicle::AffectsPed reads m_vTarget without an inline getter (guessed)
    friend class CEventPotentialWalkIntoVehicle;
public:
    static const float ms_fTargetRadius;
protected:
    int m_iMoveState;
    CVector m_vTarget;
    float m_fTargetRadius;
    uint8 m_TargetSideFlags : 4;
    uint8 m_bDoingIK : 1;
    uint8 m_bNewTarget : 1;
public:
    CTaskSimpleGoTo(const int, const CVector &, const float);
    virtual ~CTaskSimpleGoTo();  // vtable 0
    void SetTarget(const CVector &vTarget, const float fTargetRadius, const bool bForce)
    {
        if (bForce || m_vTarget != vTarget || m_fTargetRadius != fTargetRadius)
        {
            m_vTarget = vTarget;
            m_fTargetRadius = fTargetRadius;
            m_TargetSideFlags = 0;
            m_bNewTarget = true;
        }
    }
    void SetTargetRadius(float r) { m_fTargetRadius = r; }
    void SetMoveState(const int iMoveState) { m_iMoveState = iMoveState; }
    const CVector &GetTarget() const { return m_vTarget; }
    float GetTargetRadius() const { return m_fTargetRadius; }
    int GetMoveState() const { return m_iMoveState; }
    uint8 GetTargetSideFlags();
    void SetTargetSideFlags(uint8 sf);
protected:
    bool HasCircledTarget(CPed *pPed);
    void SetUpIK(CPed *pPed);
    void QuitIK(CPed *pPed);
};

class CTaskSimpleGoToPoint : public CTaskSimpleGoTo
{
    uint8 m_bSlowSmoothlyApproachTarget : 1;
    uint8 m_bAborting : 1;
    uint8 m_bSuccessful : 1;
    uint8 m_bMustOverShootTarget : 1;
    uint8 m_bDontCompleteThisFrame : 1;
    CVector m_vLastPedPos;
public:
    CTaskSimpleGoToPoint(const int, const CVector &, const float, const bool, const bool);
    virtual ~CTaskSimpleGoToPoint();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    bool WasTaskSuccessful() { return m_bSuccessful; }
    void SetMustOverShootTarget(const bool);
    bool GetMustOverShootTarget();
    void SetDontCompleteThisFrame();
};

class CTaskSimpleAchieveHeading : public CTaskSimple
{
public:
    static const float ms_fHeadingChangeRateFrac;
    static const float ms_fHeadingTolerance;
private:
    float m_fDesiredHeading;
    float m_fHeadingChangeRateFrac;
    float m_fHeadingTolerance;
    uint8 m_bDoingIK : 1;
public:
    CTaskSimpleAchieveHeading(const float, const float, const float);
    virtual ~CTaskSimpleAchieveHeading();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    void SetHeading(const float fDesiredHeading, const float fHeadingChangeRateFrac, const float fHeadingTolerance,
                    const bool bForce);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    void SetUpIK(CPed *pPed);
    void QuitIK(CPed *pPed);
};

class CTaskComplexGoToPointAiming : public CTaskComplex
{
public:
    static const float ms_fTargetRadius;
    static const float ms_fSlowDownDistance;
protected:
    int m_iMoveState;
    CEntity *m_pAimEntity;
    CVector m_vecAimPos;
    CVector m_vecMovePos;
    float m_fMoveTargetRadius;
    float m_fSlowDownDistance;
    uint8 m_bNewTarget : 1;
public:
    CTaskComplexGoToPointAiming(const int, const CVector &, CEntity *, CVector, const float, const float);
    virtual ~CTaskComplexGoToPointAiming();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetTarget(const CVector &vTarget, const float fTargetRadius, const float fSlowDownDistance, const bool bForce);
    void SetMoveState(const int);
    int GetMoveState() const;
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType) const;
};

class CTaskComplexGoToPointShooting : public CTaskComplexGoToPointAiming
{
public:
    CTaskComplexGoToPointShooting(const int, const CVector &, CEntity *, CVector, const float, const float);
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexGoToPointAndStandStill : public CTaskComplex
{
public:
    static const float ms_fTargetRadius;
    static const float ms_fSlowDownDistance;
protected:
    int m_iMoveState;
    CVector m_vTarget;
    float m_fTargetRadius;
    float m_fSlowDownDistance;
    uint8 m_bMustOverShootTarget : 1;
    uint8 m_bStopExactly : 1;
    uint8 m_bNewTarget : 1;
    uint8 m_bTrackingEntity : 1;
    uint8 m_bWasSuccessful : 1;
public:
    CTaskComplexGoToPointAndStandStill(const int, const CVector &, const float, const float, const bool, const bool);
    virtual ~CTaskComplexGoToPointAndStandStill();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetTarget(const CVector &vTarget, const float fTargetRadius = ms_fTargetRadius,
                   const float fSlowDownDistance = ms_fSlowDownDistance, const bool bForce = false)
    {
        if (bForce || m_vTarget != vTarget || m_fSlowDownDistance != fSlowDownDistance)
        {
            m_vTarget = vTarget;
            m_fTargetRadius = fTargetRadius;
            m_fSlowDownDistance = fSlowDownDistance;
            m_bNewTarget = true;
        }
    }
    const CVector &GetTarget() const { return m_vTarget; }
    void SetMoveState(const int iMoveState);
    int GetMoveState() const;
    void SetMustOverShootTarget(const bool);
    bool GetMustOverShootTarget();
    void SetTrackingEntity(bool b);
    void SelectMoveState(CTaskSimpleGoToPoint *pGoToPoint, CPed *pPed, float fRunDistance, float fSprintDistance) const;
    bool WasTaskSuccessful();
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
protected:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed) const;
};

class CTaskComplexGoToPointAndStandStillTimed : public CTaskComplexGoToPointAndStandStill
{
public:
    static const int ms_iTime;
private:
    int m_iTime;
    CTaskTimer m_timer;
public:
    CTaskComplexGoToPointAndStandStillTimed(const int, const CVector &, const float, const float, const int);
    virtual ~CTaskComplexGoToPointAndStandStillTimed();  // vtable 0
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *Clone() const;  // vtable 2
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void StopTimer(const CEvent *pEvent);  // vtable 6
};

class CTaskComplexGoToPointUntilCollisionAndStandStill : public CTaskComplexGoToPointAndStandStill
{
public:
    CTaskComplexGoToPointUntilCollisionAndStandStill(const int, const CVector &, const float, const float);
    virtual ~CTaskComplexGoToPointUntilCollisionAndStandStill();  // vtable 0
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *Clone() const;  // vtable 2
};

class CTaskComplexGoToPointAndStandStillAndAchieveHeading : public CTaskComplex
{
    int m_iMoveState;
    CVector m_vTarget;
    float m_fTargetRadius;
    float m_fDesiredHeading;
    float m_fHeadingChangeRateFrac;
    float m_fHeadingTolerance;
    uint8 m_bNewTarget : 1;
public:
    CTaskComplexGoToPointAndStandStillAndAchieveHeading(const int, const CVector &, const float, const float,
                                                        const float, const float);
    virtual ~CTaskComplexGoToPointAndStandStillAndAchieveHeading();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetTargetAndHeading(const CVector &vTarget, const float fTargetRadius, const float fDesiredHeading,
                             const float fHeadingChangeRateFrac, const float fHeadingTolerance, const bool bForce);
    void SetMoveState(const int);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType);
};

class CTaskComplexFollowPointRoute : public CTaskComplex
{
public:
    static const float ms_fTargetRadius;
    static const float ms_fSlowDownDistance;
    static CPointRoute ms_pointRoute;
private:
    int m_iMode;
    int m_iRouteTraversals;
    int m_iMoveState;
    float m_fTargetRadius;
    float m_fSlowDownDistance;
    CPointRoute *m_pRoute;
    int m_iProgress;
    uint32 m_bMustOvershootTarget : 1;
    uint32 m_bNewRoute : 1;
    uint32 m_bStandStillAfterMove : 1;
    uint32 m_bUseBlending : 1;
    uint32 m_bWillSlowDown : 1;
    uint32 m_bSlowingDown : 1;
    uint32 m_bSpeedingUp : 1;
    float m_SpeedDecreaseDistance;
    float m_SpeedIncreaseDistance;
    float m_SpeedDecreaseAmt;
    float m_SpeedIncreaseAmt;
public:
    CTaskComplexFollowPointRoute(const int, const CPointRoute &, const int, const float, const float, const bool,
                                 const bool, const bool);
    virtual ~CTaskComplexFollowPointRoute();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetRoute(const CPointRoute &route, const float fTargetRadius, const float fSlowDownDistance,
                  const bool bForce);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    int GetSubTaskType();
    CTask *CreateSubTask(const int iTaskType, CPed *pPed);
    int CalcGoToTaskType(CPed *pPed, int iSubTaskType);
    float CalcBlendRatio(CPed *ped, bool slowing);
    CVector GetLastWaypoint(CPed *ped);
    CVector GetNextWaypoint(CPed *ped);
};

class CTaskComplexFollowNodeRoute : public CTaskComplex
{
public:
    static const float ms_fTargetRadius;
    static const float ms_fSlowDownDistance;
    static const float ms_fFollowNodeThresholdHeightChange;
    static const int ms_iDefaultTime;
protected:
    CVector m_vTarget;
    int m_iMoveState;
    float m_fTargetRadius;
    float m_fSlowDownDistance;
    float m_fFollowNodeThresholdHeightChange;
    CNodeAddress m_startNode;
    CNodeRoute *m_pNodeRoute;
    CPointRoute *m_pPointRoute;
    CNodeAddress m_CurrentNode;
    int m_iProgress;
    int m_iTime;
    CTaskTimer m_timer;
    uint32 m_bKeepNodesHeadingAwayFromTarget : 1;
    uint32 m_bLastRoutePointIsTarget : 1;
    uint32 m_bNewTarget : 1;
    uint32 m_bUseBlending : 1;
    uint32 m_bWillSlowDown : 1;
    uint32 m_bSlowingDown : 1;
    uint32 m_bSpeedingUp : 1;
    float m_SpeedDecreaseDistance;
    float m_SpeedIncreaseDistance;
    float m_SpeedDecreaseAmt;
    float m_SpeedIncreaseAmt;
public:
    CTaskComplexFollowNodeRoute(const int, const CVector &, const float, const float, const float, const bool,
                                const int, const bool);
    virtual ~CTaskComplexFollowNodeRoute();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void StopTimer(const CEvent *pEvent);  // vtable 6
    int GetProgress();
    int GetRouteSize();
    void SetTarget(const CPed *pPed, const CVector &vTarget, const float fTargetRadius, const float fSlowDownDistance,
                   const float fFollowNodeThresholdHeightChange, const bool bForce);
    void SetStartNode(const CNodeAddress &startNode) { m_startNode = startNode; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
protected:
    int CalcGoToTaskType(CPed *pPed, int iSubTaskType);
    float CalcBlendRatio(CPed *ped, bool slowing);
    CVector GetLastWaypoint(CPed *ped);
    CVector GetNextWaypoint(CPed *ped);
    void ComputePathNodes(const CPed *pPed);
    void ComputeRoute();
    bool CanGoStraightThere(const CPed &ped, const CVector &vStart, const CVector &vTarget,
                            const float fFollowNodeThresholdDistance) const;
    static int GetSubTaskType(const int iProgress, const bool bLastRoutePointIsTarget, const CPointRoute &route);
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed) const;
};

class CTaskComplexWander : public CTaskComplex
{
public:
    static const float ms_fTargetRadius;
    static const int ms_iTrafficLightWaitTime;
    static const int ms_iCrossRoadLookTime;
    static const float ms_fBlockedNodeDistance;
protected:
    int m_iMoveState;
    UINT8 m_iDir;
    float m_targetRadius;
    CNodeAddress m_LastNode;
    CNodeAddress m_NextNode;
    int m_lastUpdateDirFrameCount;
    uint8 m_bWanderSensibly : 1;
private:
    uint8 m_bNewDir : 1;
    uint8 m_bNewNodes : 1;
    uint8 m_bAllNodesBlocked : 1;
public:
    static CTaskComplexWander *GetWanderTaskByPedType(const CPed &ped);
    static CTaskComplexWander *GetWanderTaskByPedType(const int pedType);
    CTaskComplexWander(const int, const UINT8, const bool, float);
    virtual ~CTaskComplexWander();  // vtable 0
    virtual CTask *Clone() const = 0;  // vtable 2
    virtual int GetWanderType() const = 0;  // vtable 13
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetDir(const int iDir);
    void ContinueFrom(const CTaskComplexWander &taskWander);
    virtual void ScanForStuff(CPed *) = 0;  // vtable 14
    void SetMoveState(const int iMoveState) { m_iMoveState = iMoveState; }
protected:
    virtual void UpdateDir(const CPed *pPed);  // vtable 15
    virtual void UpdatePathNodes(const CPed *pPed, const uint8 iDir, CNodeAddress &lastNode, CNodeAddress &nextNode,
                                 uint8 &iNewDir);  // vtable 16
    void ComputeTargetPos(const CPed *pPed, CVector &vTargetPos, const CNodeAddress &nextNode) const;
private:
    bool ValidNodes() const;
    float ComputeTargetHeading(const CPed *pPed) const;
    void ScanForBlockedNodes(CPed *pPed);
    bool ScanForBlockedNode(CPed *pPed, const CNodeAddress &nextNode) const;
    bool ScanForBlockedNode(const CVector &vTarget, const CEntity *pBlockEntity) const;
    CTask *CreateSubTask(const CPed *pPed, const int iSubTaskType);
};

class CTaskComplexAvoidOtherPedWhileWandering : public CTaskComplex
{
public:
    static const float ms_fPedAvoidRadius;
    static const int ms_iPeriod;
private:
    CPed *m_pOtherPed;
    CVector m_vStartPoint;
    CVector m_vTarget;
    CVector m_vDetourTarget;
    CVector m_vNewTarget;
    CTaskTimer m_Timer;
    CTaskTimer m_DontQuitYetTimer;
    int m_iMoveState;
    uint8 m_bDoingIK : 1;
    uint8 m_bWantsToQuit : 1;
    uint8 m_bMovingTarget : 1;
public:
    CTaskComplexAvoidOtherPedWhileWandering(CPed *, const CVector &, const int);
    virtual ~CTaskComplexAvoidOtherPedWhileWandering();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CPed *GetOtherPed() const { return m_pOtherPed; }
    void SetMovingTarget() { m_bMovingTarget = true; }
    void SetQuitFlag() { m_bWantsToQuit = true; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    void ComputeAvoidSphere(const CPed &ped, CColSphere &sphere);
    bool ComputeDetourTarget(const CPed &ped);
    bool ComputeDetourTarget(const CPed &ped, CColSphere &sphere);
    bool NearbyPedsInSphere(const CPed &ped, const CColSphere &sphere, CPed **nearbyPeds, CPed **accountedPeds);
    void ComputeSphere(CColSphere &sphere, CPed **accountedPeds);
    void SetUpIK(CPed *pPed);
    void QuitIK(CPed *pPed);
};

class CTaskComplexAvoidEntity : public CTaskComplex
{
public:
    static const float ms_fEntityAvoidRadius;
    static const int ms_iPeriod;
private:
    CEntity *m_pEntity;
    int m_iMoveState;
    CVector m_vStartPoint;
    CVector m_vTarget;
    CVector m_vDetourTarget;
    CVector m_vNewTarget;
    CTaskTimer m_Timer;
    uint8 m_bDoingIK : 1;
public:
    CTaskComplexAvoidEntity(const int, CEntity *, const CVector &);
    virtual ~CTaskComplexAvoidEntity();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CEntity *GetEntity() const { return m_pEntity; }
private:
    void ComputeAvoidSphere(const CPed &ped, CColSphere &sphere);
    bool ComputeDetourTarget(const CPed &ped);
    bool ComputeDetourTarget(const CPed &ped, const CColSphere &sphere);
    bool NearbyEntitiesInSphere(const CPed &ped, const CColSphere &sphere, CEntity **nearbyEntities,
                                CEntity **accountedEntities);
    void ComputeSphere(CColSphere &sphere, CEntity **accountedEntities);
    void SetUpIK(CPed *pPed);
    void QuitIK(CPed *pPed);
};

class CTaskComplexWanderStandard : public CTaskComplexWander
{
public:
    static const int ms_iScanPeriod;
    static const float ms_fChatRange;
    static const float ms_fSexyVehicleRange;
    static const int ms_iScanFreeTime;
private:
    CTaskTimer m_timer;
    int m_iMinNextScanTime;
public:
    CTaskComplexWanderStandard(const int iMoveState, const UINT8 iDir, const bool bWanderSensibly = true)
        : CTaskComplexWander(iMoveState, iDir, bWanderSensibly, ms_fTargetRadius),
          m_iMinNextScanTime(0)
    {
    }
    virtual ~CTaskComplexWanderStandard();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetWanderType() const;  // vtable 13
    virtual void ScanForStuff(CPed *pPed);  // vtable 14
    void SetNextScanTime(int32 time);
private:
    void ScanForEffects(CPed *pPed);
    bool LookForChatPartners(CPed *pPed);
    bool LookForSexyCars(CPed *pPed);
    bool LookForGangMembers(CPed *pPed);
    bool WillChat(const CPed &ped, const CPed &otherPed) const;
    void SetNextMinScanTime(CPed *pPed);
};

class CTaskComplexWanderCop : public CTaskComplexWander
{
public:
    static const int ms_iScanPeriod;
    static const float ms_fCriminalRange;
    static const float ms_fHasslePedRange;
    static const float ms_fCrimeDetectionRange;
    static const int ms_iCriminalScanFreeTime;
    static const int ms_iHasslePedFreeTime;
protected:
    CTask *m_pTaskToPerform;
private:
    CTaskTimer m_timer;
    int m_iMinNextCriminalScanTime;
    int m_iMinNextCrimeScanTime;
    CPed *m_pLastPed;
    CTaskTimer m_pursuitWaitTimer;
public:
    CTaskComplexWanderCop(const int iMoveState, const UINT8 iDir)
        : CTaskComplexWander(iMoveState, iDir, true, ms_fTargetRadius),
          m_pTaskToPerform(NULL),
          m_iMinNextCriminalScanTime(0),
          m_iMinNextCrimeScanTime(0),
          m_pLastPed(NULL)
    {
    }
    // inline: setpieces.o has a weak copy (its D2)
    virtual ~CTaskComplexWanderCop()
    {
        if (m_pTaskToPerform)
            delete m_pTaskToPerform;
    }  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual int GetWanderType() const { return 1; }  // vtable 13
    virtual void ScanForStuff(CPed *pPed);  // vtable 14
private:
    void LookForCarAlarms(CPed *pPed);
    void LookForStolenCopCars(CPed *pPed);
    bool LookForCriminals(CPed *pPed);
    bool ShouldPursuePlayer(CPed *pPed) const;
};

class CTaskComplexWanderCriminal : public CTaskComplexWander
{
public:
    static const int ms_iScanPeriod;
    static const int ms_iStealCarScanFreeTime;
private:
    CTaskTimer m_timer;
    int m_iMinNextStealCarScanTime;
public:
    CTaskComplexWanderCriminal(const int iMoveState, const UINT8 iDir, const bool bWanderSensibly = true)
        : CTaskComplexWander(iMoveState, iDir, bWanderSensibly, ms_fTargetRadius),
          m_iMinNextStealCarScanTime(0)
    {
    }
    virtual ~CTaskComplexWanderCriminal();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetWanderType() const;  // vtable 13
    virtual void ScanForStuff(CPed *pPed);  // vtable 14
private:
    void LookForCarsToSteal(CPed *pPed);
};

class CTaskComplexWanderMedic : public CTaskComplexWander
{
public:
    CTaskComplexWanderMedic(const int, const UINT8, const bool);
    virtual ~CTaskComplexWanderMedic();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetWanderType() const;  // vtable 13
    virtual void ScanForStuff(CPed *pPed);  // vtable 14
};

class CTaskComplexWanderProstitute : public CTaskComplexWanderStandard
{
public:
    static const uint32 ms_iPunterScanFreq;
private:
    uint32 m_iTimeToNextScanForPunters;
public:
    CTaskComplexWanderProstitute(const int, const UINT8, const bool);
    virtual ~CTaskComplexWanderProstitute();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetWanderType() const;  // vtable 13
    virtual void ScanForStuff(CPed *pPed);  // vtable 14
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
};

class CTaskComplexWanderGang : public CTaskComplexWander
{
public:
    CTaskTimer m_timer;
    int32 m_minWanderTime;
    CTaskComplexWanderGang(const int, const UINT8, int32, const bool, float);
    virtual ~CTaskComplexWanderGang();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetWanderType() const;  // vtable 13
    virtual void ScanForStuff(CPed *pPed);  // vtable 14
    bool8 CanJoinGang();
    float GetDistanceSqToNode(CPed *pPed);
};

class CTaskComplexGoToAttractor : public CTaskComplex
{
    CPedAttractor *m_pAttractor;
    CVector m_vAttractPos;
    float m_fAttractHeading;
    float m_fAttractTime;
    int m_iSlot;
    int m_iMoveState;
public:
    CTaskComplexGoToAttractor(CPedAttractor *, const CVector &, const float, const float, const int, const int);
    virtual ~CTaskComplexGoToAttractor();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    const CVector &GetAttractPos() const { return m_vAttractPos; }
};

class CTaskComplexGoToPointAnyMeans : public CTaskComplex
{
public:
    static const float ms_fTargetRadius;
    static const float ms_fOnFootDistance;
private:
    CVector m_vTarget;
    int m_iMoveState;
    float m_fTargetRadius;
    CVehicle *m_pTargetVehicle;
    int m_iDesiredCarModel;
    CTaskTimer m_forceMakeCarTimer;
public:
    CTaskComplexGoToPointAnyMeans(const int, const CVector &, const float, const int);
    CTaskComplexGoToPointAnyMeans(const int, const CVector &, CVehicle *, const float, const int);
    virtual ~CTaskComplexGoToPointAnyMeans();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetTarget(const CVector &);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iTaskType, CPed *pPed) const;
};

class CTaskComplexTurnToFaceEntityOrCoord : public CTaskComplex
{
    CEntity *m_pEntity;
    bool m_bFacingEntity;
    CVector m_vTarget;
    float m_fHeadingChangeRateFrac;
    float m_fHeadingTolerance;
public:
    CTaskComplexTurnToFaceEntityOrCoord(CEntity *, const float, const float);
    CTaskComplexTurnToFaceEntityOrCoord(const CVector &, const float, const float);
    virtual ~CTaskComplexTurnToFaceEntityOrCoord();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    float ComputeTargetHeading(CPed *pPed) const;
};

class CTaskComplexFollowPatrolRoute : public CTaskComplex
{
public:
    static const float ms_fTargetRadius;
    static const float ms_fSlowDownDistance;
    static CPatrolRoute ms_patrolRoute;
private:
    int16 m_iMode;
    int16 m_iRouteTraversals;
    int16 m_iMoveState;
    int16 m_iProgress;
    float m_fTargetRadius;
    float m_fSlowDownDistance;
    CPatrolRoute *m_pRoute;
    uint32 m_bNewRoute : 1;
    uint32 m_bIsAborting : 1;
    CVector m_PedPositionWhenAborted;
public:
    CTaskComplexFollowPatrolRoute(const int, const CPatrolRoute &, const int, const float, const float);
    virtual ~CTaskComplexFollowPatrolRoute();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetRoute(const CPatrolRoute &route, const float fTargetRadius, const float fSlowDownDistance,
                  const bool bForce);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    int GetSubTaskType();
    CTask *CreateSubTask(const int iTaskType);
};

class CTaskComplexGotoDoorAndOpen : public CTaskComplex
{
    CObject *m_pDoor;
    CVector m_target1;
    CVector m_target2;
    CTaskTimer m_timer;
    uint8 m_bDoor : 1;
    uint8 m_bOpenedDoor : 1;
    uint8 m_bDoorWasLocked : 1;
    uint8 m_bPlayerControlDisabled : 1;
public:
    CTaskComplexGotoDoorAndOpen(CObject *);
    CTaskComplexGotoDoorAndOpen(const CVector &, const CVector &);
    virtual ~CTaskComplexGotoDoorAndOpen();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
private:
    CTask *CreateSubTask(const int);
};

class CTaskComplexUseEntryExit : public CTaskComplex
{
    CEntryExit *m_pEE;
    CEntryExit *m_pSpawnEE;
    uint8 m_bUsingEntryExit : 1;
public:
    CTaskComplexUseEntryExit(CEntryExit *);
    virtual ~CTaskComplexUseEntryExit();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
private:
    void UseEntryExit(CPed *pPed);
};

class CTaskSimpleSlideToCoord : public CTaskSimpleRunNamedAnim
{
public:
    static const float ms_fPosAccuracy;
    static const float ms_fHeadingAccuracy;
private:
    CVector m_vPos;
    float m_fHeading;
    float m_fSpeed;
    uint8 m_bFirstTime : 1;
    uint8 m_bRunningAnim : 1;
    int m_iTimer;
public:
    CTaskSimpleSlideToCoord(const CVector &, const float, const float);
    CTaskSimpleSlideToCoord(const CVector &, const float, const float, const char *, const char *, const int32,
                            const float, const bool, const int);
    virtual ~CTaskSimpleSlideToCoord();  // vtable 0
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
};

class CTaskComplexInvestigateDisturbance : public CTaskComplex
{
    CVector m_vTargetPos;
    CEntity *m_pSourceEntity;
public:
    CTaskComplexInvestigateDisturbance(const CVector &, CEntity *);
    virtual ~CTaskComplexInvestigateDisturbance();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
};

class CTaskComplexFollowNodeRouteShooting : public CTaskComplexFollowNodeRoute
{
public:
    static int ms_iShootTime;
    static int ms_iShootRecoverTime;
private:
    CPed *m_pTargetPed;
    CTaskTimer m_gunTimer;
public:
    CTaskComplexFollowNodeRouteShooting(const int, const CVector &, CPed *, const float, const float, const float,
                                        const bool, const int);
    virtual ~CTaskComplexFollowNodeRouteShooting();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
};
