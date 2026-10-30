// Partial: declarations are added as decompiled units need them. Class order and inline bodies follow the original
// TaskBasic.h (its DWARF line numbers); the inline bodies are from their out-of-line copies in TaskBasic.o.
#pragma once

#include <string.h>
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Animation/AnimManagerData.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Weapons/WeaponInfo.h"
#include "Task.h"
#include "TaskTimer.h"
#include "TaskTypes.h"
#include "../SaveLoad/GenericGameStorage.h"
#include "../Core/Entity.h"
#include "../Event/Events.h"

// savegame_overlay.cpp
void ClassSerializeError(int expected, int actual);
int GettPoolPedRef(CPed *ped);

class CScriptedEffectPair;
class CPedDamageResponse;
class C2dEffect;
class CPedAttractor;
class CEvent;
class CAccident;
class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlock;
class CObject;
class CEntity;
class CPed;
class CTaskUtilityLineUpPedWithCar;
class CVehicle;
class IKChain_c;
class CTaskSimpleIKChain;

class CTaskSimpleNone : public CTaskSimple
{
public:
    CTaskSimpleNone() {}
    virtual ~CTaskSimpleNone() {}
    virtual CTask *Clone() const { return new CTaskSimpleNone(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_NONE; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return true; }  // vtable 7
    virtual bool ProcessPed(CPed *pPed) { return true; }  // vtable 9
};

class CTaskSimpleUninterruptable : public CTaskSimple
{
public:
    CTaskSimpleUninterruptable() {}
    virtual ~CTaskSimpleUninterruptable() {}
    virtual CTask *Clone() const { return new CTaskSimpleUninterruptable(); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_UNINTERRUPTABLE; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        return iPriority == ABORT_PRIORITY_IMMEDIATE;
    }
    virtual bool ProcessPed(CPed *pPed) { return false; }
};

class CTaskSimplePause : public CTaskSimple
{
    CTaskTimer m_timer;
    int m_iPauseTime;
public:
    CTaskSimplePause(const int iPauseTime)
        : m_iPauseTime(iPauseTime)
    {
    }
    virtual ~CTaskSimplePause() {}
    virtual CTask *Clone() const { return new CTaskSimplePause(m_iPauseTime); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_PAUSE; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        m_timer.Set(CTimer::GetTimeInMilliseconds(), -1);
        return true;
    }
    virtual bool ProcessPed(CPed *pPed)
    {
        if (!m_timer.IsSet())
            m_timer.Set(CTimer::GetTimeInMilliseconds(), m_iPauseTime);
        return m_timer.IsOutOfTime();
    }
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_PAUSE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iPauseTime, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_PAUSE, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleSetStayInSamePlace : public CTaskSimple
{
    bool m_bStayInSamePlace;
public:
    CTaskSimpleSetStayInSamePlace(const bool bStayInSamePlace);
    virtual ~CTaskSimpleSetStayInSamePlace();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleSetStayInSamePlace(m_bStayInSamePlace); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_SET_STAY_IN_SAME_PLACE; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return true; }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_SET_STAY_IN_SAME_PLACE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_bStayInSamePlace, 1);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_SET_STAY_IN_SAME_PLACE, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleSetKindaStayInSamePlace : public CTaskSimple
{
    bool m_bKindaStayInSamePlace;
public:
    CTaskSimpleSetKindaStayInSamePlace(const bool bKindaStayInSamePlace);
    virtual ~CTaskSimpleSetKindaStayInSamePlace();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleSetKindaStayInSamePlace(m_bKindaStayInSamePlace); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_SET_KINDA_STAY_IN_SAME_PLACE; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return true; }
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_SET_KINDA_STAY_IN_SAME_PLACE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_bKindaStayInSamePlace, 1);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_SET_KINDA_STAY_IN_SAME_PLACE, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleDuckToggle : public CTaskSimple
{
    int m_nToggleType;
public:
    CTaskSimpleDuckToggle(int);
    virtual ~CTaskSimpleDuckToggle();
    virtual CTask *Clone() const { return new CTaskSimpleDuckToggle(m_nToggleType); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_DUCK_TOGGLE; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return true; }
    virtual bool ProcessPed(CPed *pPed);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_DUCK_TOGGLE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_nToggleType, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_DUCK_TOGGLE, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleStandStill : public CTaskSimple
{
public:
    static const int ms_iStandStillTime;
protected:
    int m_iDuration;
    CTaskTimer m_timer;
    bool m_bForever;
    bool m_bTillStopped;
    float m_fIdleBlendDelta;
public:
    CTaskSimpleStandStill(const int, const bool, const bool, float);
    virtual ~CTaskSimpleStandStill();  // vtable 0
    virtual CTask *Clone() const
    {
        return new CTaskSimpleStandStill(m_iDuration, m_bForever, m_bTillStopped, m_fIdleBlendDelta);
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_STAND_STILL; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        if (iPriority == ABORT_PRIORITY_LEISURE)
            m_timer.Set(CTimer::GetTimeInMilliseconds(), -1);
        return true;
    }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_STAND_STILL)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_STAND_STILL, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleOnEscalator : public CTaskSimpleStandStill
{
public:
    CTaskSimpleOnEscalator()
        : CTaskSimpleStandStill(0, true, false, 8.0f)
    {
    }
    virtual ~CTaskSimpleOnEscalator() {}  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleOnEscalator(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_ON_ESCALATOR; }  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_ON_ESCALATOR)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_ON_ESCALATOR, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskComplexBeStill : public CTaskComplex
{
public:
    CTaskComplexBeStill() {}
    virtual ~CTaskComplexBeStill() {}  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexBeStill(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_BE_STILL; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_BE_STILL)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_BE_STILL, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleDie : public CTaskSimple
{
protected:
    AssocGroupId m_animGroup;
    AnimationId m_animID;
private:
    CAnimBlendHierarchy *m_pAnimHierarchy;
    int32 m_flags;
    float m_fBlendDelta;
    float m_fAnimSpeed;
    uint8 m_bIsFinished : 1;
    uint8 m_bSentDeathEvent : 1;
    CAnimBlendAssociation *m_pAnim;
public:
    CTaskSimpleDie(const char *, const char *, const int32, const float, const float);
    virtual ~CTaskSimpleDie();
    virtual CTask *Clone() const
    {
        if (m_pAnimHierarchy)
            return new CTaskSimpleDie(m_pAnimHierarchy, m_flags, m_fBlendDelta, m_fAnimSpeed);
        else
            return new CTaskSimpleDie(m_animGroup, m_animID, m_fBlendDelta, m_fAnimSpeed);
    }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_DIE; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    static void FinishAnimDieCB(CAnimBlendAssociation *pAnim, void *pData);
    CTaskSimpleDie(const AssocGroupId, const AnimationId, const float, const float);
    CTaskSimpleDie(CAnimBlendHierarchy *, const int32, const float, const float);
    void StartAnim(CPed *pPed);
};

class CTaskSimpleDrown : public CTaskSimpleDie
{
    bool m_bFirstTime;
public:
    virtual ~CTaskSimpleDrown();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleDrown(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_DROWN; }  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_DROWN)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_DROWN, GetTaskType());
    }
    static CTask *CreateTask();
    CTaskSimpleDrown();
};

class CTaskSimpleDieInCar : public CTaskSimpleDie
{
public:
    virtual ~CTaskSimpleDieInCar();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleDieInCar(m_animGroup, m_animID); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_DIE_IN_CAR; }  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_DIE_IN_CAR)
        {
            {
                AssocGroupId value = m_animGroup;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&value, 4);
            }
            {
                AnimationId value = m_animID;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&value, 4);
            }
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_DIE_IN_CAR, GetTaskType());
    }
    static CTask *CreateTask();
    CTaskSimpleDieInCar(const AssocGroupId, const AnimationId);
};

class CTaskComplexDieInCar : public CTaskComplex
{
    eWeaponType m_eMeansOfDeath;
    CTaskTimer m_pauseTimer;
public:
    virtual ~CTaskComplexDieInCar();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexDieInCar(m_eMeansOfDeath); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_DIE_IN_CAR; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        if (iPriority == ABORT_PRIORITY_URGENT || iPriority == ABORT_PRIORITY_IMMEDIATE)
            return m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
        return false;
    }  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_DIE_IN_CAR)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_eMeansOfDeath, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_DIE_IN_CAR, GetTaskType());
    }
    static CTask *CreateTask();
    CTaskComplexDieInCar(const eWeaponType);
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed) const;
    void PreparePedVehicleForPedDeath(CVehicle *pVehicle) const;
};

class CTaskSimpleDrownInCar : public CTaskSimple
{
public:
    virtual ~CTaskSimpleDrownInCar();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleDrownInCar(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_DROWN_IN_CAR; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return false; }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    static void FinishAnimDieCB(CAnimBlendAssociation *, void *);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_DROWN_IN_CAR)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_DROWN_IN_CAR, GetTaskType());
    }
    static CTask *CreateTask();
    CTaskSimpleDrownInCar();
};

class CTaskComplexDie : public CTaskComplex
{
    eWeaponType m_eMeansOfDeath;
    AssocGroupId m_animGroup;
    AnimationId m_animID;
    float m_fBlendDelta;
    float m_fAnimSpeed;
    uint32 m_bBeingKilledByStealth : 1;
    uint32 m_bFallingToDeath : 1;
    uint32 m_bFallToDeathOverRailing : 1;
    int m_iFallToDeathDir;
public:
    CTaskComplexDie(const eWeaponType, const AssocGroupId, const AnimationId, const float, const float, const bool,
                    const bool, const int, const bool);
    virtual ~CTaskComplexDie();
    virtual CTask *Clone() const
    {
        return new CTaskComplexDie(m_eMeansOfDeath, m_animGroup, m_animID, m_fBlendDelta, m_fAnimSpeed,
                                   m_bBeingKilledByStealth, m_bFallingToDeath, m_iFallToDeathDir,
                                   m_bFallToDeathOverRailing);
    }
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_DIE; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_DIE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_eMeansOfDeath, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_animGroup, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_animID, 4);
            {
                float value = m_fBlendDelta;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&value, 4);
            }
            {
                float value = m_fAnimSpeed;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&value, 4);
            }
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iFallToDeathDir, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_DIE, GetTaskType());
    }
    static CTask *CreateTask();
    CTask *CreateSubTask(const int, CPed *) const;
    void SayDeathSample(CPed *pPed) const;
};

class CTaskSimpleDead : public CTaskSimple
{
    int m_iTimeOfDeath;
    uint8 m_bFirstTime : 1;
    uint8 m_bHasDrowned : 1;
    uint8 m_bBloodPuddleCreated : 1;
public:
    CTaskSimpleDead(const int, const bool);
    virtual ~CTaskSimpleDead();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleDead(m_iTimeOfDeath, m_bHasDrowned); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_DEAD; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return true; }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    static float GetMaxBloodPoolRadius();
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_DEAD)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iTimeOfDeath, 4);
            {
                bool value = m_bHasDrowned;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&value, 1);
            }
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_DEAD, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleTired : public CTaskSimple
{
    int m_iDuration;
    CTaskTimer m_timer;
    CAnimBlendAssociation *m_pAnim;
public:
    CTaskSimpleTired(const int);
    virtual ~CTaskSimpleTired();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleTired(m_iDuration); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_TIRED; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_TIRED)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iDuration, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_TIRED, GetTaskType());
    }
    static CTask *CreateTask();
    void StartAnim(CPed *pPed);
};

class CTaskSimpleSitDown : public CTaskSimple
{
    bool8 m_sitOnStep;
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    virtual CTask *Clone() const { return new CTaskSimpleSitDown(m_sitOnStep); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_SIT_DOWN; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    void StartAnim(CPed *pPed);
    static void FinishAnimSitDownCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_SIT_DOWN)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_sitOnStep, 1);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_SIT_DOWN, GetTaskType());
    }
    static CTask *CreateTask();
    CTaskSimpleSitDown(bool8);
    virtual ~CTaskSimpleSitDown();
};

class CTaskSimpleSitIdle : public CTaskSimple
{
    bool8 m_sitOnStep;
    bool m_bIsFinished;
    int m_iDuration;
    CAnimBlendAssociation *m_pAnim;
    CTaskTimer m_timer;
public:
    virtual CTask *Clone() const { return new CTaskSimpleSitIdle(m_iDuration, m_sitOnStep); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_SIT_IDLE; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    void SetTimer(const int iDuration);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_SIT_IDLE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iDuration, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_sitOnStep, 1);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_SIT_IDLE, GetTaskType());
    }
    static CTask *CreateTask();
    CTaskSimpleSitIdle(const int, bool8);
    virtual ~CTaskSimpleSitIdle();  // vtable 0
    void StartAnim(CPed *pPed);
};

class CTaskSimpleStandUp : public CTaskSimple
{
    bool8 m_sitOnStep;
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    virtual CTask *Clone() const { return new CTaskSimpleStandUp(m_sitOnStep); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_STAND_UP; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    void StartAnim(CPed *pPed);
    static void FinishAnimStandUpCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_STAND_UP)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_sitOnStep, 1);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_STAND_UP, GetTaskType());
    }
    static CTask *CreateTask();
    CTaskSimpleStandUp(bool8);
    virtual ~CTaskSimpleStandUp();
};

class CTaskComplexSitDownThenIdleThenStandUp : public CTaskComplex
{
public:
    static const int ms_iDuration;
private:
    int m_iDuration;
    bool8 m_sitOnStep;
    bool8 m_doInstantly;
    bool8 m_animsReferenced;
public:
    CTaskComplexSitDownThenIdleThenStandUp(const int, bool8, bool8);
    virtual ~CTaskComplexSitDownThenIdleThenStandUp();  // vtable 0
    virtual CTask *Clone() const
    {
        return new CTaskComplexSitDownThenIdleThenStandUp(m_iDuration, m_sitOnStep, m_doInstantly);
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_SIT_DOWN_THEN_IDLE_THEN_STAND_UP; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_SIT_DOWN_THEN_IDLE_THEN_STAND_UP)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iDuration, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_sitOnStep, 1);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_doInstantly, 1);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_SIT_DOWN_THEN_IDLE_THEN_STAND_UP, GetTaskType());
    }
    static CTask *CreateTask();
    CTask *CreateSubTask(const int iSubTaskType);
};

class CTaskComplexObserveTrafficLights : public CTaskComplex
{
    CTaskTimer m_timer;
public:
    CTaskComplexObserveTrafficLights();
    virtual ~CTaskComplexObserveTrafficLights();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexObserveTrafficLights(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_OBSERVE_TRAFFIC_LIGHTS; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_OBSERVE_TRAFFIC_LIGHTS)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_OBSERVE_TRAFFIC_LIGHTS, GetTaskType());
    }
    static CTask *CreateTask();
    CTask *CreateSubTask(const int);
};

class CTaskComplexObserveTrafficLightsAndAchieveHeading : public CTaskComplex
{
    int m_iDuration;
    float m_fTargetHeading;
public:
    CTaskComplexObserveTrafficLightsAndAchieveHeading(const int, const float);
    virtual ~CTaskComplexObserveTrafficLightsAndAchieveHeading();  // vtable 0
    virtual CTask *Clone() const
    {
        return new CTaskComplexObserveTrafficLightsAndAchieveHeading(m_iDuration, m_fTargetHeading);
    }  // vtable 2
    virtual int GetTaskType() const
    {
        return CTaskTypes::TASK_COMPLEX_OBSERVE_TRAFFIC_LIGHTS_AND_ACHIEVE_HEADING;
    }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        if (iPriority == ABORT_PRIORITY_URGENT || iPriority == ABORT_PRIORITY_IMMEDIATE)
            return m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
        return false;
    }  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_OBSERVE_TRAFFIC_LIGHTS_AND_ACHIEVE_HEADING)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iDuration, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_fTargetHeading, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_OBSERVE_TRAFFIC_LIGHTS_AND_ACHIEVE_HEADING, GetTaskType());
    }
    static CTask *CreateTask();
    CTask *CreateSubTask(const int iSubTaskType) const;
};

class CTaskComplexCrossRoadLookAndAchieveHeading : public CTaskComplex
{
    int m_iDuration;
    float m_fTargetHeading;
public:
    CTaskComplexCrossRoadLookAndAchieveHeading(const int, const float);
    virtual ~CTaskComplexCrossRoadLookAndAchieveHeading();  // vtable 0
    virtual CTask *Clone() const
    {
        return new CTaskComplexCrossRoadLookAndAchieveHeading(m_iDuration, m_fTargetHeading);
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_CROSS_ROAD_LOOK_AND_ACHIEVE_HEADING; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        if (iPriority == ABORT_PRIORITY_URGENT || iPriority == ABORT_PRIORITY_IMMEDIATE)
            return m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
        return false;
    }  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_CROSS_ROAD_LOOK_AND_ACHIEVE_HEADING)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iDuration, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_fTargetHeading, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_CROSS_ROAD_LOOK_AND_ACHIEVE_HEADING, GetTaskType());
    }
    static CTask *CreateTask();
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed) const;
};

class CTaskSimpleTurn180 : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    CTaskSimpleTurn180();
    virtual ~CTaskSimpleTurn180();
    virtual CTask *Clone() const { return new CTaskSimpleTurn180(); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_TURN_180; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return false; }
    virtual bool ProcessPed(CPed *pPed);
    static void FinishAnimTurn180CB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_TURN_180)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_TURN_180, GetTaskType());
    }
    static CTask *CreateTask();
    void StartAnim(CPed *pPed);
};

class CTaskComplexHitResponse : public CTaskComplex
{
    int m_iHitSide;
public:
    CTaskComplexHitResponse(const int);
    virtual ~CTaskComplexHitResponse();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexHitResponse(m_iHitSide); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_HIT_RESPONSE; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_HIT_RESPONSE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iHitSide, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_HIT_RESPONSE, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskComplexHitByGunResponse : public CTaskComplex
{
    int m_iHitSide;
public:
    CTaskComplexHitByGunResponse(const int);
    virtual ~CTaskComplexHitByGunResponse();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexHitByGunResponse(m_iHitSide); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_HIT_BY_GUN_RESPONSE; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        if (iPriority == ABORT_PRIORITY_URGENT || iPriority == ABORT_PRIORITY_IMMEDIATE)
            return m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
        return false;
    }  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_HIT_BY_GUN_RESPONSE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iHitSide, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_HIT_BY_GUN_RESPONSE, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskComplexSunbathe : public CTaskComplex
{
    bool m_bStartStanding;  // 0xc
    bool m_bBathing;  // 0xd
    bool m_bBeachAnimsReferenced;  // 0xe
    bool m_bSunbatheAnimsReferenced;  // 0xf
    bool m_bAborted;  // 0x10
    CTaskTimer m_BathingTimer;  // 0x14
public:
    enum eSunbatherType
    {
        SUNBATHER_MALE_1,
        SUNBATHER_MALE_2,
        SUNBATHER_FEMALE_1,
        SUNBATHER_FEMALE_2,
        SUNBATHER_FEMALE_3,
    };
private:
    CTaskComplexSunbathe::eSunbatherType m_SunbatherType;  // 0x20
    CAnimBlock *m_pBeachAnimBlock;  // 0x24
    CAnimBlock *m_pSunbatheAnimBlock;  // 0x28
    int32 m_BeachAnimBlockIndex;  // 0x2c
    int32 m_SunbatheAnimBlockIndex;  // 0x30
    CObject *m_pTowel;  // 0x34
public:
    CTaskComplexSunbathe(CObject *, const bool);
    virtual ~CTaskComplexSunbathe();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexSunbathe(m_pTowel, m_bStartStanding); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_SUNBATHE; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    static bool CanSunbathe();
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
    bool ShouldLoadSunbatheAnims();
};

class CTaskComplexUseEffect : public CTaskComplex
{
protected:
    C2dEffect *m_pEffect;
    CEntity *m_pEntity;
    CPedAttractor *m_pAttractor;
    CPed *m_pPed;
    int m_iMoveState;
    bool m_bAbort;
public:
    CTaskComplexUseEffect(C2dEffect *pEffect, CEntity *pEntity);
    virtual ~CTaskComplexUseEffect();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexUseEffect(m_pEffect, m_pEntity); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_EFFECT; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
};

class CTaskComplexUseEffectRunning : public CTaskComplexUseEffect
{
public:
    CTaskComplexUseEffectRunning(C2dEffect *pEffect, CEntity *pEntity)
        : CTaskComplexUseEffect(pEffect, pEntity)
    {
        m_iMoveState = 6;  // PEDMOVE_RUN
    }
    virtual ~CTaskComplexUseEffectRunning() {}  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexUseEffectRunning(m_pEffect, m_pEntity); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_EFFECT_RUNNING; }  // vtable 5
};

class CTaskComplexUseEffectSprinting : public CTaskComplexUseEffect
{
public:
    CTaskComplexUseEffectSprinting(C2dEffect *pEffect, CEntity *pEntity)
        : CTaskComplexUseEffect(pEffect, pEntity)
    {
        m_iMoveState = 7;  // PEDMOVE_SPRINT
    }
    virtual ~CTaskComplexUseEffectSprinting() {}  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexUseEffectSprinting(m_pEffect, m_pEntity); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_EFFECT_SPRINTING; }  // vtable 5
};

class CTaskComplexWaitAtAttractor : public CTaskComplex
{
    CPedAttractor *m_pAttractor;
    int m_iSlot;
public:
    CTaskComplexWaitAtAttractor(CPedAttractor *, const int);
    virtual ~CTaskComplexWaitAtAttractor();
    virtual CTask *Clone() const { return new CTaskComplexWaitAtAttractor(m_pAttractor, m_iSlot); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_WAIT_AT_ATTRACTOR; }
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    int GetQueueSlot() const { return m_iSlot; }
};

class CTaskComplexUseAttractor : public CTaskComplex
{
    CPedAttractor *m_pAttractor;
public:
    CTaskComplexUseAttractor(CPedAttractor *);
    virtual ~CTaskComplexUseAttractor();
    virtual CTask *Clone() const { return new CTaskComplexUseAttractor(m_pAttractor); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_ATTRACTOR; }
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
};

class CTaskComplexWaitForDryWeather : public CTaskComplex
{
public:
    CTaskComplexWaitForDryWeather();
    virtual ~CTaskComplexWaitForDryWeather();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexWaitForDryWeather(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_WAIT_FOR_DRY_WEATHER; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_WAIT_FOR_DRY_WEATHER)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_WAIT_FOR_DRY_WEATHER, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskComplexWaitForBus : public CTaskComplex
{
    CVehicle *m_pBus;
public:
    CTaskComplexWaitForBus();
    virtual ~CTaskComplexWaitForBus();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexWaitForBus(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_WAIT_FOR_BUS; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_WAIT_FOR_BUS)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_WAIT_FOR_BUS, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleWaitForBus : public CTaskSimple
{
public:
    static const float ms_fBoardBusThresholdSpeed;
private:
    CVehicle *m_pBus;
public:
    virtual ~CTaskSimpleWaitForBus();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleWaitForBus(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_WAIT_FOR_BUS; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return true; }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    CVehicle *GetBus() const { return m_pBus; }
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_WAIT_FOR_BUS)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_WAIT_FOR_BUS, GetTaskType());
    }
    static CTask *CreateTask();
    CTaskSimpleWaitForBus();
};

class CTaskSimpleWaitForPizza : public CTaskSimple
{
public:
    static const int ms_iPizzaWaitTime;
private:
    CTaskTimer m_timer;
public:
    CTaskSimpleWaitForPizza();
    virtual ~CTaskSimpleWaitForPizza();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleWaitForPizza(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_WAIT_FOR_PIZZA; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return true; }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_WAIT_FOR_PIZZA)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_WAIT_FOR_PIZZA, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskComplexSequence : public CTaskComplex
{
    int m_iProgress;
    CTask *m_tasks[8];
    int m_iRepeatMode;
    int m_iRepeatProgress;
    bool m_bCanBeEmptied;
    int m_iRefCount;

public:
    CTaskComplexSequence();
    virtual ~CTaskComplexSequence();  // vtable 0
    void Flush();
    // the body is from its inlined copy (CPedGroupDefaultTaskAllocatorChat::AllocateDefaultTasks)
    void SetRepeatMode(const int iRepeatMode) { m_iRepeatMode = iRepeatMode; }
    virtual CTask *Clone() const
    {
        CTaskComplexSequence *pClone = new CTaskComplexSequence();
        int i;
        for (i = 0; i < 8; i++)
        {
            if (m_tasks[i])
                pClone->m_tasks[i] = m_tasks[i]->Clone();
            else
                pClone->m_tasks[i] = NULL;
        }
        pClone->m_iRepeatMode = m_iRepeatMode;
        pClone->m_iProgress = m_iProgress;
        return pClone;
    }  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        return m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
    }  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CTask *CreateFirstSubTask(CPed *pPed, int &iProgress, int &iRepeatProgress);
    CTask *CreateNextSubTask(CPed *pPed, int &iProgress, int &iRepeatProgress);
    bool AddTask(CTask *pTask);
    void AddTask(const int index, CTask *pTask);
    bool Contains(const int iTaskType)
    {
        int i;
        for (i = 0; i < 8; i++)
        {
            if (m_tasks[i] && m_tasks[i]->GetTaskType() == iTaskType)
                return true;
        }
        return false;
    }
    // the body is from its inlined copy (CGroupEventHandler::ComputeResponseLeaderEnteredCar)
    bool IsEmpty() const { return m_tasks[0] == NULL; }
    const CTask *GetTask(const int i) { return m_tasks[i]; }
    void SetCanBeEmptied(const bool bCanBeEmptied)
    {
        if (bCanBeEmptied && 0 == m_iRefCount)
        {
            m_bCanBeEmptied = false;
            Flush();
        }
        else
        {
            m_bCanBeEmptied = bCanBeEmptied;
        }
    }
    void Register() { m_iRefCount++; }
    void DeRegister()
    {
        m_iRefCount--;
        if (0 == m_iRefCount && m_bCanBeEmptied)
        {
            m_bCanBeEmptied = false;
            Flush();
        }
    }
};

class CTaskSequences
{
public:
    static int ms_iActiveSequence;
    static bool ms_bIsOpened[64];
    static CTaskComplexSequence ms_taskSequence[64];
    static void CleanUpForShutdown();
    static void Init();
    static int32 GetAvailableSlot(Bool8 bSequenceForMission);
    static int CountEvents();
    static void Save();
    static void Load();
};

class CTaskComplexBeInGroup : public CTaskComplex
{
    int m_iGroupID;
    bool m_bIsLeader;
    CPed *m_pPed;
    const CTask *m_pTaskMainGroup;
    int m_iTaskMainGroupType;
    const CTask *m_pTaskSecondaryGroup;
    int m_iTaskSecondaryGroupSlot;
public:
    CTaskComplexBeInGroup(const int, const bool);
    virtual ~CTaskComplexBeInGroup();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexBeInGroup(m_iGroupID, m_bIsLeader); }  // vtable 2
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_BE_IN_GROUP; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    int GetGroupID() const { return m_iGroupID; }
    bool IsLeader() const;
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_BE_IN_GROUP)
        {
            {
                int ref = GettPoolPedRef(m_pPed);
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&ref, 4);
            }
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iGroupID, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_bIsLeader, 1);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_BE_IN_GROUP, GetTaskType());
    }
    static CTask *CreateTask();
    CTask *MonitorMainGroupTask(CPed *pPed);
    void MonitorSecondaryGroupTask(CPed *pPed);
};

class CTaskComplexUsePairedAttractor : public CTaskComplex
{
public:
    static const int ms_iUseAttractorAloneTime;
private:
    CPedAttractor *m_pPedAttractor;
    CPed *m_pPartnerPed;
    bool m_bIsLeader;
    const CScriptedEffectPair *m_pCurrentEffectPair;
    int m_iPartnerProgress;
    int m_iSoloProgress;
public:
    CTaskComplexUsePairedAttractor(CPedAttractor *);
    virtual ~CTaskComplexUsePairedAttractor();
    virtual CTask *Clone() const { return new CTaskComplexUsePairedAttractor(m_pPedAttractor); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_PAIRED_ATTRACTOR; }
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
    void SeekPartnership(CPed *pPed);
    void SetPartnership(CPed *pPartnerPed, const bool bIsLeader, const CScriptedEffectPair *pCurrentEffectPair);
    void ClearPartnership();
};

class CTaskComplexAttractorPartnerWait : public CTaskComplex
{
    bool m_bIsLeader;
    const CScriptedEffectPair *m_pCurrentPair;
public:
    CTaskComplexAttractorPartnerWait(const bool, const CScriptedEffectPair *);
    virtual ~CTaskComplexAttractorPartnerWait();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexAttractorPartnerWait(m_bIsLeader, m_pCurrentPair); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_ATTRACTOR_PARTNER_WAIT; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
};

class CTaskComplexUseAttractorPartner : public CTaskComplex
{
    bool m_bIsLeader;
    const CScriptedEffectPair *m_pCurrentPair;
public:
    CTaskComplexUseAttractorPartner(const bool, const CScriptedEffectPair *);
    virtual ~CTaskComplexUseAttractorPartner();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexUseAttractorPartner(m_bIsLeader, m_pCurrentPair); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_ATTRACTOR_PARTNER; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
};

class CTaskComplexUseScriptedAttractor : public CTaskComplex
{
    const CPedAttractor *m_pPedAttractor;
public:
    CTaskComplexUseScriptedAttractor(const CPedAttractor *);
    virtual ~CTaskComplexUseScriptedAttractor();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexUseScriptedAttractor(m_pPedAttractor); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_SCRIPTED_ATTRACTOR; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
};

class CTaskComplexOnFire : public CTaskComplex
{
public:
    static const int ms_iMaxFleeTime;
    static const float ms_fSafeDistance;
    static const float ms_fHealthRate;
    CTaskComplexOnFire();
    virtual ~CTaskComplexOnFire();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexOnFire(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_ON_FIRE; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    static void ComputeFireDamage(CPed *pPed, CPedDamageResponse &damageResponse);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_ON_FIRE)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_ON_FIRE, GetTaskType());
    }
    static CTask *CreateTask();
    CTask *CreateSubTask(const int iSubTaskType) const;
};

class CTaskSimplePlayerOnFire : public CTaskSimple
{
public:
    static const int ms_iOnFireTime;
private:
    CTaskTimer m_timer;
    bool m_bAddedDamageEvent;
public:
    CTaskSimplePlayerOnFire();
    virtual ~CTaskSimplePlayerOnFire();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimplePlayerOnFire(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_PLAYER_ON_FIRE; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return false; }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_PLAYER_ON_FIRE)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_PLAYER_ON_FIRE, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleTogglePedThreatScanner : public CTaskSimple
{
    bool m_bActivatedEverywhere;
    bool m_bActivatedInVehicle;
    bool m_bActivatedDuringScriptCommands;
public:
    CTaskSimpleTogglePedThreatScanner(const bool bActivatedEverywhere, const bool bActivatedInVehicle,
                                      const bool bActivatedDuringScriptCommands)
        : m_bActivatedEverywhere(bActivatedEverywhere),
          m_bActivatedInVehicle(bActivatedInVehicle),
          m_bActivatedDuringScriptCommands(bActivatedDuringScriptCommands)
    {
    }
    virtual ~CTaskSimpleTogglePedThreatScanner() {}  // vtable 0
    virtual CTask *Clone() const
    {
        return new CTaskSimpleTogglePedThreatScanner(m_bActivatedEverywhere, m_bActivatedInVehicle,
                                                     m_bActivatedDuringScriptCommands);
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_TOGGLE_PED_THREAT_SCANNER; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return false; }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_TOGGLE_PED_THREAT_SCANNER)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_bActivatedEverywhere, 1);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_bActivatedInVehicle, 1);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_bActivatedDuringScriptCommands, 1);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_TOGGLE_PED_THREAT_SCANNER, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleTriggerEvent : public CTaskSimple
{
    CEvent *m_pEvent;
public:
    CTaskSimpleTriggerEvent(CEvent *pEvent)
        : m_pEvent(pEvent)
    {
    }
    virtual ~CTaskSimpleTriggerEvent()
    {
        if (m_pEvent)
            delete m_pEvent;
    }  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleTriggerEvent(m_pEvent->Clone()); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_TRIGGER_EVENT; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return false; }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
};

class CTaskSimpleIKChain : public CTaskSimple
{
protected:
    int32 m_time;
    int32 m_blendTime;
    IKChain_c *m_pIKChain;
    int16 m_slotID;
    int16 m_pivotBoneTag;
    int16 m_effectorBoneTag;
    RwV3d m_effectorVec;
    CEntity *m_pEntity;
    int32 m_offsetBoneTag;
    RwV3d m_offsetPos;
    float m_speed;
    bool8 m_nonNullEntity;
    float m_blend;
    int32 m_endTime;
    float m_targetBlend;
    int32 m_targetTime;
    int32 m_isBlendingOut;
public:
    CTaskSimpleIKChain() {}
    CTaskSimpleIKChain(char *, int32, RwV3d, int32, CEntity *, int32, RwV3d, float, int32, int32);
    virtual ~CTaskSimpleIKChain();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_IK_CHAIN; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool8 CreateIKChain(CPed *pPed);
    void BlendOut(int32 blendOutTime);
    IKChain_c *GetIKChain();
};

class CTaskSimpleIKLookAt : public CTaskSimpleIKChain
{
public:
    bool8 m_useTorso;
    int8 m_priority;
    CTaskSimpleIKLookAt(char *, CEntity *, int32, int32, RwV3d, bool8, float, int32, int32);
    virtual ~CTaskSimpleIKLookAt();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_IK_LOOK_AT; }
    virtual bool8 CreateIKChain(CPed *pPed);
    void UpdateLookAtInfo(char *idString, CPed *pPed, CEntity *pEntity, int32 time, int32 offsetBoneTag,
                          RwV3d offsetPos, bool8 useTorso, float speed, int32 blendTime, int32 priority);
    CEntity *GetLookAtEntity();
    CVector GetLookAtOffset();
};

class CTaskSimpleIKPointArm : public CTaskSimpleIKChain
{
    int32 m_armId;
public:
    CTaskSimpleIKPointArm(char *, int32, CEntity *, int32, RwV3d, float, int32);
    virtual ~CTaskSimpleIKPointArm();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_IK_POINT_R_ARM; }
    virtual bool8 CreateIKChain(CPed *pPed);
    void UpdatePointArmInfo(char *idString, CEntity *pEntity, int32 offsetBoneTag, RwV3d offsetPos, float speed,
                            int32 blendTime);
    CEntity *GetPointAtEntity();
};

class CTaskSimpleTriggerLookAt : public CTaskSimple
{
    CEntity *m_pEntity;
    int32 m_time;
    int32 m_offsetBoneTag;
    RwV3d m_offsetPos;
    bool8 m_useTorso;
    float m_speed;
    int32 m_blendTime;
    bool8 m_nonNullEntity;
    int8 m_priority;
public:
    CTaskSimpleTriggerLookAt(CEntity *, int32, int32, RwV3d, bool8, float, int32, int32);
    virtual ~CTaskSimpleTriggerLookAt();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_TRIGGER_LOOK_AT; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_TRIGGER_LOOK_AT)
        {
            {
                int ref = m_pEntity && m_pEntity->GetType() == ENTITY_TYPE_PED ? GettPoolPedRef((CPed *)m_pEntity) : -1;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&ref, 4);
            }
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_time, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_offsetBoneTag, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_offsetPos, 12);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_useTorso, 1);
            {
                float value = m_speed;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&value, 4);
            }
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_blendTime, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_nonNullEntity, 1);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_priority, 1);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_TRIGGER_LOOK_AT, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleClearLookAt : public CTaskSimple
{
public:
    CTaskSimpleClearLookAt();
    virtual ~CTaskSimpleClearLookAt();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleClearLookAt(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_CLEAR_LOOK_AT; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_CLEAR_LOOK_AT)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_CLEAR_LOOK_AT, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleIKManager : public CTaskSimple
{
    CTaskSimpleIKChain *m_pIKChainTasks[4];
    bool8 m_aborting;
public:
    CTaskSimpleIKManager();
    virtual ~CTaskSimpleIKManager();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_IK_MANAGER; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    int32 AddIKChainTask(CTaskSimpleIKChain *pIKChainTask, int32 slotID);
    void RemoveIKChainTask(int32 slotID);
    void BlendOut(int32 slotID, int32 blendOutTime);
    bool8 IsSlotEmpty(int32 slotID);
    CTaskSimpleIKChain *GetTaskAtSlot(int32 slotID);
};

class CTaskComplexUseClosestFreeScriptedAttractor : public CTaskComplex
{
protected:
    int m_iMoveState;
public:
    CTaskComplexUseClosestFreeScriptedAttractor(const bool);
    virtual ~CTaskComplexUseClosestFreeScriptedAttractor();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexUseClosestFreeScriptedAttractor(false); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_CLOSEST_FREE_SCRIPTED_ATTRACTOR; }
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_CLOSEST_FREE_SCRIPTED_ATTRACTOR)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_USE_CLOSEST_FREE_SCRIPTED_ATTRACTOR, GetTaskType());
    }
    static CTask *CreateTask();
    C2dEffect *ComputeClosestFreeScriptedEffect(const CPed &ped) const;
};

class CTaskComplexUseClosestFreeScriptedAttractorRun : public CTaskComplexUseClosestFreeScriptedAttractor
{
public:
    CTaskComplexUseClosestFreeScriptedAttractorRun()
        : CTaskComplexUseClosestFreeScriptedAttractor(false)
    {
        m_iMoveState = 6;  // PEDMOVE_RUN: Ped.h's eMoveState isn't visible here
    }
    virtual ~CTaskComplexUseClosestFreeScriptedAttractorRun();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexUseClosestFreeScriptedAttractorSprint : public CTaskComplexUseClosestFreeScriptedAttractor
{
public:
    CTaskComplexUseClosestFreeScriptedAttractorSprint()
        : CTaskComplexUseClosestFreeScriptedAttractor(false)
    {
        m_iMoveState = 7;  // PEDMOVE_SPRINT
    }
    virtual ~CTaskComplexUseClosestFreeScriptedAttractorSprint();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexUseMobilePhone : public CTaskComplex
{
    int m_iDuration;  // 0xc
    CTaskTimer m_timer;  // 0x10
    bool m_bIsAborting;  // 0x1c
    bool m_bQuit;  // 0x1d
public:
    CTaskComplexUseMobilePhone(const int);
    virtual ~CTaskComplexUseMobilePhone();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexUseMobilePhone(m_iDuration); }  // vtable 2
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void Stop(CPed *pPed);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iDuration, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE, GetTaskType());
    }
    static CTask *CreateTask();
    void RemovePhoneModel(CPed *pPed);
};

class CTaskComplexUseGoggles : public CTaskComplex
{
public:
    CTaskComplexUseGoggles();
    virtual ~CTaskComplexUseGoggles();
    virtual CTask *Clone() const { return new CTaskComplexUseGoggles(); }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_GOGGLES; }
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_GOGGLES)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_USE_GOGGLES, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskComplexInWater : public CTaskComplex
{
public:
    CTaskComplexInWater();
    virtual ~CTaskComplexInWater();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexInWater(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_IN_WATER; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_IN_WATER)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_IN_WATER, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleSetCharDecisionMaker : public CTaskSimple
{
    int m_iDM;

public:
    CTaskSimpleSetCharDecisionMaker(const int iDM)
        : m_iDM(iDM)
    {
    }
    virtual ~CTaskSimpleSetCharDecisionMaker() {}
    virtual CTask *Clone() const { return new CTaskSimpleSetCharDecisionMaker(m_iDM); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_SET_CHAR_DECISION_MAKER; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return false; }
    virtual bool ProcessPed(CPed *pPed);
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_SET_CHAR_DECISION_MAKER)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iDM, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_SET_CHAR_DECISION_MAKER, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskComplexUseSequence : public CTaskComplex
{
    int m_id;
    int m_iProgress1;
    int m_iProgress2;
    int m_iRepeatProgress;
public:
    CTaskComplexUseSequence(const int id);
    virtual ~CTaskComplexUseSequence();  // vtable 0
    virtual CTask *Clone() const
    {
        CTaskComplexUseSequence *pClone = new CTaskComplexUseSequence(m_id);
        pClone->m_iProgress1 = m_iProgress1;
        pClone->m_iProgress2 = m_iProgress2;
        return pClone;
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_SEQUENCE; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    int GetProgress1() const { return m_iProgress1; }
    int GetProgress2() const { return m_iProgress2; }
    void SetProgress(const int iProgress1, const int iProgress2)
    {
        m_iProgress1 = iProgress1;
        m_iProgress2 = iProgress2;
    }
    int GetID() const;
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_SEQUENCE)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_id, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iProgress1, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iProgress2, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_USE_SEQUENCE, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleWaitUntilAreaCodesMatch : public CTaskSimpleStandStill
{
protected:
    CPed *m_pTargetPed;
public:
    CTaskSimpleWaitUntilAreaCodesMatch(CPed *);
    virtual ~CTaskSimpleWaitUntilAreaCodesMatch();  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleWaitUntilAreaCodesMatch(m_pTargetPed); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_WAIT_FOR_MATCHING_AREA_CODES; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        return iPriority == ABORT_PRIORITY_IMMEDIATE;
    }  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_WAIT_FOR_MATCHING_AREA_CODES)
        {
            if (m_pTargetPed)
            {
                int ref = GettPoolPedRef(m_pTargetPed);
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&ref, 4);
            }
            else
            {
                int ref = -1;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&ref, 4);
            }
        }
        else
            ClassSerializeError(CTaskTypes::TASK_WAIT_FOR_MATCHING_AREA_CODES, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleWaitUntilLeaderAreaCodesMatch : public CTaskSimpleWaitUntilAreaCodesMatch
{
    bool m_bGrabbedStartPos;
    CVector m_vStartPos;
    bool m_b;
public:
    // inline: CGroupEventHandler::ComputeResponseLeaderEnterExit inlines the constructor and calls the base
    // destructor
    CTaskSimpleWaitUntilLeaderAreaCodesMatch(CPed *pTargetPed)
        : CTaskSimpleWaitUntilAreaCodesMatch(pTargetPed)
    {
        m_bGrabbedStartPos = false;
        m_b = false;
    }
    virtual ~CTaskSimpleWaitUntilLeaderAreaCodesMatch() {}  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleWaitUntilLeaderAreaCodesMatch(m_pTargetPed); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_WAIT_FOR_MATCHING_LEADER_AREA_CODES; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_WAIT_FOR_MATCHING_LEADER_AREA_CODES)
        {
            if (m_pTargetPed)
            {
                int ref = GettPoolPedRef(m_pTargetPed);
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&ref, 4);
            }
            else
            {
                int ref = -1;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&ref, 4);
            }
        }
        else
            ClassSerializeError(CTaskTypes::TASK_WAIT_FOR_MATCHING_LEADER_AREA_CODES, GetTaskType());
    }
    static CTask *CreateTask();
};

class CScriptedBrainTaskStoreEntry
{
public:
    CPed *m_pPed;
    char m_name[8];
    CTask *m_pTask;
    CScriptedBrainTaskStoreEntry()
        : m_pPed(NULL),
          m_pTask(NULL)
    {
    }
    ~CScriptedBrainTaskStoreEntry() {}
};

class CScriptedBrainTaskStore
{
    static CScriptedBrainTaskStoreEntry ms_entries[48];
public:
    static void Clear(CTask *pTask);
    static void Clear(CPed *pPed);
    static CTask *SetTask(CPed *pPed, CTask *pTask);
    static CTask *GetTask(const CPed *pPed);
};

class CTaskComplexUseScriptedBrain : public CTaskComplex
{
    bool m_bIsAborting;
    char m_name[8];
    CTask *m_pTaskBeingPerformed;
public:
    CTaskComplexUseScriptedBrain(const char *);
    virtual ~CTaskComplexUseScriptedBrain();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexUseScriptedBrain(m_name); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_USE_SCRIPTED_BRAIN; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_SCRIPTED_BRAIN)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(m_name, 8);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_USE_SCRIPTED_BRAIN, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleFinishBrain : public CTaskSimpleNone
{
public:
    CTaskSimpleFinishBrain() {}
    virtual ~CTaskSimpleFinishBrain() {}  // vtable 0
    virtual CTask *Clone() const { return new CTaskSimpleFinishBrain(); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_FINISH_BRAIN; }  // vtable 5
    virtual void Serialize()  // vtable 8
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_FINISH_BRAIN)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_FINISH_BRAIN, GetTaskType());
    }
};
