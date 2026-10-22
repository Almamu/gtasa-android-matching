// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Animation/AnimManagerData.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "Task.h"
#include "TaskTimer.h"

class CEntity;
class CEvent;
class CPed;
class CPedGroup;
class CTask;

class CTaskComplexGangLeader : public CTaskComplex
{
    CPedGroup *m_pPedGroup;
    CTaskTimer m_wanderTimer;
    CTaskTimer m_scanTimer;
    CTaskTimer m_exhaleTimer;
    bool8 m_animsReferenced;
public:
    CTaskComplexGangLeader(CPedGroup *);
    virtual ~CTaskComplexGangLeader();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void ScanForStuff(CPed *pPed);  // vtable 13
    static AnimationId GetRandomGangAmbientAnim(CPed *pPed, CEntity *objectBeingHeld);
    static AnimationId GetDrinkAnim(CPed *pPed);
    static AnimationId GetSmokeAnim(CPed *pPed);
    static bool8 ShouldLoadGangAnims();
    static void DoGangAbuseSpeech(CPed *pPed1, CPed *pPed2);
    static void DoGangAttackSpeech(CPed *pPed1, CPed *pPed2);
    static CPed *TryToPassObject(CPed *pPed, CPedGroup *pPedGroup);
};

class CTaskSimpleDoHandSignal : public CTaskSimple
{
    bool8 m_initialised;
public:
    CTaskSimpleDoHandSignal();
    virtual ~CTaskSimpleDoHandSignal();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual int GetTaskType() const;  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
};

class CTaskComplexSignalAtPed : public CTaskComplex
{
    CPed *m_pPed;
    int32 m_initialPause;
    bool8 m_playAnimAtEnd;
    bool8 m_animsReferenced;
public:
    CTaskComplexSignalAtPed(CPed *pPed, int32 initialPause, bool8 playAnimAtEnd);
    virtual ~CTaskComplexSignalAtPed();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
};
