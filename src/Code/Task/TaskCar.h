#pragma once

#include "../Animation/AnimManagerData.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "Task.h"
#include "TaskTimer.h"

class CAnimBlendAssociation;
class CEntity;
class CEvent;
class CPed;
class CPointRoute;
class CTask;
class CTaskUtilityLineUpPedWithCar;
class CVector;
class CVehicle;

class CTaskComplexEnterCar : public CTaskComplex
{
protected:
    CVehicle *m_pTargetVehicle;
    uint8 m_bAsDriver : 1;
    uint8 m_bQuitAfterOpeningDoor : 1;
    uint8 m_bQuitAfterDraggingPedOut : 1;
    uint8 m_bCarryOnAfterFallingOff : 1;
    int m_iTargetDoor;
    int m_iTargetDoorOppositeToFlag;
    int m_iTargetSeat;
    int m_iDraggedPedDownTime;
    int m_iMoveState;
    uint8 m_nNumGettingInSet;
    uint8 m_nCamMovementChoice;
private:
    CVector m_vTargetDoorPos;
    CTaskUtilityLineUpPedWithCar *m_pTaskUtilityLineUpPedWithCar;
    bool m_bIsAborting;
    CPed *m_pDraggedPed;
    uint8 m_nDoorFlagsSet;
    float m_fCruiseSpeed;
    int m_iEnterCarStartTime;
public:
    CTaskComplexEnterCar(CVehicle *, const bool, const bool, const bool, const bool);
    virtual ~CTaskComplexEnterCar();  // vtable 0
    void SetMoveState(const int iMoveState);
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask_AfterSimpleCarAlign(CPed *pPed);  // vtable 13
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CVehicle *GetTargetVehicle() const { return m_pTargetVehicle; }
    CVector GetTargetPos();
    int GetTargetDoor() const;
    int GetEnterCarStartTime() const;
    void GetCameraStickModifier(CPed *pPed, float fCamDist, float &fAlpha, float &fBeta, float &fStickAlpha,
                                float &fStickBeta);
    CVehicle *GetCameraAvoidVehicle();
protected:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
private:
    int ComputeTargetDoorOppositeToFlag();
    void SetVehicleFlags(CPed *pPed);
    void PrepareVehicleForPedEnter(CPed *pPed);
    void PreparePedForVehicleEnter(CPed *pPed);
    void CreateTaskUtilityLineUpPedWithCar(CPed *pPed);
};

class CTaskComplexEnterCarAsDriver : public CTaskComplexEnterCar
{
public:
    CTaskComplexEnterCarAsDriver(CVehicle *);
    virtual ~CTaskComplexEnterCarAsDriver();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexEnterCarAsPassenger : public CTaskComplexEnterCar
{
public:
    CTaskComplexEnterCarAsPassenger(CVehicle *, const int, const bool);
    virtual ~CTaskComplexEnterCarAsPassenger();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexOpenDriverDoor : public CTaskComplexEnterCar
{
public:
    CTaskComplexOpenDriverDoor(CVehicle *);
    virtual ~CTaskComplexOpenDriverDoor();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    // unconfirmed: the code only shows the bit tested (bit 1 of the enter-car flags, m_bQuitAfterOpeningDoor)
    bool AchievedOpenDriverDoor() const { return m_bQuitAfterOpeningDoor; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexOpenPassengerDoor : public CTaskComplexEnterCar
{
public:
    CTaskComplexOpenPassengerDoor(CVehicle *, const int);
    virtual ~CTaskComplexOpenPassengerDoor();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    bool AchievedOpenPassengerDoor() const { return m_bQuitAfterOpeningDoor; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexDragPedFromCar : public CTaskComplexEnterCar
{
    CPed *m_pTargetPed;
public:
    CTaskComplexDragPedFromCar(CPed *, const int);
    virtual ~CTaskComplexDragPedFromCar();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CPed *GetTargetPed();
    bool AchievedDragPedFromCar() const { return m_bQuitAfterDraggingPedOut; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexEnterCarAsDriverTimed : public CTaskComplex
{
public:
    static const int ms_iTime;
private:
    CVehicle *m_pTargetVehicle;
    int m_iTime;
    int m_iMoveState;
    CTaskTimer m_timer;
public:
    CTaskComplexEnterCarAsDriverTimed(CVehicle *, const int);
    virtual ~CTaskComplexEnterCarAsDriverTimed();  // vtable 0
    void SetMoveState(const int iMoveState) { m_iMoveState = iMoveState; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void StopTimer(const CEvent *pEvent);  // vtable 6
    CVehicle *GetVehicle();
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexEnterCarAsPassengerTimed : public CTaskComplex
{
public:
    static const int ms_iTime;
private:
    CVehicle *m_pTargetVehicle;
    int m_iTime;
    int m_iTargetSeat;
    bool m_bCarryOnAfterFallingOff;
    int m_iMoveState;
    CTaskTimer m_timer;
public:
    CTaskComplexEnterCarAsPassengerTimed(CVehicle *, const int, const int, const bool);
    virtual ~CTaskComplexEnterCarAsPassengerTimed();  // vtable 0
    void SetMoveState(const int iMoveState) { m_iMoveState = iMoveState; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void StopTimer(const CEvent *pEvent);  // vtable 6
    CVehicle *GetTargetVehicle() const;
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexEnterCarAsPassengerWait : public CTaskComplex
{
    CVehicle *m_pTargetVehicle;
    CPed *m_pWaitForPed;
    int m_iEnterCarFails;
    bool m_bForceFrontSeat;
    int m_iMoveState;
    bool m_bPlayedSample;
public:
    CTaskComplexEnterCarAsPassengerWait(CVehicle *, CPed *, const bool, const int);
    virtual ~CTaskComplexEnterCarAsPassengerWait();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    // the body is from its inlined copy (CGroupEventHandler::ComputeResponsLeaderQuitEnteringCar)
    CVehicle *GetTargetVehicle() const { return m_pTargetVehicle; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed) const;
};

class CTaskComplexLeaveCarAsPassengerWait : public CTaskComplex
{
    CVehicle *m_pTargetVehicle;
public:
    CTaskComplexLeaveCarAsPassengerWait(CVehicle *);
    virtual ~CTaskComplexLeaveCarAsPassengerWait();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CVehicle *GetTargetVehicle() const;
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iTaskType, CPed *pPed) const;
    CPed *GetNextPassengerToLeave() const;
    void SetPedInZerothPassengerSeat(CPed *pPed) const;
};

class CTaskComplexEnterBoatAsDriver : public CTaskComplex
{
    CVehicle *m_pTargetVehicle;
public:
    virtual ~CTaskComplexEnterBoatAsDriver();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CVehicle *GetTargetVehicle() const { return m_pTargetVehicle; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTaskComplexEnterBoatAsDriver(CVehicle *);
    CTask *CreateSubTask(const int iSubTaskType) const;
};

class CTaskComplexStealCar : public CTaskComplex
{
public:
    static const int ms_iStealCarTime;
private:
    CVehicle *m_pTargetVehicle;
    CTaskTimer m_timer;
    CPed *m_pOriginalDriver;
public:
    CTaskComplexStealCar(CVehicle *);
    virtual ~CTaskComplexStealCar();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CVehicle *GetTargetVehicle() const { return m_pTargetVehicle; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
};

class CTaskComplexLeaveCar : public CTaskComplex
{
protected:
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    int m_iDelayTime;
    bool m_bSensibleLeaveCar;
    bool m_bForceGetOut;
    bool m_bDie;
    CTaskUtilityLineUpPedWithCar *m_pTaskUtilityLineUpPedWithCar;
private:
    uint8 m_nDoorFlagsSet;
    uint8 m_nNumGettingInSet;
    AnimationId m_dieAnim;
    float m_fDieAnimBlendDelta;
    float m_fDieAnimSpeed;
    uint8 m_bIsInAir;
public:
    CTaskComplexLeaveCar(CVehicle *, const int, const int, const bool, const bool);
    virtual ~CTaskComplexLeaveCar();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
protected:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
    void ComputeTargetDoor(CPed *pPed);
    void CreateTaskUtilityLineUpPedWithCar(CPed *pPed);
    void PrepareVehicleForPedExit(CPed *pPed);
    void PreparePedForVehicleExit(CPed *pPed);
};

class CTaskComplexLeaveCarAndDie : public CTaskComplexLeaveCar
{
public:
    // inline: CTaskComplexDieInCar::CreateSubTask inlines it
    CTaskComplexLeaveCarAndDie(CVehicle *pTargetVehicle, const int iTargetDoor, const int iDelayTime)
        : CTaskComplexLeaveCar(pTargetVehicle, iTargetDoor, iDelayTime, false, true)
    {
        m_bDie = true;
    }
    virtual ~CTaskComplexLeaveCarAndDie();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexLeaveBoat : public CTaskComplex
{
    CVehicle *m_pTargetVehicle;
    int m_iDelayTime;
public:
    virtual ~CTaskComplexLeaveBoat();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTaskComplexLeaveBoat(CVehicle *, const int);
    CTask *CreateSubTask(const int iSubTaskType) const;
};

class CTaskComplexLeaveAnyCar : public CTaskComplex
{
    int m_iDelayTime;
    bool m_bSensibleLeaveCar;
    bool m_bForcePedOut;
public:
    CTaskComplexLeaveAnyCar(const int iDelayTime, const bool bSensibleLeaveCar, const bool bForcePedOut)
        : m_iDelayTime(iDelayTime),
          m_bSensibleLeaveCar(bSensibleLeaveCar),
          m_bForcePedOut(bForcePedOut)
    {
    }
    virtual ~CTaskComplexLeaveAnyCar();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexLeaveCarAndWander : public CTaskComplex
{
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    int m_iDelayTime;
    bool m_bSensibleLeaveCar;
public:
    CTaskComplexLeaveCarAndWander(CVehicle *, const int, const int, const bool);
    virtual ~CTaskComplexLeaveCarAndWander();  // vtable 0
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

class CTaskComplexLeaveCarAndFlee : public CTaskComplex
{
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CVector m_vFleePoint;
    int m_iDelayTime;
    bool m_bWaitUntilCarHasSlowedDown;
public:
    CTaskComplexLeaveCarAndFlee(CVehicle *, const CVector &, const int, const int, bool);
    virtual ~CTaskComplexLeaveCarAndFlee();  // vtable 0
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

class CTaskComplexScreamInCarThenLeave : public CTaskComplex
{
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskTimer m_timer;
public:
    CTaskComplexScreamInCarThenLeave(CVehicle *, const int);
    virtual ~CTaskComplexScreamInCarThenLeave();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
};

class CTaskSimpleCarDrive : public CTaskSimple
{
public:
    CVehicle *m_pTargetVehicle;
    CAnimBlendAssociation *m_pAnimCloseDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
    CTaskTimer m_passengerTimer;
private:
    int32 m_bopStartTime;
    int32 m_currBopTime;
    int32 m_bopPhase;
    float m_currBop;
    int32 m_currBopSide;
    int32 m_headBopStartTime;
    int32 m_headBopType;
    float m_currHeadBop;
    float m_headBopDepth;
    float m_headBopBlend;
    int32 m_armBopStartTime;
    uint32 m_nUpsideDownCounter;
    CTaskTimer m_broadcastStolenCarTimer;
    uint8 m_isHeadBopActive : 1;
    uint8 m_isArmBopActive : 1;
    uint8 m_bDriveAnyCar : 1;
    uint8 m_bFirstTime : 1;
    uint8 m_bAddedPassengerAnim : 1;
    uint8 m_bSetGettingInFlag : 1;
public:
    CTaskSimpleCarDrive(CVehicle *, CTaskUtilityLineUpPedWithCar *, const bool);
    virtual ~CTaskSimpleCarDrive();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual bool SetPedPosition(CPed *pPed);  // vtable 10
    CVehicle *GetVehicle() const;
    void TriggerIK(CPed *pPed);
    void AbortIK(CPed *pPed);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
    void StartAnimDoorCloseRolling(const CPed *pPed);
    static void FinishAnimCloseDoorRollingCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    void ProcessBopping(CPed *pPed, bool8 active);
    void GetPedsBopInfo(CPed *pPed, int32 *startTime, int32 *bopPhase);
    bool8 IsBopping();
    void StartBopping(CPed *pPed);
    void StopBopping();
    void UpdateBopping();
    void ProcessHeadBopping(CPed *pPed, bool8 active, float distSqr);
    void ProcessArmBopping(CPed *pPed, bool8 active, float distSqr);
};

class CTaskSimpleCarDriveTimed : public CTaskSimpleCarDrive
{
    int m_iTime;
    CTaskTimer m_timer;
public:
    CTaskSimpleCarDriveTimed(CVehicle *pTargetVehicle, const int iTime)
        : CTaskSimpleCarDrive(pTargetVehicle, NULL, false),
          m_iTime(iTime)
    {
    }
    virtual ~CTaskSimpleCarDriveTimed();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexCarDrive : public CTaskComplex
{
protected:
    CVehicle *m_pVehicle;
    float m_fCruiseSpeed;
    int m_iDesiredCarModel;
    int m_iDrivingStyle;
    bool m_bAsDriver;
    Int8 m_origDrivingMode;
    Int8 m_origMission;
    UInt8 m_origCruiseSpeed;
    bool m_bIsCarSetUp;
public:
    CTaskComplexCarDrive(CVehicle *);
    virtual ~CTaskComplexCarDrive();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetAsDriver(const bool b) { m_bAsDriver = b; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
protected:
    CTaskComplexCarDrive(CVehicle *, const float, const int, const int);
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed) const;
    virtual void SetUpCar() const;  // vtable 13
    virtual CTask *CreateSubTaskCannotGetInCar(CPed *pPed) const;  // vtable 14
    virtual CTask *Drive(CPed *pPed);  // vtable 15
};

class CTaskComplexCarDriveWander : public CTaskComplexCarDrive
{
public:
    CTaskComplexCarDriveWander(CVehicle *, const int, const float);
    virtual ~CTaskComplexCarDriveWander();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateSubTaskCannotGetInCar(CPed *pPed) const;  // vtable 14
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    virtual void SetUpCar() const;  // vtable 13
};

class CTaskComplexCarDriveMission : public CTaskComplexCarDrive
{
protected:
    CEntity *m_pTargetEntity;
    int m_iMission;
public:
    CTaskComplexCarDriveMission(CVehicle *, CEntity *, const int, const int, const float);
    virtual ~CTaskComplexCarDriveMission();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
protected:
    virtual void SetUpCar() const;  // vtable 13
};

class CTaskComplexCarDriveMissionFleeScene : public CTaskComplexCarDriveMission
{
public:
    // the mission (1) and driving style (2): no names in the DWARF
    CTaskComplexCarDriveMissionFleeScene(CVehicle *pVehicle)
        : CTaskComplexCarDriveMission(pVehicle, NULL, 1, 2, 40.0f)
    {
    }
    virtual ~CTaskComplexCarDriveMissionFleeScene();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexCarDriveMissionKillPed : public CTaskComplexCarDriveMission
{
public:
    // the mission (54) and driving style (3): no names in the DWARF
    CTaskComplexCarDriveMissionKillPed(CVehicle *pVehicle, CEntity *pTargetPed)
        : CTaskComplexCarDriveMission(pVehicle, pTargetPed, 54, 3, 40.0f)
    {
    }
    virtual ~CTaskComplexCarDriveMissionKillPed();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexDriveToPoint : public CTaskComplexCarDrive
{
public:
    static const float ms_fSlowDownDistance;
    static const float ms_fBlockedTargetDistance;
private:
    CVector m_vTarget;
    int m_iMode;
    float m_fTargetRadius;
    bool m_bAchievedTarget;
public:
    CTaskComplexDriveToPoint(CVehicle *, const CVector &, const float, const int, const int, const float, const int);
    virtual ~CTaskComplexDriveToPoint();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    bool HasAchievedTarget() const;
    void SetTarget(const CVector &vNewTarget) { m_vTarget = vNewTarget; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    virtual void SetUpCar() const;  // vtable 13
    virtual CTask *CreateSubTaskCannotGetInCar(CPed *pPed) const;  // vtable 14
    virtual CTask *Drive(CPed *pPed);  // vtable 15
    bool IsTargetBlocked(CPed *pPed) const;
    bool IsTargetBlocked(CPed *pPed, CEntity **ppEntities, const int N) const;
};

class CTaskComplexDrivePointRoute : public CTaskComplex
{
    CVehicle *m_pVehicle;
    CPointRoute *m_pRoute;
    float m_fCruiseSpeed;
    int m_iMode;
    int m_iDesiredCarModel;
    float m_fTargetRadius;
    int m_iDrivingStyle;
    int m_iProgress;
public:
    CTaskComplexDrivePointRoute(CVehicle *, const CPointRoute &, const float, const int, const int, const float,
                                const int);
    virtual ~CTaskComplexDrivePointRoute();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexEnterAnyCarAsDriver : public CTaskComplex
{
public:
    CTaskComplexEnterAnyCarAsDriver();
    virtual ~CTaskComplexEnterAnyCarAsDriver();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexShuffleSeats : public CTaskComplex
{
    CVehicle *m_pTargetVehicle;
    int m_iStartDoor;
    int m_iDestinationDoor;
    CVector m_vTargetDoorPos;
    CTaskUtilityLineUpPedWithCar *m_pTaskUtilityLineUpPedWithCar;
    bool m_bIsAborting;
public:
    CTaskComplexShuffleSeats(CVehicle *);
    virtual ~CTaskComplexShuffleSeats();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
    void CreateTaskUtilityLineUpPedWithCar(CPed *pPed);
};

class CTaskSimpleCarSetTempAction : public CTaskSimpleCarDrive
{
    int m_iAction;
    int m_iTime;
public:
    CTaskSimpleCarSetTempAction(CVehicle *, const int, const int);
    virtual ~CTaskSimpleCarSetTempAction();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};
