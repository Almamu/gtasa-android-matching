// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Animation/AnimManagerData.h"
#include "../Animation/AnimBlendAssociation.h"
#include "Task.h"
#include "TaskTimer.h"

class CAccident;
class CAnimBlendAssociation;
class CAnimBlendHierarchy;
class CAnimBlock;
class CEntity;
class CPed;
class CTaskUtilityLineUpPedWithCar;
class CVehicle;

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
