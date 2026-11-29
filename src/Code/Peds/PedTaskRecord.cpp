#include "PedTaskRecord.h"
#include "Ped.h"
#include "PedGroup.h"
#include "PedIntelligence.h"
#include "../Task/TaskBasic.h"

CPedScriptedTaskRecordData::CPedScriptedTaskRecordData()
{
    m_iCommandType = -1;
    m_pEvent = NULL;
    m_pTask = NULL;
    m_pPed = NULL;
    m_iStage = 3;
}

CPedScriptedTaskRecordData CPedScriptedTaskRecord::ms_scriptedTasks[128];

void CPedScriptedTaskRecordData::Flush()
{
    if (m_pPed)
    {
        m_pPed->CleanUpOldReference((CEntity **)&m_pPed);
    }

    m_pPed = NULL;
    m_pEvent = NULL;
    m_pTask = NULL;
    m_iStage = 3;
    m_iCommandType = -1;
}

void CPedScriptedTaskRecordData::Set(CPed *pPed, const int iCommandType, const CEventScriptCommand *pEvent)
{
    Flush();

    m_pPed = pPed;
    m_pPed->RegisterReference((CEntity **)&m_pPed);
    m_iCommandType = iCommandType;
    m_pEvent = pEvent;
    m_pTask = NULL;
    m_iStage = 0;
}

void CPedScriptedTaskRecordData::Set(CPed *pPed, const int iCommandType, const CTask *pTask)
{
    Flush();

    m_pPed = pPed;
    m_pPed->RegisterReference((CEntity **)&m_pPed);
    m_iCommandType = iCommandType;
    m_pEvent = NULL;
    m_pTask = pTask;
    m_iStage = 1;
}

void CPedScriptedTaskRecordData::SetAsAttractorScriptTask(CPed *pPed, const int iCommandType, const CTask *pTask)
{
    Flush();

    m_pPed = pPed;
    m_pPed->RegisterReference((CEntity **)&m_pPed);
    m_iCommandType = iCommandType;
    m_pEvent = NULL;
    m_pTask = pTask;
    m_iStage = 5;
}

void CPedScriptedTaskRecordData::SetAsGroupTask(CPed *pPed, const int iCommandType, const CTask *pTask)
{
    Flush();

    m_pPed = pPed;
    m_pPed->RegisterReference((CEntity **)&m_pPed);
    m_iCommandType = iCommandType;
    m_pEvent = NULL;
    m_pTask = pTask;
    m_iStage = 4;
}

void CPedScriptedTaskRecordData::AssociateWithEvent(CEventScriptCommand *p)
{
    m_pEvent = p;
    m_iStage = 0;
}

void CPedScriptedTaskRecordData::AssociateWithTask(CTask *p)
{
    m_pEvent = NULL;
    m_pTask = p;
    m_iStage = 1;
}

int CPedScriptedTaskRecord::GetVacantSlot()
{
    int iVacantSlot = -1;

    int i;
    for (i = 0; i < 128; i++)
    {
        if (ms_scriptedTasks[i].IsVacant())
        {
            iVacantSlot = i;
            break;
        }
    }

    return iVacantSlot;
}

CPedScriptedTaskRecordData *CPedScriptedTaskRecord::GetRecordAssociatedWithEvent(CEventScriptCommand *p)
{
    CPedScriptedTaskRecordData *pRecord = NULL;
    int i;
    for (i = 0; i < 128; i++)
    {
        if (ms_scriptedTasks[i].m_pEvent == p)
        {
            pRecord = &ms_scriptedTasks[i];
            break;
        }
    }

    return pRecord;
}

CPedScriptedTaskRecordData *CPedScriptedTaskRecord::GetRecordAssociatedWithTask(CTask *p)
{
    CPedScriptedTaskRecordData *pRecord = NULL;
    int i;
    for (i = 0; i < 128; i++)
    {
        if (ms_scriptedTasks[i].m_pTask == p)
        {
            pRecord = &ms_scriptedTasks[i];
            break;
        }
    }

    return pRecord;
}

void CPedScriptedTaskRecord::Process()
{
    int i;
    for (i = 0; i < 128; i++)
    {
        CPedScriptedTaskRecordData &r = ms_scriptedTasks[i];

        if (r.IsVacant())
            continue;

        if (r.m_pPed == NULL)
        {
            r.Flush();
        }
        else if (r.m_pEvent)
        {
            CPedIntelligence *pPedIntelligence = r.m_pPed->GetPedIntelligence();
            r.m_iStage = 0;
            if (!pPedIntelligence->HasEvent((const CEvent *)r.m_pEvent))
                r.Flush();
        }
        else if (r.m_pTask)
        {
            switch (r.m_iStage)
            {
            case 5:
                if (CScriptedBrainTaskStore::GetTask(r.m_pPed) != r.m_pTask)
                    r.Flush();
                break;
            case 4:
            {
                CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(r.m_pPed);
                if (pPedGroup == NULL || pPedGroup->GetGroupIntelligence()->GetTaskScriptCommand(r.m_pPed) != r.m_pTask)
                    r.Flush();
                break;
            }
            default:
            {
                CPedIntelligence *pPedIntelligence = r.m_pPed->GetPedIntelligence();
                if (pPedIntelligence->GetTaskActive() == r.m_pTask)
                    r.m_iStage = 1;
                else if (pPedIntelligence->GetTaskEventResponse() == r.m_pTask ||
                         pPedIntelligence->GetTaskPrimary() == r.m_pTask ||
                         pPedIntelligence->GetTaskDefault() == r.m_pTask)
                    r.m_iStage = 2;
                else if (pPedIntelligence->HasTaskSecondary(r.m_pTask) == true)
                    r.m_iStage = 6;
                else
                    r.Flush();
                break;
            }
            }
        }
    }
}

int CPedScriptedTaskRecord::GetStatus(const CPed *pPed, const int iCommandType)
{
    int iStatus = -1;

    int i;
    for (i = 0; i < 128; i++)
    {
        const CPedScriptedTaskRecordData &r = ms_scriptedTasks[i];
        if ((iCommandType == -1 || r.m_iCommandType == iCommandType) && r.m_pPed == pPed)
        {
            iStatus = r.m_iStage;
            break;
        }
    }

    return iStatus;
}

int CPedScriptedTaskRecord::GetStatus(const CPed *pPed)
{
    bool bStatus = false;

    int i;
    for (i = 0; i < 128; i++)
    {
        const CPedScriptedTaskRecordData &r = ms_scriptedTasks[i];
        if (r.m_pPed == pPed)
        {
            bStatus = true;
            break;
        }
    }

    return bStatus;
}
