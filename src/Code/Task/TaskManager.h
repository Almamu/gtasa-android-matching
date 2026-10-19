#pragma once

#include "../Core/SArray.h"

class CEvent;
class CPed;
class CTask;

class CTaskManager
{
    CTask *m_tasks[5];
    CTask *m_tasksSecondary[6];
    CPed *m_pPed;
public:
    CTaskManager(CPed *);
    ~CTaskManager();
    void SetTask(CTask *pTask, const int iPriority, const bool bForceNewTask);
    CTask *GetTask(const int iTaskPriority) const { return m_tasks[iTaskPriority]; }
    CTask *GetActiveTask() const;
    CTask *GetSimplestActiveTask() const;
    CTask *GetSimplestTask(const int iPriority) const;
    CTask *FindActiveTaskByType(const int iTaskType) const;
    CTask *FindTaskByType(const int iPriority, const int iTaskType) const;
    void SetTaskSecondary(CTask *pTaskSecondary, const int iType);
    CTask *GetTaskSecondary(const int iType) const;
    bool HasTaskSecondary(const CTask *pTaskSecondary) const;
    void ClearTaskEventResponse();
    void ManageTasks();
    void Flush();
    void FlushImmediately();
    int CountTasks(SArray<CTask *> &) const;
    int CountEvents() const;
    void DeleteTaskOnServerMachine(CTask *);
    static CTask *GetSimplestTask(CTask *pTask);
    void StopTimers(const CEvent *pEvent);
private:
    void AddSubTasks(CTask *pTask);
    void SetNextSubTask(CTask *pTask);
    void ParentsControlChildren(CTask *pTask);
    static void CountTasks(CTask *, int &, SArray<CTask *> &);
    static void CountEvents(CTask *, int &);
};
