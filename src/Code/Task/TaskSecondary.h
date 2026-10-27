// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Maths/Vector2D.h"
#include "../Animation/AnimManagerData.h"
#include "../Animation/AnimBlendAssociation.h"
#include "Task.h"
#include "TaskTimer.h"
#include "TaskTypes.h"
#include "../Peds/Ped.h"
#include "../SaveLoad/GenericGameStorage.h"

// savegame_overlay.cpp
void ClassSerializeError(int expected, int actual);

class CAccident;
class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlock;
class CEntity;
class CPed;
class CTaskUtilityLineUpPedWithCar;
class CVehicle;

class CTaskSimpleHoldEntity : public CTaskSimple
{
public:
    static int m_nPutDownTimer;
protected:
    CEntity *m_pHoldEntity;
    CVector m_vecAttachOffset;
    uint8 m_nBoneId;
    uint8 m_nOrientateFlags;
    float m_fHeadingOffset;
    AnimationId m_nAnimId;
    AssocGroupId m_nAnimGroup;
    int32 m_nAnimFlags;
    CAnimBlock *m_pAnimBlock;
    CAnimBlendHierarchy *m_pAnimHierarchy;
private:
    bool m_bIsFinished;
    bool m_bIsFirstTime;
    bool m_bDontDropWhenAnimDone;
    CAnimBlendAssociation *m_pAnim;
public:
    CTaskSimpleHoldEntity(CEntity *, const CVector *, uint8, uint8, AnimationId, AssocGroupId, bool);
    CTaskSimpleHoldEntity(CEntity *, const CVector *, uint8, uint8, const char *, const char *, int32);
    CTaskSimpleHoldEntity(CEntity *, const CVector *, uint8, uint8, CAnimBlock *, CAnimBlendHierarchy *, int32);
    virtual ~CTaskSimpleHoldEntity();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual bool SetPedPosition(CPed *pPed);
    void ReleaseEntity();
    void DropEntity(CPed *pPed, bool bAtSpeed);
    void PlayAnim(AnimationId nAnimId, AssocGroupId nAnimGroup);
    static void FinishAnimHoldEntityCB(CAnimBlendAssociation *pAnim, void *pData);
    CEntity *GetEntityBeingHeld() { return m_pHoldEntity; }
    bool GetIsAnimPlaying();
    bool GetIsFinished();
    bool CanThrowEntity();
    uint8 GetBoneId();
    void ChoosePutDownHeight(CPed *pPed);
private:
    void StartAnim(CPed *pPed);
};

class CTaskSimpleSay : public CTaskSimple
{
    int m_iSayID;
    int m_iSayDuration;
    CTaskTimer m_timer;
public:
    CTaskSimpleSay(const int iSayID, const int iSayDuration)
        : m_iSayID(iSayID),
          m_iSayDuration(iSayDuration)
    {
    }
    virtual ~CTaskSimpleSay() {}
    virtual CTask *Clone() const { return new CTaskSimpleSay(m_iSayID, m_iSayDuration); }
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_SAY; }
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent) { return true; }
    virtual bool ProcessPed(CPed *pPed)
    {
        if (!m_timer.IsSet())
            m_timer.Set(CTimer::GetTimeInMilliseconds(), m_iSayDuration);
        pPed->Say(m_iSayID, 0, 1.0f, false, false, false);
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
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_SAY)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iSayID, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iSayDuration, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_SAY, GetTaskType());
    }
    static CTask *CreateTask();
};

class CTaskSimpleShakeFist : public CTaskSimple
{
    bool m_bIsFinished;
    CAnimBlendAssociation *m_pAnim;
public:
    CTaskSimpleShakeFist();
    virtual ~CTaskSimpleShakeFist();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    static void FinishAnimShakeFistCB(CAnimBlendAssociation *pAnim, void *pData);
    virtual void Serialize();
    static CTask *CreateTask();
private:
    void StartAnim(CPed *pPed);
};

class CTaskComplexFacial : public CTaskComplex
{
protected:
    bool8 m_chews;
    bool8 m_talkingLastFrame;
    bool8 m_stopAll;
    int32 m_request;
    int32 m_requestTime;
    int32 m_request2;
    int32 m_request2Time;

public:
    CTaskComplexFacial();
    virtual ~CTaskComplexFacial();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual void Serialize();
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    void SetRequest(int32 type, int32 time, int32 type2, int32 time2);
    void StopAll();
    static CTask *CreateTask();

protected:
    CTask *CreateSubTask(const int) const;
};

class CTaskSimpleAffectSecondaryBehaviour : public CTaskSimple
{
    bool m_bAdd;
    int m_iType;
    CTask *m_pTask;
public:
    CTaskSimpleAffectSecondaryBehaviour(const bool, const int, CTask *);
    virtual ~CTaskSimpleAffectSecondaryBehaviour();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
};

enum eDuckControlTypes
{
    DUCK_STANDALONE,
    DUCK_STANDALONE_WEAPON_CROUCH,
    DUCK_TASK_CONTROLLED,
    DUCK_ANIM_CONTROLLED,
    DUCK_SCRIPT_CONTROLLED,
};

class CTaskSimpleDuck : public CTaskSimple
{
public:
    static const uint16 ms_nLengthOfDuck;
protected:
    uint32 m_nStartTime;
    uint16 m_nLengthOfDuck;
    int16 m_nShotWhizzingCounter;
    CAnimBlendAssociation *m_pDuckAnim;
    CAnimBlendAssociation *m_pMoveAnim;
private:
    bool m_bIsFinished;
    bool m_bIsAborting;
    bool m_bNeedToSetDuckFlag;
    bool m_bIsInControl;
    CVector2D m_vecMoveCommand;
    uint8 m_nDuckControlType;
    uint8 m_nCountDownFrames;
public:
    CTaskSimpleDuck(uint8, uint16, int16);
    virtual ~CTaskSimpleDuck();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const;
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);
    virtual bool ProcessPed(CPed *pPed);
    virtual void Serialize();
    static CTask *CreateTask();
};

class CTaskComplexGoPickUpEntity : public CTaskComplex
{
    CEntity *m_pHoldEntity;
    CVector m_vecAttachOffset;
    CVector m_vecGoTargetOffset;
    uint32 m_nStartTime;
    static uint32 MAX_GOTO_TIME;
    static uint32 MAX_PICKUP_TIME;
    AssocGroupId m_nAnimGroup;
    bool m_bAnimsReferenced;
public:
    CTaskComplexGoPickUpEntity(CEntity *, AssocGroupId);
    virtual ~CTaskComplexGoPickUpEntity();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CEntity *GetEntityBeingHeld();
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};
