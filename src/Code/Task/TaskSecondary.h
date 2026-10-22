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
    CEntity *GetEntityBeingHeld();
    bool GetIsAnimPlaying();
    bool GetIsFinished();
    bool CanThrowEntity();
    uint8 GetBoneId();
    void ChoosePutDownHeight(CPed *pPed);
private:
    void StartAnim(CPed *pPed);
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
