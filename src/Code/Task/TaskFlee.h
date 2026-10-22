#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "Task.h"
#include "TaskTimer.h"
#include "TaskTypes.h"

class CEntity;
class CPed;
class CTask;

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
