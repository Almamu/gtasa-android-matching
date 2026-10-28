// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Animation/AnimManagerData.h"
#include "../Animation/AnimBlendAssociation.h"
#include "TaskTimer.h"
#include "Task.h"

class CAccident;
class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlock;
class CEntity;
class CPed;
class CTaskUtilityLineUpPedWithCar;
class CVehicle;

class CTaskSimpleCarSetPedOut : public CTaskSimple
{
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    bool m_bSwitchOffEngine;
    bool m_bWarpingOutOfCar;
    bool m_bFallingOutOfCar;
    bool m_bKnockedOffBike;
    uint8 m_nDoorFlagsToClear;
    uint8 m_nNumGettingInToClear;
public:
    // Clone, GetTaskType and MakeAbortable are defined in the class in the original; their bodies aren't written yet
    virtual ~CTaskSimpleCarSetPedOut();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    // the body is from its inlined copy (CPedGroup::Teleport)
    void SetIsWarpingPedOutOfCar() { m_bWarpingOutOfCar = true; }
    void SetIsFallingOutOfCar();
    // the body is from its inlined copy (CEventKnockOffBike::SetPedOutCar)
    void SetKnockedOffBike()
    {
        m_bKnockedOffBike = true;
        m_bSwitchOffEngine = false;
    }
    void SetDoorFlagsToClear(const uint8 nDoorFlagsToClear);
    void SetNumGettingInToClear(const uint8 nNumGettingInToClear);
    CTaskSimpleCarSetPedOut(CVehicle *, const int, const bool);
    static void PositionPedOutOfCollision(CPed *pPed, CVehicle *pVehicle, int nDoor);
};

class CTaskSimpleBikeJacked : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    AnimationId m_nFinishAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    int m_iDownTime;
    CPed *m_pDraggingPed;
    bool m_bWasDriver;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    CTaskSimpleBikeJacked(CVehicle *, const int, const int, CPed *, const bool);
    virtual ~CTaskSimpleBikeJacked();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimBikeHitCB(CAnimBlendAssociation *pAnim, void *pData);
};

class CTaskSimpleCarAlign : public CTaskSimple
{
public:
    static const float ms_fMinHeightForJump;
private:
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    CVector m_vTargetDoorPos;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimpleCarAlign();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimCarAlignCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarAlign(CVehicle *, const CVector &, const int, CTaskUtilityLineUpPedWithCar *);
    void SetUpAnim(const CPed *);
    void StartAnim(const CPed *pPed);
    void FixHeading(CPed *pPed);
};

class CTaskSimpleCarCloseDoorFromInside : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimpleCarCloseDoorFromInside();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimCarCloseDoorFromInsideCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarCloseDoorFromInside(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *);
    void ComputeAnimID(int &animGroupId, int &animId) const;
    void StartAnim(const CPed *pPed);
};

class CTaskSimpleCarCloseDoorFromOutside : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimpleCarCloseDoorFromOutside();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimCarCloseDoorFromOutsideCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarCloseDoorFromOutside(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *);
    void StartAnim(const CPed *pPed);
    void ComputeAnimID(int &animGroupId, int &animId);
};

class CTaskSimpleCarGetIn : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CAnimBlendAssocationCallback m_cb;
    CTask *m_pCallbackTask;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimpleCarGetIn();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    CVehicle *GetTargetVehicle();
    float GetPositionInAnim();
    static void FinishAnimCarGetInCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarGetIn(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *);
    void StartAnim(const CPed *pPed);
};

class CTaskSimpleCarGetOut : public CTaskSimple
{
    bool m_bIsFinished;
    bool m_bHasDoorToOpen;
    CAnimBlendAssociation *m_pAnim;
    bool m_bIsUpsideDown;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimpleCarGetOut();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimCarGetOutCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarGetOut(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *);
    void StartAnim(const CPed *pPed);
    void ComputeAnimID(int &animGroupId, int &animId);
};

class CTaskSimpleCarJumpOut : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    float m_fStartCarSpeed;
    int m_iTargetDoor;
    uint8 m_nDoorFlagsToClear;
    uint8 m_nNumGettingInToClear;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimpleCarJumpOut();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    void SetDoorFlagsToClear(const uint8);
    void SetNumGettingInToClear(const uint8);
    static void FinishAnimCarJumpOutCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarJumpOut(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *);
    void StartAnim(const CPed *pPed);
    void ComputeAnimID(int &animGroupId, int &animId);
};

class CTaskSimpleCarOpenDoorFromOutside : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    bool m_bQuitAfterOpeningDoor;
    bool m_bHasSetCanPlayerExitCarFlag;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
    float m_fDoorStartRatio;
public:
    virtual ~CTaskSimpleCarOpenDoorFromOutside();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimCarOpenDoorFromOutsideCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarOpenDoorFromOutside(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *, const bool);
    void ComputeAnimID(int &animGroup, int &animID) const;
    void StartAnim(const CPed *pPed);
};

class CTaskSimpleCarOpenLockedDoorFromOutside : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimpleCarOpenLockedDoorFromOutside();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimCarOpenLockedDoorFromOutsideCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarOpenLockedDoorFromOutside(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *);
    void StartAnim(const CPed *pPed);
};

class CTaskSimpleCarShuffle : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimpleCarShuffle();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimCarShuffleCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarShuffle(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *);
    void StartAnim(const CPed *pPed);
};

class CTaskSimpleCarSlowBeDraggedOut : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    bool m_bDraggedBySelf;
    bool m_bFrontAnim;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimpleCarSlowBeDraggedOut();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimCarSlowBeDraggedOutCB(CAnimBlendAssociation *pAnim, void *pData);
    static void DeleteAnimCarSlowBeDraggedOutCB(CAnimBlendAssociation *, void *);
private:
    CTaskSimpleCarSlowBeDraggedOut(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *, const bool);
    void ComputeAnimID(int &animGroup, int &animID) const;
    void StartAnim(const CPed *pPed);
};

class CTaskSimpleCarSlowDragPedOut : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
    bool m_bQuitAfterDraggingPedOut;
public:
    virtual ~CTaskSimpleCarSlowDragPedOut();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimCarSlowDragPedOutCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleCarSlowDragPedOut(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *, const bool);
    void ComputeAnimID(int &animGroup, int &animID) const;
    void StartAnim(const CPed *pPed);
};

class CTaskSimplePickUpBike : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
public:
    virtual ~CTaskSimplePickUpBike();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    static void FinishAnimPickUpBikeCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimplePickUpBike(CVehicle *, const int, CTaskUtilityLineUpPedWithCar *);
    void StartAnim(const CPed *pPed);
};

class CTaskSimpleCarSetPedInAsPassenger : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    int m_iTargetDoor;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
    bool m_bWarpingInToCar;
    uint8 m_nDoorFlagsToClear;
    uint8 m_nNumGettingInToClear;
public:
    // the DWARF has the constructor private; CCarEnterExit::SetPedInCarDirect constructs one
    CTaskSimpleCarSetPedInAsPassenger(CVehicle *pTargetVehicle, const int iTargetDoor,
                                      CTaskUtilityLineUpPedWithCar *pUtility);
    virtual ~CTaskSimpleCarSetPedInAsPassenger();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    void SetIsWarpingPedIntoCar() { m_bWarpingInToCar = true; }
    void SetDoorFlagsToClear(const uint8);
    void SetNumGettingInToClear(const uint8);
private:
    void StartAnim(const CPed *);
};

class CTaskSimpleCarSetPedInAsDriver : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
    CVehicle *m_pTargetVehicle;
    CTaskUtilityLineUpPedWithCar *m_pUtility;
    bool m_bWarpingInToCar;
    uint8 m_nDoorFlagsToClear;
    uint8 m_nNumGettingInToClear;
public:
    // the DWARF has the constructor private; CCarEnterExit::SetPedInCarDirect constructs one
    CTaskSimpleCarSetPedInAsDriver(CVehicle *pTargetVehicle, CTaskUtilityLineUpPedWithCar *pUtility);
    virtual ~CTaskSimpleCarSetPedInAsDriver();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    void SetIsWarpingPedIntoCar() { m_bWarpingInToCar = true; }
    void SetDoorFlagsToClear(const uint8);
    void SetNumGettingInToClear(const uint8);
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
private:
    void StartAnim(const CPed *);
};

class CTaskSimpleWaitUntilPedIsOutCar : public CTaskSimple
{
    CPed *m_pTargetPed;
    bool m_bFirstTime;
    CVector m_vDir;
public:
    CTaskSimpleWaitUntilPedIsOutCar(CPed *pTargetPed, const CVector &vDir);
    virtual ~CTaskSimpleWaitUntilPedIsOutCar();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
};
