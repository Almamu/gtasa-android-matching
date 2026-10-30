#pragma once

#include "../Animation/AnimManagerData.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "Task.h"
#include "TaskTimer.h"
#include "TaskTypes.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../SaveLoad/GenericGameStorage.h"

class CAnimBlendAssociation;
class CAnimBlendHierarchy;
#include <string.h>

class CAnimNameDescriptor;
class CEvent;
class CHandObject;
class CPed;
class CTask;

// not in the DWARF (the original's declaration isn't known): the tasks' Serialize calls it on a type mismatch
void ClassSerializeError(int expected, int actual);

class CAnimNameDescriptor
{
    char m_animName[24];
    char m_animGroupName[16];
public:
    CAnimNameDescriptor()
    {
        m_animName[0] = 0;
        m_animGroupName[0] = 0;
    }
    CAnimNameDescriptor(const char *pAnimName, const char *pAnimGroupName)
    {
        strcpy(m_animName, pAnimName);
        strcpy(m_animGroupName, pAnimGroupName);
    }
    CAnimNameDescriptor(const CAnimNameDescriptor &src) { From(src); }
    // inline: the original has no out-of-line copy and script10.cpp's users call none
    ~CAnimNameDescriptor() {}
    CAnimNameDescriptor &operator=(const CAnimNameDescriptor &src)
    {
        strcpy(m_animName, src.m_animName);
        strcpy(m_animGroupName, src.m_animGroupName);
        return *this;
    }
    bool operator==(const CAnimNameDescriptor &src) const
    {
        return strcmp(m_animName, src.m_animName) == 0 && strcmp(m_animGroupName, src.m_animGroupName) == 0;
    }
    bool operator!=(const CAnimNameDescriptor &src) const { return !(*this == src); }
    void Clear();
    bool IsEmpty() const { return m_animName[0] == 0; }
    const char *GetName() const { return m_animName; }
    const char *GetGroupName() const { return m_animGroupName; }
private:
    void From(const CAnimNameDescriptor &src)
    {
        strcpy(m_animName, src.m_animName);
        strcpy(m_animGroupName, src.m_animGroupName);
    }
};

class CDefaultAnimCallback
{
public:
    CDefaultAnimCallback();
    ~CDefaultAnimCallback();
    // inline (TaskAnims.h:95); the original keeps this unit's copy
    static void DefaultAnimCB(CAnimBlendAssociation *pAnim, void *pData) {}
};

class CTaskSimpleAnim : public CTaskSimple
{
protected:
    CAnimBlendAssociation *m_pAnim;
    uint8 m_bIsFinished : 1;
    uint8 m_bDontInterrupt : 1;
    uint8 m_bHoldLastFrame : 1;
    uint8 m_bDontBlendOut : 1;
    uint8 m_bRunInSequence : 1;
    uint8 m_bOffsetAtEnd : 1;
    uint8 m_bOffsetAvailable : 1;
public:
    CTaskSimpleAnim(const bool);
    virtual ~CTaskSimpleAnim();  // vtable 0
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    static void FinishRunAnimCB(CAnimBlendAssociation *pAnim, void *pData);
};

class CTaskSimpleRunAnim : public CTaskSimpleAnim
{
protected:
    AssocGroupId m_animGroup;
    AnimationId m_animID;
    float m_fBlendDelta;
    uint16 m_iTaskType;
public:
    CTaskSimpleRunAnim(const AssocGroupId, const AnimationId, const float, const bool);
    CTaskSimpleRunAnim(const AssocGroupId, const AnimationId, const float, const int, const char *, const bool);
    virtual CTask *Clone() const
    {
        return new CTaskSimpleRunAnim(m_animGroup, m_animID, m_fBlendDelta, m_bHoldLastFrame);
    }  // vtable 2
    virtual int GetTaskType() const { return m_iTaskType; }  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
protected:
    void StartAnim(CPed *pPed);
};

class CTaskSimpleRunNamedAnim : public CTaskSimpleAnim
{
protected:
    char m_animName[24];
    char m_animGroupName[16];
    float m_fBlendDelta;
    CAnimBlendHierarchy *m_pAnimHierarchy;
    int m_iTime;
    CTaskTimer m_timer;
    CVector m_offsetAtEnd;
    int32 m_flags;
    int16 m_animID;
public:
    // explicit (unlike its siblings): its vtable and inline virtuals come first in TaskAnims.o, as in the original
    virtual ~CTaskSimpleRunNamedAnim() {}
    CTaskSimpleRunNamedAnim(const char *, const char *, const int32, const float, const int, const bool, const bool,
                            const bool, const bool);
    virtual CTask *Clone() const
    {
        return new CTaskSimpleRunNamedAnim(m_animName, m_animGroupName, m_flags, m_fBlendDelta, m_iTime,
                                           m_bDontInterrupt, m_bRunInSequence, m_bOffsetAtEnd, m_bHoldLastFrame);
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_NAMED_ANIM; }  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    bool GetIsDontInterrupt() { return m_bDontInterrupt; }
    float GetBlendDelta();
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (CTaskTypes::TASK_SIMPLE_NAMED_ANIM == GetTaskType())
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(m_animName, 24);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(m_animGroupName, 16);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_flags, 4);
            {
                float tmp = m_fBlendDelta;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&tmp, 4);
            }
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iTime, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_NAMED_ANIM, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
protected:
    void StartAnim(CPed *pPed);
    void OffsetPedPosition(CPed *pPed);
    static void FinishRunAnimMovePedCB(CAnimBlendAssociation *pAnim, void *pData);
    CTaskSimpleRunNamedAnim()
        : CTaskSimpleAnim(false)
    {
    }
};

class CTaskSimpleRunTimedAnim : public CTaskSimpleAnim
{
protected:
    AssocGroupId m_animGroup;
    AnimationId m_animID;
    float m_fBlendDelta;
    float m_fBlendOutDelta;
    int m_iDuration;
    CTaskTimer m_timer;
    uint16 m_iTaskType;
public:
    CTaskSimpleRunTimedAnim(const AssocGroupId, const AnimationId, const float, const float, const int, const bool);
    CTaskSimpleRunTimedAnim(const AssocGroupId, const AnimationId, const float, const float, const int, const int,
                            const char *, const bool);
    virtual CTask *Clone() const
    {
        return new CTaskSimpleRunTimedAnim(m_animGroup, m_animID, m_fBlendDelta, m_fBlendOutDelta, m_iDuration,
                                           m_bHoldLastFrame);
    }  // vtable 2
    virtual int GetTaskType() const { return m_iTaskType; }  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (m_iTaskType == GetTaskType())
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_animGroup, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_animID, 4);
            {
                float tmp = m_fBlendDelta;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&tmp, 4);
            }
            {
                float tmp = m_fBlendOutDelta;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&tmp, 4);
            }
        }
        else
            ClassSerializeError(m_iTaskType, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
protected:
    void StartAnim(CPed *pPed);
};

class CTaskSimpleRunAnimLoopedMiddle : public CTaskSimpleAnim
{
protected:
    AssocGroupId m_animGroup;
    AnimationId m_animID;
    int32 m_flags;
    char m_animName[24];
    char m_animGroupName[16];
    CAnimBlendHierarchy *m_pAnimHierarchy;
    float m_fBlendDelta;
    float m_loopStartRatio;
    float m_loopEndRatio;
    float m_loopStartTime;
    float m_loopEndTime;
    int32 m_loopTime;
    CTaskTimer m_timer;
    uint16 m_iTaskType;
public:
    CTaskSimpleRunAnimLoopedMiddle(const AssocGroupId, const AnimationId, const float, float, float, int32, const bool);
    CTaskSimpleRunAnimLoopedMiddle(const char *, const char *, const int32, const float, float, float, int32,
                                   const bool);
    virtual CTask *Clone() const
    {
        if (m_pAnimHierarchy)
            return new CTaskSimpleRunAnimLoopedMiddle(m_animName, m_animGroupName, m_flags, m_fBlendDelta,
                                                      m_loopStartRatio, m_loopEndRatio, m_loopTime, m_bHoldLastFrame);
        else
            return new CTaskSimpleRunAnimLoopedMiddle(m_animGroup, m_animID, m_fBlendDelta, m_loopStartRatio,
                                                      m_loopEndRatio, m_loopTime, m_bHoldLastFrame);
    }  // vtable 2
    virtual int GetTaskType() const { return m_iTaskType; }  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
protected:
    void StartAnim(CPed *pPed);
};

class CTaskSimpleHitFromFront : public CTaskSimpleRunAnim
{
public:
    // inline: CTaskComplexHit(ByGun)Response::CreateFirstSubTask inlines it
    CTaskSimpleHitFromFront()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HIT_FRONT, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_FRONT, "HitFromFront",
                             false)
    {
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHitFromBack : public CTaskSimpleRunAnim
{
public:
    // inline: CTaskComplexHit(ByGun)Response::CreateFirstSubTask inlines it
    CTaskSimpleHitFromBack()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HIT_BACK, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_BACK, "HitFromBack",
                             false)
    {
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHitFromBehind : public CTaskSimpleRunAnim
{
public:
    CTaskSimpleHitFromBehind()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HIT_BEHIND, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_BEHIND,
                             "HitFromBehind", false)
    {
    }
    virtual CTask *Clone() const { return new CTaskSimpleHitFromBehind(); }  // vtable 2
    virtual bool IsInterruptable(const CPed *) const { return false; }  // vtable 11
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_HIT_BEHIND)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_HIT_BEHIND, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHitFromLeft : public CTaskSimpleRunAnim
{
public:
    // inline: CTaskComplexHit(ByGun)Response::CreateFirstSubTask inlines it
    CTaskSimpleHitFromLeft()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HIT_LEFT, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_LEFT, "HitFromLeft",
                             false)
    {
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHitFromRight : public CTaskSimpleRunAnim
{
public:
    // inline: CTaskComplexHit(ByGun)Response::CreateFirstSubTask inlines it
    CTaskSimpleHitFromRight()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HIT_RIGHT, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_RIGHT, "HitFromRight",
                             false)
    {
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHitByGunFromFront : public CTaskSimpleRunAnim
{
public:
    // inline: CTaskComplexHit(ByGun)Response::CreateFirstSubTask inlines it
    CTaskSimpleHitByGunFromFront()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HITBYGUN_FRONT, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_BY_GUN_FRONT,
                             "HitByGunFromFront", false)
    {
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHitByGunFromRear : public CTaskSimpleRunAnim
{
public:
    // inline: CTaskComplexHit(ByGun)Response::CreateFirstSubTask inlines it
    CTaskSimpleHitByGunFromRear()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HITBYGUN_BACK, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_BY_GUN_BACK,
                             "HitByGunFromRear", false)
    {
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHitByGunFromLeft : public CTaskSimpleRunAnim
{
public:
    // inline: CTaskComplexHit(ByGun)Response::CreateFirstSubTask inlines it
    CTaskSimpleHitByGunFromLeft()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HITBYGUN_LEFT, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_BY_GUN_LEFT,
                             "HitByGunFromLeft", false)
    {
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHitByGunFromRight : public CTaskSimpleRunAnim
{
public:
    // inline: CTaskComplexHit(ByGun)Response::CreateFirstSubTask inlines it
    CTaskSimpleHitByGunFromRight()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HITBYGUN_RIGHT, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_BY_GUN_RIGHT,
                             "HitByGunFromRight", false)
    {
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHitWall : public CTaskSimpleRunAnim
{
public:
    CTaskSimpleHitWall()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HIT_WALL, 4.0f, CTaskTypes::TASK_SIMPLE_HIT_WALL, "HitWall", false)
    {
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleCower : public CTaskSimpleRunAnim
{
public:
    CTaskSimpleCower()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_HANDSCOWER, 4.0f, CTaskTypes::TASK_SIMPLE_COWER, "Cower", false)
    {
    }
    virtual CTask *Clone() const { return new CTaskSimpleCower(); }  // vtable 2
    virtual bool IsInterruptable(const CPed *) const { return false; }  // vtable 11
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_COWER)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_COWER, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHailTaxi : public CTaskSimpleRunAnim
{
public:
    CTaskSimpleHailTaxi();
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleScratchHead : public CTaskSimpleRunAnim
{
public:
    CTaskSimpleScratchHead()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_XPRESS_SCRATCH, 4.0f, CTaskTypes::TASK_SIMPLE_SCRATCH_HEAD,
                             "ScratchHead", false)
    {
    }
    virtual CTask *Clone() const { return new CTaskSimpleScratchHead(); }  // vtable 2
    virtual bool IsInterruptable(const CPed *) const { return false; }  // vtable 11
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_SCRATCH_HEAD)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_SCRATCH_HEAD, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleUseAtm : public CTaskSimpleRunAnim
{
public:
    CTaskSimpleUseAtm()
        : CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_ATM, 4.0f, CTaskTypes::TASK_SIMPLE_USE_ATM, "UseAtm", false)
    {
    }
    virtual CTask *Clone() const { return new CTaskSimpleUseAtm(); }  // vtable 2
    virtual bool IsInterruptable(const CPed *) const { return false; }  // vtable 11
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_USE_ATM)
        {
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_USE_ATM, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleAbseil : public CTaskSimpleRunAnim
{
public:
    CTaskSimpleAbseil();
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHandsUp : public CTaskSimpleRunTimedAnim
{
public:
    CTaskSimpleHandsUp(const int iDuration)
        : CTaskSimpleRunTimedAnim(ANIM_STD_PED, ANIM_STD_HANDSUP, 4.0f, -4.0f, iDuration,
                                  CTaskTypes::TASK_SIMPLE_HANDS_UP, "HandsUp", false)
    {
    }
    virtual CTask *Clone() const { return new CTaskSimpleHandsUp(m_iDuration); }  // vtable 2
    virtual bool IsInterruptable(const CPed *) const { return false; }  // vtable 11
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_HANDS_UP)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iDuration, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_HANDS_UP, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleChat : public CTaskSimpleRunTimedAnim
{
public:
    CTaskSimpleChat(const int);
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleHailTaxiAndPause : public CTaskSimpleRunTimedAnim
{
public:
    CTaskSimpleHailTaxiAndPause(const int);
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleLookAbout : public CTaskSimpleRunTimedAnim
{
public:
    CTaskSimpleLookAbout(const int iDuration)
        : CTaskSimpleRunTimedAnim(ANIM_STD_PED, ANIM_STD_IDLE_HBHB, 4.0f, -4.0f, iDuration,
                                  CTaskTypes::TASK_SIMPLE_LOOK_ABOUT, "LookAbout", false)
    {
    }
    virtual CTask *Clone() const { return new CTaskSimpleLookAbout(m_iDuration); }  // vtable 2
    virtual bool IsInterruptable(const CPed *) const { return false; }  // vtable 11
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (GetTaskType() == CTaskTypes::TASK_SIMPLE_LOOK_ABOUT)
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_iDuration, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_LOOK_ABOUT, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimpleDetonate : public CTaskSimpleRunTimedAnim
{
public:
    CTaskSimpleDetonate(const int);
    virtual CTask *Clone() const;  // vtable 2
    virtual bool IsInterruptable(const CPed *) const;  // vtable 11
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimplePlayHandSignalAnim : public CTaskSimpleAnim
{
    AnimationId m_animId;
    float m_fBlendDelta;
    bool m_useFatHands;
    CHandObject *m_pLeftHand;
    CHandObject *m_pRightHand;
public:
    CTaskSimplePlayHandSignalAnim(const AnimationId, const float, bool8, const bool);
    virtual ~CTaskSimplePlayHandSignalAnim();  // vtable 0
    virtual CTask *Clone() const
    {
        return new CTaskSimplePlayHandSignalAnim(m_animId, m_fBlendDelta, m_useFatHands, m_bHoldLastFrame);
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_SIMPLE_HANDSIGNAL_ANIM; }  // vtable 5
    virtual bool ProcessPed(CPed *pPed);  // vtable 9
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (CTaskTypes::TASK_SIMPLE_HANDSIGNAL_ANIM == GetTaskType())
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_animId, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_fBlendDelta, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_useFatHands, 1);
            {
                bool tmp = m_bHoldLastFrame;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&tmp, 1);
            }
        }
        else
            ClassSerializeError(CTaskTypes::TASK_SIMPLE_HANDSIGNAL_ANIM, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
private:
    void StartAnim(CPed *pPed);
};

class CTaskComplexPlayHandSignalAnim : public CTaskComplex
{
    AnimationId m_animId;
    float m_fBlendDelta;
    uint8 m_referencedLeft : 1;
    uint8 m_referencedRight : 1;
    uint8 m_referencedAnims : 1;
    uint8 m_useFatHands : 1;
    static int32 ms_animBlock;
public:
    CTaskComplexPlayHandSignalAnim(const AnimationId, const float);
    virtual ~CTaskComplexPlayHandSignalAnim();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexPlayHandSignalAnim(m_animId, m_fBlendDelta); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_HANDSIGNAL_ANIM; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize()
    {
        {
            int taskType = GetTaskType();
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&taskType, 4);
        }
        if (CTaskTypes::TASK_COMPLEX_HANDSIGNAL_ANIM == GetTaskType())
        {
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_animId, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_fBlendDelta, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_HANDSIGNAL_ANIM, GetTaskType());
    }  // vtable 8
    static CTask *CreateTask();
private:
    CTask *CreateSubTask(const int iSubTaskType);
    AnimationId GetAnimIdForPed(CPed *pPed);
    bool8 UseFatHands(CPed *pPed);
};
