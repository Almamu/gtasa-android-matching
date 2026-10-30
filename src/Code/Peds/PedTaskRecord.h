// Partial: declarations are added as decompiled units need them.
#pragma once

#include <stddef.h>

class CEventScriptCommand;
class CPed;
class CTask;

class CPedScriptedTaskRecordData
{
public:
    int m_iCommandType;
    const CEventScriptCommand *m_pEvent;
    const CTask *m_pTask;
    CPed *m_pPed;
    int m_iStage;
    CPedScriptedTaskRecordData();
    // inline: the array's destructor call compiles to nothing and there's no out-of-line copy
    ~CPedScriptedTaskRecordData() {}
    bool IsVacant() const { return m_pEvent == NULL && m_pTask == NULL && m_pPed == NULL; }
    void Flush();
    void Set(CPed *pPed, const int iCommandType, const CEventScriptCommand *pEvent);
    void Set(CPed *pPed, const int iCommandType, const CTask *pTask);
    void SetAsAttractorScriptTask(CPed *pPed, const int iCommandType, const CTask *pTask);
    void SetAsGroupTask(CPed *pPed, const int iCommandType, const CTask *pTask);
    void AssociateWithEvent(CEventScriptCommand *p);
    void AssociateWithTask(CTask *p);
};

class CPedScriptedTaskRecord
{
public:
    static CPedScriptedTaskRecordData ms_scriptedTasks[128];
    static int GetVacantSlot();
    static void Process();
    static int GetStatus(const CPed *pPed, const int iCommandType);
    static int GetStatus(const CPed *pPed);
    static CPedScriptedTaskRecordData *GetRecordAssociatedWithEvent(CEventScriptCommand *p);
    static CPedScriptedTaskRecordData *GetRecordAssociatedWithTask(CTask *p);
    static void Save();
    static void Load();
};
