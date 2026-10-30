#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Maths/Vector2D.h"
#include "../Core/Entity.h"
#include "../Peds/Ped.h"
#include "Task.h"
#include "TaskTimer.h"
#include "../Control/Route.h"
#include "../SaveLoad/GenericGameStorage.h"
#include "TaskCar.h"
#include "TaskTypes.h"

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

class CObject;
class CVehicle;

// savegame_overlay.cpp
void ClassSerializeError(int expected, int actual);
int GettPoolPedRef(CPed *ped);
int GettPoolVehicleRef(CVehicle *vehicle);
int GettPoolObjRef(CObject *object);

class CEntitySeekPosCalculator
{
public:
    CEntitySeekPosCalculator() {}
    ~CEntitySeekPosCalculator() {}
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const {}  // vtable 0
    static int GetSeekType();
};

class CEntitySeekPosCalculatorStandard : public CEntitySeekPosCalculator
{
public:
    CEntitySeekPosCalculatorStandard() {}
    ~CEntitySeekPosCalculatorStandard() {}
    virtual void ComputeEntitySeekPos(const CPed &ped, const CEntity &entity, CVector &vSeekPos) const
    {
        vSeekPos = entity.GetPosition();
    }  // vtable 0
    static int GetSeekType();
};

class CEntitySeekPosCalculatorRadiusAngleOffset : public CEntitySeekPosCalculator
{
    float m_fRadius;
    float m_fAngle;
public:
    // inline: CTaskComplexSeekCoverUntilTargetDead::CreateFirstSubTask inlines both constructors
    CEntitySeekPosCalculatorRadiusAngleOffset()
        : m_fRadius(0.0f),
          m_fAngle(0.0f)
    {
    }
    CEntitySeekPosCalculatorRadiusAngleOffset(const float fRadius, const float fAngle)
        : m_fRadius(fRadius),
          m_fAngle(fAngle)
    {
    }
    ~CEntitySeekPosCalculatorRadiusAngleOffset() {}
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
    CEntitySeekPosCalculatorFixedPos()
        : m_vecPos(0.0f, 0.0f, 0.0f)
    {
    }
    CEntitySeekPosCalculatorFixedPos(const CVector &vecPos)
        : m_vecPos(vecPos)
    {
    }
    ~CEntitySeekPosCalculatorFixedPos() {}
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
    CEntity *GetSeekEntity() const { return m_pEntity; }
    void SetEntitySeekPosCalculator(const T &seekPosCalculator) { m_entitySeekPosCalculator = seekPosCalculator; }
    T *GetEntitySeekPosCalculator() { return &m_entitySeekPosCalculator; }
    void SetTargetRadius(const float fTargetRadius)
    {
        if (m_fTargetRadius != fTargetRadius)
        {
            m_fTargetRadius = fTargetRadius;
            m_scanTimer.Set(CTimer::GetTimeInMilliseconds(), 0);
        }
    }
    void SetMoveState(const int iMoveState) { m_iMoveState = iMoveState; }
    bool AchievedSeekEntity() const { return m_bAchievedSeekEntity; }
    float GetSlowDownDistance() { return m_fSlowDownDistance; }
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
    const CVector2D &GetOffSet(const int x, const int y) const
    {
        int index = 0;
        switch (x)
        {
        case -1:
            switch (y)
            {
            case -1:
                index = 5;
                break;
            case 0:
                index = 3;
                break;
            case 1:
                index = 0;
                break;
            default:
                index = 0;
                break;
            }
            break;
        case 0:
            switch (y)
            {
            case -1:
                index = 6;
                break;
            case 1:
                index = 1;
                break;
            default:
                index = 0;
                break;
            }
            break;
        case 1:
            switch (y)
            {
            case -1:
                index = 7;
                break;
            case 0:
                index = 4;
                break;
            case 1:
                index = 2;
                break;
            default:
                index = 0;
                break;
            }
            break;
        default:
            index = 0;
            break;
        }
        return GetOffSet(index);
    }
    const CVector2D &GetOffSet(const int i) const { return m_offsets[i]; }
    const CVector2D &GetMovingOffSet(const int i) const { return m_movingOffsets[i]; }
    float GetScale() const { return m_fScale; }
private:
    // the static initialiser registers no destructor, so it's trivial
    friend class CTaskComplexFollowLeaderInFormation;
    CFollowLeaderOffSets();
    ~CFollowLeaderOffSets() = default;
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
    virtual CTask *Clone() const
    {
        return new CTaskComplexFollowLeaderInFormation(m_pPedGroup, m_pLeader, m_vOffset, m_fMaxDistanceToLeader);
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_FOLLOW_LEADER_IN_FORMATION; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    const CPed *GetLeader() const { return m_pLeader; }
protected:
    CTask *CreateSubTask(const int iSubTaskType, const CPed *pPed);
};

template <typename T>
class CTaskComplexSeekEntityAnyMeans : public CTaskComplex
{
public:
    static const int ms_iPeriod;
    static const float ms_fTargetRadius;
    CTaskComplexSeekEntityAnyMeans(CEntity *pEntity, const int iPeriod = ms_iPeriod,
                                   const float fTargetRadius = ms_fTargetRadius);
    virtual ~CTaskComplexSeekEntityAnyMeans();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_SEEK_ENTITY_ANY_MEANS; }  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetEntitySeekPosCalculator(const T &entitySeekPosCalculator)
    {
        m_entitySeekPosCalculator = entitySeekPosCalculator;
    }
private:
    CEntity *m_pEntity;
    int m_iPeriod;
    float m_fTargetRadius;
    CTaskTimer m_scanTimer;
    T m_entitySeekPosCalculator;
    void ComputeSeekPos(const CPed *pPed, CVector &vSeekPos);
};

template <typename T>
const int CTaskComplexSeekEntityAnyMeans<T>::ms_iPeriod = 1000;
template <typename T>
const float CTaskComplexSeekEntityAnyMeans<T>::ms_fTargetRadius = 8.0f;

template <typename T>
CTaskComplexSeekEntityAnyMeans<T>::CTaskComplexSeekEntityAnyMeans(CEntity *pEntity, const int iPeriod,
                                                                  const float fTargetRadius)
    : m_pEntity(pEntity),
      m_iPeriod(iPeriod),
      m_fTargetRadius(fTargetRadius)
{
    if (m_pEntity)
    {
        m_pEntity->RegisterReference(&m_pEntity);
    }
}

template <typename T>
CTaskComplexSeekEntityAnyMeans<T>::~CTaskComplexSeekEntityAnyMeans()
{
    if (m_pEntity)
    {
        m_pEntity->CleanUpOldReference(&m_pEntity);
    }
}

template <typename T>
CTask *CTaskComplexSeekEntityAnyMeans<T>::Clone() const
{
    CTaskComplexSeekEntityAnyMeans<T> *pClone = new CTaskComplexSeekEntityAnyMeans<T>(m_pEntity);
    pClone->SetEntitySeekPosCalculator(m_entitySeekPosCalculator);
    return pClone;
}

template <typename T>
CTask *CTaskComplexSeekEntityAnyMeans<T>::CreateNextSubTask(CPed *pPed)
{
    return NULL;
}

template <typename T>
CTask *CTaskComplexSeekEntityAnyMeans<T>::CreateFirstSubTask(CPed *pPed)
{
    CVector vSeekPos;
    ComputeSeekPos(pPed, vSeekPos);
    const float fTargetRadius = m_fTargetRadius;
    m_scanTimer.Set(CTimer::GetTimeInMilliseconds(), m_iPeriod);
    return new CTaskComplexDriveToPoint(NULL, vSeekPos, 30.0f, 0, -1, fTargetRadius, 0);
}

template <typename T>
CTask *CTaskComplexSeekEntityAnyMeans<T>::ControlSubTask(CPed *pPed)
{
    if (m_pEntity == NULL)
    {
        return new CTaskComplexLeaveAnyCar(0, true, false);
    }

    if (m_scanTimer.IsOutOfTime())
    {
        m_scanTimer.Set(CTimer::GetTimeInMilliseconds(), m_iPeriod);
        CTaskComplexDriveToPoint *pTask = (CTaskComplexDriveToPoint *)m_pSubTask;
        CVector vSeekPos;
        ComputeSeekPos(pPed, vSeekPos);
        pTask->SetTarget(vSeekPos);
    }

    return m_pSubTask;
}

template <typename T>
void CTaskComplexSeekEntityAnyMeans<T>::ComputeSeekPos(const CPed *pPed, CVector &vSeekPos)
{
    m_entitySeekPosCalculator.ComputeEntitySeekPos(*pPed, *m_pEntity, vSeekPos);
}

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
    virtual CTask *Clone() const
    {
        return new CTaskComplexFollowLeaderAnyMeans(m_pPedGroup, m_pLeader, m_vOffset);
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_FOLLOW_LEADER_ANY_MEANS; }  // vtable 5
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
    CTaskComplexSeekEntityAiming(CEntity *pTargetEntity, const float fSeekRadius, const float fAimRadius);
    virtual ~CTaskComplexSeekEntityAiming();  // vtable 0
    virtual CTask *Clone() const
    {
        return new CTaskComplexSeekEntityAiming(m_pTargetEntity, m_fSeekRadius, m_fAimRadius);
    }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_SEEK_ENTITY_AIMING; }  // vtable 5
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
        if (GetTaskType() == CTaskTypes::TASK_COMPLEX_SEEK_ENTITY_AIMING)
        {
            if (m_pTargetEntity)
            {
                {
                    int entityType = m_pTargetEntity->GetType();
                    if (UseDataFence)
                        AddDataFence();
                    CGenericGameStorage::SaveDataToWorkBuffer(&entityType, 4);
                }
                switch (m_pTargetEntity->GetType())
                {
                case ENTITY_TYPE_PED:
                {
                    int ref = GettPoolPedRef((CPed *)m_pTargetEntity);
                    if (UseDataFence)
                        AddDataFence();
                    CGenericGameStorage::SaveDataToWorkBuffer(&ref, 4);
                    break;
                }
                case ENTITY_TYPE_VEHICLE:
                {
                    int ref = GettPoolVehicleRef((CVehicle *)m_pTargetEntity);
                    if (UseDataFence)
                        AddDataFence();
                    CGenericGameStorage::SaveDataToWorkBuffer(&ref, 4);
                    break;
                }
                case ENTITY_TYPE_OBJECT:
                {
                    int ref = GettPoolObjRef((CObject *)m_pTargetEntity);
                    if (UseDataFence)
                        AddDataFence();
                    CGenericGameStorage::SaveDataToWorkBuffer(&ref, 4);
                    break;
                }
                }
            }
            else
            {
                int entityType = ENTITY_TYPE_NOTHING;
                if (UseDataFence)
                    AddDataFence();
                CGenericGameStorage::SaveDataToWorkBuffer(&entityType, 4);
            }
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_fSeekRadius, 4);
            if (UseDataFence)
                AddDataFence();
            CGenericGameStorage::SaveDataToWorkBuffer(&m_fAimRadius, 4);
        }
        else
            ClassSerializeError(CTaskTypes::TASK_COMPLEX_SEEK_ENTITY_AIMING, GetTaskType());
    }  // vtable 8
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
    CTaskComplexFollowPedFootsteps(CPed *pTargetPed);
    virtual ~CTaskComplexFollowPedFootsteps();  // vtable 0
    virtual CTask *Clone() const { return new CTaskComplexFollowPedFootsteps(m_pTargetPed); }  // vtable 2
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_FOLLOW_PED_FOOTSTEPS; }  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *CreateSubTask(const int iTaskType, const CPed *pPed);  // vtable 13
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    CPed *GetTargetPed() const { return m_pTargetPed; }
};
