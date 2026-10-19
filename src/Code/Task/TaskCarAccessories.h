// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "Task.h"

class CPed;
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
    void SetIsWarpingPedOutOfCar();
    void SetIsFallingOutOfCar();
    // the body is from its inlined copy (CEventKnockOffBike::SetPedOutCar)
    void SetKnockedOffBike() { m_bKnockedOffBike = true; m_bSwitchOffEngine = false; }
    void SetDoorFlagsToClear(const uint8 nDoorFlagsToClear);
    void SetNumGettingInToClear(const uint8 nNumGettingInToClear);
    CTaskSimpleCarSetPedOut(CVehicle *, const int, const bool);
    static void PositionPedOutOfCollision(CPed *pPed, CVehicle *pVehicle, int nDoor);
};
