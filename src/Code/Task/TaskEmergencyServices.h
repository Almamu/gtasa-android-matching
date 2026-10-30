// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Animation/AnimManagerData.h"
#include "../Animation/AnimBlendAssociation.h"
#include "Task.h"
#include "TaskTimer.h"
#include "../SaveLoad/GenericGameStorage.h"
#include "../Core/Accident.h"

class CAccident;
class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlock;
class CEntity;
class CFire;
class CPed;
class CTaskUtilityLineUpPedWithCar;
class CHeli;
class CVehicle;

// savegame_overlay.cpp
CPed *GetPoolPed(int slot);
CVehicle *GetPoolVehicle(int slot);

class CTaskSimpleGiveCPR : public CTaskSimple
{
    uint8 m_bFirstTime : 1;
    uint8 m_bIsFinished : 1;
    CAccident *m_pAccident;
    CAnimBlendAssociation *m_pAnim;
    float m_nMedicInitialHealth;
public:
    virtual ~CTaskSimpleGiveCPR();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    static void FinishGiveCPRAnimCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();
    static CTask *CreateTask()
    {
        CPed *pInjuredPed;
        {
            int pslot;
            if (UseDataFence)
                ReadDataFence();
            CGenericGameStorage::LoadDataFromWorkBuffer(&pslot, sizeof(pslot));
            pInjuredPed = GetPoolPed(pslot);
        }
        CTask *task = new CTaskSimpleGiveCPR(new CAccident(pInjuredPed));
        return task;
    }
private:
    CTaskSimpleGiveCPR(CAccident *);
    void StartAnim(CPed *pPed);
    void ReviveDeadPed(CPed *pPed) const;
};

class CTaskComplexUseSwatRope : public CTaskComplex
{
public:
    static const float ms_fJumpHeight;
    static const float ms_fRopeSpeed;
    static const float ms_fAbseilSpeed;
    static const float ms_fAbseilTurnSpeed;

private:
    int m_iRopeID;
    float m_fPositionAlongRope;
    uint8 m_bAbseilingFromHeli : 1;
    CHeli *m_pHeli;

public:
    CTaskComplexUseSwatRope(const int);
    CTaskComplexUseSwatRope(const int, CHeli *);
    virtual ~CTaskComplexUseSwatRope();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual bool IsInterruptable(const CPed *pPed) const;  // vtable 13
    virtual bool AbortUrgently(CPed *pPed);  // vtable 14
};

class CTaskComplexMedicTreatInjuredPed : public CTaskComplex
{
public:
    static const float ms_fDriveDist;
    static const float ms_fInjuredPedTargetRadius;
    static const float ms_fMaxTreatmentRadius;
private:
    CVehicle *m_pAmbulance;
    CPed *m_pColleague;
    bool m_bIsDriver;
    CAccident *m_pAccident;
    CVector m_vTarget;
    bool m_bLeftAmbulance;
public:
    CTaskComplexMedicTreatInjuredPed(CVehicle *, CPed *, const bool);
    virtual ~CTaskComplexMedicTreatInjuredPed();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask()
    {
        CVehicle *m_pAmbulance;
        {
            int vslot;
            if (UseDataFence)
                ReadDataFence();
            CGenericGameStorage::LoadDataFromWorkBuffer(&vslot, sizeof(vslot));
            m_pAmbulance = GetPoolVehicle(vslot);
        }
        CPed *m_pColleague;
        {
            int pslot;
            if (UseDataFence)
                ReadDataFence();
            CGenericGameStorage::LoadDataFromWorkBuffer(&pslot, sizeof(pslot));
            m_pColleague = GetPoolPed(pslot);
        }
        bool m_bIsDriver;
        if (UseDataFence)
            ReadDataFence();
        CGenericGameStorage::LoadDataFromWorkBuffer(&m_bIsDriver, sizeof(m_bIsDriver));
        CTask *task = new CTaskComplexMedicTreatInjuredPed(m_pAmbulance, m_pColleague, m_bIsDriver);
        return task;
    }
};

class CTaskComplexDriveFireTruck : public CTaskComplex
{
    CVehicle *m_pVehicle;
    bool m_bIsDriver;
    CPed *m_pColleague;
    CFire *m_pNearestFire;
public:
    CTaskComplexDriveFireTruck(CVehicle *, CPed *, const bool);
    virtual ~CTaskComplexDriveFireTruck();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
};
class CTaskComplexTreatAccident : public CTaskComplex
{
    CAccident *m_pAccident;
public:
    virtual ~CTaskComplexTreatAccident();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask()
    {
        CPed *pInjuredPed;
        {
            int pslot;
            if (UseDataFence)
                ReadDataFence();
            CGenericGameStorage::LoadDataFromWorkBuffer(&pslot, sizeof(pslot));
            pInjuredPed = GetPoolPed(pslot);
        }
        CTask *task = new CTaskComplexTreatAccident(new CAccident(pInjuredPed));
        return task;
    }
    CTaskComplexTreatAccident(CAccident *);
private:
    CTask *CreateSubTask(const int iSubTaskType, const CPed *pPed);
    float ComputeHeading(const CPed &ped) const;
};

class CTaskComplexExtinguishFireOnFoot : public CTaskComplex
{
    CVector m_vFirePos;
public:
    CTaskComplexExtinguishFireOnFoot(const CVector &);
    virtual ~CTaskComplexExtinguishFireOnFoot();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask()
    {
        CVector m_vFirePos;
        if (UseDataFence)
            ReadDataFence();
        CGenericGameStorage::LoadDataFromWorkBuffer(&m_vFirePos, sizeof(m_vFirePos));
        CTask *task = new CTaskComplexExtinguishFireOnFoot(m_vFirePos);
        return task;
    }
private:
    CFire *FindNearestFire(CPed *pPed);
};
