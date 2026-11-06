#pragma once

#include <stddef.h>
#include "../Core/dma.h"

class CEvent;
class CPed;
// MakeAbortable's priorities. The DWARF has these names as an anonymous enum in CTask (Task.h line 195), values
// 0-2 in this order; they stay defines here until every user (~30 units, outside CTask's classes too) can say
// CTask::ABORT_PRIORITY_*
#define ABORT_PRIORITY_LEISURE 0
#define ABORT_PRIORITY_URGENT 1
#define ABORT_PRIORITY_IMMEDIATE 2

class CTask;

class CTask
{
protected:
    CTask *m_pParent;
public:
    CTask();
    virtual ~CTask();  // vtable 0
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
    virtual CTask *Clone() const = 0;  // vtable 2
    void SetParent(CTask *pParent) { m_pParent = pParent; }
    CTask *GetParent() const { return m_pParent; }
    virtual CTask *GetSubTask() const = 0;  // vtable 3
    virtual bool IsSimpleTask() const = 0;  // vtable 4
    virtual int GetTaskType() const = 0;  // vtable 5
    virtual void StopTimer(const CEvent *pEvent) {}  // vtable 6
    virtual bool MakeAbortable(CPed *, const int, const CEvent *) = 0;  // vtable 7
    static bool IsTaskPtr(void *pData);
    static bool8 IsGoToTask(const CTask *pTask);
    virtual void Serialize();  // vtable 8
    static CTask *CreateTask();
};

class CTaskSimple : public CTask
{
public:
    CTaskSimple();
    virtual ~CTaskSimple();  // vtable 0
    virtual CTask *GetSubTask() const { return NULL; }  // vtable 3
    virtual bool IsSimpleTask() const { return true; }  // vtable 4
    virtual bool ProcessPed(CPed *) = 0;  // vtable 9
    virtual bool SetPedPosition(CPed *pPed) { return false; }  // vtable 10
};

class CTaskComplex : public CTask
{
protected:
    CTask *m_pSubTask;
public:
    CTaskComplex();
    virtual ~CTaskComplex();  // vtable 0
    virtual void SetSubTask(CTask *pSubTask);  // vtable 9
    virtual CTask *GetSubTask() const { return m_pSubTask; }  // vtable 3
    virtual bool IsSimpleTask() const { return false; }  // vtable 4
    virtual bool MakeAbortable(CPed *pPed, const int iPriority, const CEvent *pEvent)
    {
        return m_pSubTask->MakeAbortable(pPed, iPriority, pEvent);
    }  // vtable 7
    virtual CTask *CreateNextSubTask(CPed *) = 0;  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *) = 0;  // vtable 11
    virtual CTask *ControlSubTask(CPed *) = 0;  // vtable 12
};
