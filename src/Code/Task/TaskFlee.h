#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "Task.h"
#include "TaskTimer.h"
#include "TaskTypes.h"

class CEntity;
class CPed;
class CTask;

class CTaskComplexFleePoint : public CTaskComplex
{
public:
    static const float ms_fSafeDistance;
    static const int ms_iFleeTime;
    static const float ms_fThetaRange;
    static const float ms_fMinDist;
    static const float ms_fMaxDist;
    static const int ms_iRecoveryTime;
private:
    CVector m_vFleePos;
    CVector m_vTargetPoint;
    int m_iFleeTime;
    CTaskTimer m_timer;
    float m_fSafeDistance;
    bool m_bScream;
    bool m_bNewFleePoint;
public:
    CTaskComplexFleePoint(const CVector &, const bool, const float, const int);
    virtual ~CTaskComplexFleePoint();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
    void SetFleePosition(const CVector &vFleePos, const float fSafeDistance, const bool bScream);
private:
    void ComputeTargetPoint(const CPed *pPed);
    CTask *CreateSubTask(const int iSubTaskType);
};

class CTaskComplexFleeEntity : public CTaskComplex
{
public:
    static const float ms_fSafeDistance;
    static const int ms_iFleeTime;
    static const int ms_iEntityPosCheckPeriod;
    static const float ms_fEntityPosChangeThreshold;
private:
    CEntity *m_pFleeEntity;
    CVector m_vFleePos;
    int m_iFleeTime;
    CTaskTimer m_timer;
    float m_fSafeDistance;
    bool m_bScream;
    int m_iEntityPosCheckPeriod;
    float m_fEntityPosChangeThreshold;
public:
    CTaskComplexFleeEntity(CEntity *pFleeEntity, const bool bScream, const float fSafeDistance, const int iFleeTime,
                           const int iEntityPosCheckPeriod, const float fEntityPosChangeThreshold);
    virtual ~CTaskComplexFleeEntity();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_FLEE_ENTITY; }
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    const CEntity *GetFleeEntity() const { return m_pFleeEntity; }
};

class CTaskComplexSmartFleeEntity : public CTaskComplex
{
public:
    static const float ms_fSafeDistance;
    static const int ms_iFleeTime;
    static const int ms_iEntityPosCheckPeriod;
    static const float ms_fEntityPosChangeThreshold;
protected:
    CEntity *m_pFleeEntity;
    CVector m_vFleePos;
    int m_iFleeTime;
    float m_fSafeDistance;
    bool m_bScream;
    int m_iEntityPosCheckPeriod;
    float m_fEntityPosChangeThreshold;
    int m_iMoveState;
private:
    CTaskTimer m_timer;
public:
    CTaskComplexSmartFleeEntity(CEntity *pFleeEntity, const bool bScream, const float fSafeDistance,
                                const int iFleeTime, const int iEntityPosCheckPeriod,
                                const float fEntityPosChangeThreshold);
    virtual ~CTaskComplexSmartFleeEntity();
    virtual CTask *Clone() const;
    virtual int GetTaskType() const { return CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY; }
    virtual CTask *CreateNextSubTask(CPed *pPed);
    virtual CTask *CreateFirstSubTask(CPed *pPed);
    virtual CTask *ControlSubTask(CPed *pPed);
    const CEntity *GetFleeEntity() const { return m_pFleeEntity; }
    void SetMoveState(const int iMoveState) { m_iMoveState = iMoveState; }
    virtual void Serialize();
    static CTask *CreateTask();
protected:
    CTask *CreateSubTask(const int iSubTaskType);
};

class CTaskComplexSmartFleePoint : public CTaskComplex
{
public:
    static const float ms_fSafeDistance;
    static const int ms_iFleeTime;
    static const int ms_iRecoveryTime;
private:
    CVector m_vStartPos;
    CVector m_vFleePos;
    bool m_bScream;
    int m_iFleeTime;
    float m_fSafeDistance;
    int m_iMoveState;
    CTaskTimer m_timer;
    UINT8 m_iFleeDir;
    bool m_bNewFleePoint;
public:
    CTaskComplexSmartFleePoint(const CVector &vFleePos, const bool bScream, const float fSafeDistance,
                               const int iFleeTime);
    virtual ~CTaskComplexSmartFleePoint();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent);  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
};
