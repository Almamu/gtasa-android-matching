#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Maths/Vector2D.h"
#include "../Core/Entity.h"
#include "../Peds/Ped.h"
#include "Task.h"
#include "TaskTimer.h"

class CEntity;
class CEntitySeekPosCalculator;
class CEntitySeekPosCalculatorFixedPos;
class CEntitySeekPosCalculatorRadiusAngleOffset;
class CEntitySeekPosCalculatorStandard;
class CEntitySeekPosCalculatorXYOffset;
class CEvent;
class CFollowLeaderOffSets;
class CPed;
class CPedGroup;
class CPointRoute;
class CTask;
class CVector;
class CVector2D;

class CEntitySeekPosCalculator
{
public:
    CEntitySeekPosCalculator() {}
    ~CEntitySeekPosCalculator() {}
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const;  // vtable 0
    static int GetSeekType();
};

class CEntitySeekPosCalculatorStandard : public CEntitySeekPosCalculator
{
public:
    CEntitySeekPosCalculatorStandard();
    ~CEntitySeekPosCalculatorStandard();
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const;  // vtable 0
    static int GetSeekType();
};

class CEntitySeekPosCalculatorRadiusAngleOffset : public CEntitySeekPosCalculator
{
    float m_fRadius;
    float m_fAngle;
public:
    CEntitySeekPosCalculatorRadiusAngleOffset();
    CEntitySeekPosCalculatorRadiusAngleOffset(const float, const float);
    ~CEntitySeekPosCalculatorRadiusAngleOffset();
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const;  // vtable 0
    static int GetSeekType();
};

class CEntitySeekPosCalculatorXYOffset : public CEntitySeekPosCalculator
{
    CVector m_vOffset;
public:
    CEntitySeekPosCalculatorXYOffset()
        : m_vOffset(0.0f, 0.0f, 0.0f)
    {
    }
    CEntitySeekPosCalculatorXYOffset(const CVector &vOffset)
        : m_vOffset(vOffset)
    {
    }
    ~CEntitySeekPosCalculatorXYOffset() {}
    void SetOffset(CVector offset) { m_vOffset = offset; }
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const;  // vtable 0
    static int GetSeekType();
};

class CEntitySeekPosCalculatorEntitySurface : public CEntitySeekPosCalculator
{
public:
    CEntitySeekPosCalculatorEntitySurface();
    ~CEntitySeekPosCalculatorEntitySurface();
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const;  // vtable 0
    static int GetSeekType();
};

class CEntitySeekPosCalculatorVehicleId : public CEntitySeekPosCalculator
{
    int32 m_posId;
public:
    CEntitySeekPosCalculatorVehicleId();
    CEntitySeekPosCalculatorVehicleId(int32);
    ~CEntitySeekPosCalculatorVehicleId();
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const;  // vtable 0
    static int GetSeekType();
};

class CEntitySeekPosCalculatorDriving : public CEntitySeekPosCalculator
{
    CVector m_vOffset;
public:
    CEntitySeekPosCalculatorDriving();
    ~CEntitySeekPosCalculatorDriving();
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const;  // vtable 0
    static int GetSeekType();
};

class CEntitySeekPosCalculatorFixedPos : public CEntitySeekPosCalculator
{
    CVector m_vecPos;
public:
    CEntitySeekPosCalculatorFixedPos();
    CEntitySeekPosCalculatorFixedPos(const CVector &);
    ~CEntitySeekPosCalculatorFixedPos();
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const;  // vtable 0
    static int GetSeekType();
};

template <typename T>
class CTaskComplexSeekEntity : public CTaskComplex
{
public:
    static const int ms_iMaxSeekTime;
    static const int ms_iPeriod;
    static const float ms_fTargetRadius;
    static const float ms_fSlowDownDistance;
    static const float ms_fFollowNodeThresholdHeightChange;
    static const float ms_fGoToPointDistance;
    CTaskComplexSeekEntity(CEntity *pEntity, const int iMaxSeekTime, const int iPeriod, const float fTargetRadius,
                           const float fSlowDownDistance, const float fFollowNodeThresholdHeightChange,
                           const bool8 bPlayTiredAnim, const bool8 bFaceEntityWhenDone)
        : m_pEntity(pEntity),
          m_iMaxSeekTime(iMaxSeekTime),
          m_iPeriod(iPeriod),
          m_fTargetRadius(fTargetRadius),
          m_fSlowDownDistance(fSlowDownDistance),
          m_fGoToPointDistance(0.0f),
          m_fFollowNodeThresholdHeightChange(fFollowNodeThresholdHeightChange),
          m_bPlayTiredAnim(bPlayTiredAnim),
          m_bFaceEntityWhenDone(bFaceEntityWhenDone),
          m_bAchievedSeekEntity(false),
          m_bTrackingEntity(false)
    {
        m_iMoveState = PEDMOVE_RUN;
        if (m_pEntity)
        {
            m_pEntity->RegisterReference(&m_pEntity);
        }
    }
    virtual ~CTaskComplexSeekEntity()
    {
        if (m_pEntity)
        {
            m_pEntity->CleanUpOldReference(&m_pEntity);
        }
    }
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CEntity *GetSeekEntity() const;
    void SetEntitySeekPosCalculator(const T &seekPosCalculator) { m_entitySeekPosCalculator = seekPosCalculator; }
    T *GetEntitySeekPosCalculator() { return &m_entitySeekPosCalculator; }
    void SetTargetRadius(const float fTargetRadius);
    void SetMoveState(const int iMoveState);
    bool AchievedSeekEntity() const;
    float GetSlowDownDistance();
    void SetTrackingEntity(bool b) { m_bTrackingEntity = b; }
    void SetMaximumMoveState(int m) { m_iMoveState = m; }
    void SetGoToPointDistance(float d) { m_fGoToPointDistance = d; }
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
protected:
    CEntity *m_pEntity;
    int m_iMaxSeekTime;
    int m_iPeriod;
    float m_fTargetRadius;
    float m_fSlowDownDistance;
    float m_fGoToPointDistance;
    float m_fFollowNodeThresholdHeightChange;
    CTaskTimer m_scanTimer;
    CTaskTimer m_seekTimer;
    T m_entitySeekPosCalculator;
    int m_iMoveState;
    uint8 m_bPlayTiredAnim : 1;
    uint8 m_bFaceEntityWhenDone : 1;
    uint8 m_bAchievedSeekEntity : 1;
    uint8 m_bTrackingEntity : 1;
    CTask *CreateSubTask(const int iSubTaskType, CPed *pPed) const;
    CVector ComputeSeekPos(const CPed *pPed) const;
};

typedef class CTaskComplexSeekEntity<CEntitySeekPosCalculator> TTaskComplexSeekEntityBase;

typedef class CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard> TTaskComplexSeekEntityStandard;

typedef class CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset> TTaskComplexSeekEntityXYOffset;

typedef class CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset> TTaskComplexSeekEntityRadiusAngleOffset;

typedef class CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos> TTaskComplexSeekEntityFixedPos;

class CFollowLeaderOffSets
{
    CVector2D m_offsets[8];
    CVector2D m_movingOffsets[8];
    float m_fScale;
public:
    const CVector2D &GetOffSet(const int x, const int y) const;
    const CVector2D &GetOffSet(const int i) const;
    const CVector2D &GetMovingOffSet(const int i) const;
    float GetScale() const;
private:
    CFollowLeaderOffSets();
    ~CFollowLeaderOffSets();
};

class CTaskComplexFollowLeaderInFormation : public CTaskComplex
{
public:
    static const CFollowLeaderOffSets ms_offsets;
    static const float ms_fMaxDistanceToLeader;
protected:
    CPedGroup *m_pPedGroup;
    CPed *m_pLeader;
    CVector m_vOffset;
    int m_iMoveState;
    float m_fMaxDistanceToLeader;
public:
    CTaskComplexFollowLeaderInFormation(CPedGroup *, CPed *, const int, const int, const float);
    CTaskComplexFollowLeaderInFormation(CPedGroup *, CPed *, const CVector &, const float);
    virtual ~CTaskComplexFollowLeaderInFormation();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    const CPed *GetLeader() const;
protected:
    CTask *CreateSubTask(const int iSubTaskType, const CPed *pPed);
};

template <typename T>
class CTaskComplexSeekEntityAnyMeans : public CTaskComplex
{
public:
    static const int ms_iPeriod;
    static const float ms_fTargetRadius;
    CTaskComplexSeekEntityAnyMeans(CEntity *, const int, const float);
    virtual ~CTaskComplexSeekEntityAnyMeans();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetEntitySeekPosCalculator(const T &entitySeekPosCalculator);
private:
    CEntity *m_pEntity;
    int m_iPeriod;
    float m_fTargetRadius;
    CTaskTimer m_scanTimer;
    T m_entitySeekPosCalculator;
    void ComputeSeekPos(const CPed *pPed, CVector &vSeekPos);
};

typedef class CTaskComplexSeekEntityAnyMeans<CEntitySeekPosCalculatorXYOffset> TTaskComplexSeekEntityAnyMeansXYOffset;

class CTaskComplexFollowLeaderAnyMeans : public CTaskComplex
{
    CPedGroup *m_pPedGroup;
    CPed *m_pLeader;
    CVector m_vOffset;
    bool m_bUseAnyMeans;
public:
    CTaskComplexFollowLeaderAnyMeans(CPedGroup *, CPed *, const CVector &);
    virtual ~CTaskComplexFollowLeaderAnyMeans();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
private:
    CTask *CreateSubTask(const int iSubTaskType, const CPed *pPed) const;
};

class CTaskComplexSeekEntityAiming : public CTaskComplex
{
    CEntity *m_pTargetEntity;
    float m_fSeekRadius;
    float m_fAimRadius;
public:
    CTaskComplexSeekEntityAiming(CEntity *, const float, const float);
    virtual ~CTaskComplexSeekEntityAiming();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskComplexFollowPedFootsteps : public CTaskComplex
{
public:
    static const float ms_fKeepWithinRadius;
    static const float ms_fTooCloseRadius;
    static const float ms_fGotoPointRadius;
    static const float ms_fRunToKeepUpRadius;
    static const uint32 ms_iMsecsInterval;
    static const uint32 ms_iLosFreq;
    static const float ms_fSeekEntityRadius;
private:
    CPed *m_pTargetPed;
    uint32 m_LastTime;
    uint32 m_LastLosTime;
    CPointRoute *m_PointRoute;
    int16 m_MoveState;
    uint16 m_bLastLosClear : 1;
public:
    CTaskComplexFollowPedFootsteps(CPed *);
    virtual ~CTaskComplexFollowPedFootsteps();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *CreateSubTask(const int iTaskType, const CPed *pPed);  // vtable 13
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CPed *GetTargetPed() const { return m_pTargetPed; }
};
