// Partial: declarations are added as decompiled units need them.
#pragma once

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

// savegame_overlay.cpp
void ClassSerializeError(int expected, int actual);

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

class CTaskSimpleNone : public CTaskSimple
{
public:
    CTaskSimpleNone() {}
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
};

class CTaskSimpleDuckToggle : public CTaskSimple
{
    int m_nToggleType;

public:
    CTaskSimpleDuckToggle(int);
    virtual ~CTaskSimpleDuckToggle();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual void Serialize();
    static CTask *CreateTask();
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
    virtual void Serialize()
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
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleWaitUntilAreaCodesMatch : public CTaskSimpleStandStill
{
protected:
    CPed *m_pTargetPed;
public:
    CTaskSimpleWaitUntilAreaCodesMatch(CPed *);
    virtual ~CTaskSimpleWaitUntilAreaCodesMatch();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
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
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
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
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    static void FinishAnimDieCB(CAnimBlendAssociation *pAnim, void *pData);
private:
    CTaskSimpleDie(const AssocGroupId, const AnimationId, const float, const float);
    CTaskSimpleDie(CAnimBlendHierarchy *, const int32, const float, const float);
    void StartAnim(CPed *pPed);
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
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int, CPed *) const;
    void SayDeathSample(CPed *pPed) const;
};

class CTaskSimpleSitDown : public CTaskSimple
{
    bool8 m_sitOnStep;
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    void StartAnim(CPed *pPed);
    static void FinishAnimSitDownCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    CTaskSimpleSitDown(bool8);
    virtual ~CTaskSimpleSitDown();
};

class CTaskSimpleStandUp : public CTaskSimple
{
    bool8 m_sitOnStep;
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    void StartAnim(CPed *pPed);
    static void FinishAnimStandUpCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    CTaskSimpleStandUp(bool8);
    virtual ~CTaskSimpleStandUp();
};

class CTaskSimpleTurn180 : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    CTaskSimpleTurn180();
    virtual ~CTaskSimpleTurn180();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    static void FinishAnimTurn180CB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    void StartAnim(CPed *pPed);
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
    CTaskSimpleIKChain();
    CTaskSimpleIKChain(char *, int32, RwV3d, int32, CEntity *, int32, RwV3d, float, int32, int32);
    virtual ~CTaskSimpleIKChain();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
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
    virtual int GetTaskType() const;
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
    virtual int GetTaskType() const;
    virtual bool8 CreateIKChain(CPed *pPed);
    void UpdatePointArmInfo(char *idString, CEntity *pEntity, int32 offsetBoneTag, RwV3d offsetPos, float speed,
                            int32 blendTime);
    CEntity *GetPointAtEntity();
};

class CTaskSimpleIKManager : public CTaskSimple
{
    CTaskSimpleIKChain *m_pIKChainTasks[4];
    bool8 m_aborting;
public:
    CTaskSimpleIKManager();
    virtual ~CTaskSimpleIKManager();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    int32 AddIKChainTask(CTaskSimpleIKChain *pIKChainTask, int32 slotID);
    void RemoveIKChainTask(int32 slotID);
    void BlendOut(int32 slotID, int32 blendOutTime);
    bool8 IsSlotEmpty(int32 slotID);
    CTaskSimpleIKChain *GetTaskAtSlot(int32 slotID);
};

class CScriptedBrainTaskStore
{
public:
    static CTask *GetTask(const CPed *pPed);
};

class CTaskComplexBeStill : public CTaskComplex
{
public:
    CTaskComplexBeStill() {}
    virtual ~CTaskComplexBeStill();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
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
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    bool AddTask(CTask *pTask);
    void Flush();
    // the body is from its inlined copy (CGroupEventHandler::ComputeResponseLeaderEnteredCar)
    bool IsEmpty() const { return m_tasks[0] == NULL; }
    // the body is from its inlined copy (CPedGroupDefaultTaskAllocatorChat::AllocateDefaultTasks)
    void SetRepeatMode(const int iRepeatMode) { m_iRepeatMode = iRepeatMode; }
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
    virtual CTask *Clone() const;  // vtable 2
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    int GetGroupID() const { return m_iGroupID; }
    bool IsLeader() const;
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *MonitorMainGroupTask(CPed *pPed);
    void MonitorSecondaryGroupTask(CPed *pPed);
};

class CTaskComplexWaitAtAttractor : public CTaskComplex
{
    CPedAttractor *m_pAttractor;
    int m_iSlot;
public:
    CTaskComplexWaitAtAttractor(CPedAttractor *, const int);
    virtual ~CTaskComplexWaitAtAttractor();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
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
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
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
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
private:
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed);
    void SeekPartnership(CPed *pPed);
    void SetPartnership(CPed *pPartnerPed, const bool bIsLeader, const CScriptedEffectPair *pCurrentEffectPair);
    void ClearPartnership();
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
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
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
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    static float GetMaxBloodPoolRadius();
    virtual void Serialize();  // vtable 8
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
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    void StartAnim(CPed *pPed);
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

class CTaskSimpleSetStayInSamePlace : public CTaskSimple
{
    bool m_bStayInSamePlace;
public:
    CTaskSimpleSetStayInSamePlace(const bool bStayInSamePlace);
    virtual ~CTaskSimpleSetStayInSamePlace();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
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
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    static bool CanSunbathe();
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
private:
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
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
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
    virtual void Serialize()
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
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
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
    virtual CTask *Clone() const;  // vtable 2
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void Stop(CPed *pPed);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    void RemovePhoneModel(CPed *pPed);
};

class CTaskComplexUseGoggles : public CTaskComplex
{
public:
    CTaskComplexUseGoggles();
    virtual ~CTaskComplexUseGoggles();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual void Serialize();
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    static CTask *CreateTask();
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
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexOnFire : public CTaskComplex
{
public:
    static const int ms_iMaxFleeTime;
    static const float ms_fSafeDistance;
    static const float ms_fHealthRate;
    CTaskComplexOnFire();
    virtual ~CTaskComplexOnFire();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    static void ComputeFireDamage(CPed *pPed, CPedDamageResponse &damageResponse);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType) const;
};

class CTaskComplexInWater : public CTaskComplex
{
public:
    CTaskComplexInWater();
    virtual ~CTaskComplexInWater();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleOnEscalator : public CTaskSimpleStandStill
{
public:
    CTaskSimpleOnEscalator()
        : CTaskSimpleStandStill(0, true, false, 8.0f)
    {
    }
    virtual ~CTaskSimpleOnEscalator();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexUseClosestFreeScriptedAttractor : public CTaskComplex
{
protected:
    int m_iMoveState;
public:
    CTaskComplexUseClosestFreeScriptedAttractor(const bool);
    virtual ~CTaskComplexUseClosestFreeScriptedAttractor();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
private:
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

class CTaskComplexHitResponse : public CTaskComplex
{
    int m_iHitSide;
public:
    CTaskComplexHitResponse(const int);
    virtual ~CTaskComplexHitResponse();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};
