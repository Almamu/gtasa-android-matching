#include "EventGroup.h"
#include "Events.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"

CEventGroup::CEventGroup(CPed *pPed)
{
    m_pPed = pPed;
    m_iNoOfEvents = 0;
    for (int i = 0; i < MAX_NUM_EVENTS; i++)
        m_events[i] = NULL;
}

CEventGroup::~CEventGroup()
{
    Flush(false);
}

// Delete every event, but with bKeepJoinGroupScriptCommands keep the first script command that tells the ped to
// join a group (TASK_COMPLEX_BE_IN_GROUP), which ends up alone at slot 0
void CEventGroup::Flush(const bool bKeepJoinGroupScriptCommands)
{
    CEvent *pJoinGroupEvent = NULL;
    if (bKeepJoinGroupScriptCommands)
    {
        for (int i = 0; i < m_iNoOfEvents; i++)
        {
            CEvent *pEvent = m_events[i];
            if (pEvent->GetEventType() == CEventTypes::EVENT_SCRIPT_COMMAND)
            {
                CTask *pTask = ((CEventScriptCommand *)pEvent)->GetTask();
                if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_BE_IN_GROUP)
                {
                    pJoinGroupEvent = m_events[i];
                    m_events[i] = NULL;
                    break;
                }
            }
        }
    }
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        if (m_events[i])
        {
            delete m_events[i];
            m_events[i] = NULL;
        }
    }
    m_iNoOfEvents = 0;
    if (pJoinGroupEvent)
    {
        m_events[0] = pJoinGroupEvent;
        m_iNoOfEvents = 1;
    }
}

// Run the event's side effects on the ped (informing its group, respected friends and vehicle occupants, the look-at,
// the script record) when it affects the ped, then store a clone if the ped will respond to it and there's room.
// Without a ped (the global group) the event is always stored
CEvent *CEventGroup::Add(CEvent &rEvent, const bool bForcePersistence)
{
    bool bAdd = true;
    if (m_pPed)
    {
        bool bTriggerLookAt = false;
        bool bInformRespectedFriends = false;
        bool bInformGroup = false;
        bool bWillRespond = true;
        if (rEvent.HasEditableResponse())
        {
            CEventEditableResponse &rEditable = (CEventEditableResponse &)rEvent;
            bInformGroup = rEditable.ComputeResponseTaskOfType(m_pPed, CTaskTypes::TASK_SIMPLE_INFORM_GROUP);
            bInformRespectedFriends =
                rEditable.ComputeResponseTaskOfType(m_pPed, CTaskTypes::TASK_SIMPLE_INFORM_RESPECTED_FRIENDS);
            bTriggerLookAt =
                rEditable.ComputeResponseTaskOfType(m_pPed, CTaskTypes::TASK_SIMPLE_LOOK_AT_ENTITY_OR_COORD);
            rEditable.ComputeResponseTaskType(m_pPed, false);
            if (!rEditable.WillRespond() &&
                !(rEvent.GetEventType() == CEventTypes::EVENT_DAMAGE && rEditable.m_bWitnessedFirstHand))
                bWillRespond = false;
        }
        bool bAffectsPed = rEvent.AffectsPed(m_pPed);
        bAdd = bWillRespond && bAffectsPed;
        if (bAffectsPed)
        {
            if (rEvent.HasEditableResponse())
            {
                CEventEditableResponse &rEditable = (CEventEditableResponse &)rEvent;
                if (bInformGroup)
                    rEditable.InformGroup(m_pPed);
                if (bInformRespectedFriends && !(rEvent.GetEventType() == CEventTypes::EVENT_DAMAGE &&
                                                 ((CEventDamage &)rEvent).GetIsStealthMode()))
                    rEditable.InformRespectedFriends(m_pPed);
                if (bTriggerLookAt)
                    rEditable.TriggerLookAt(m_pPed);
                rEditable.InformVehicleOccupants(m_pPed);
            }
            m_pPed->GetPedIntelligence()->RecordEventForScript(rEvent.GetEventType(), rEvent.GetEventPriority());
        }
    }
    if (bAdd && m_iNoOfEvents < MAX_NUM_EVENTS)
    {
        CEvent *pClone = rEvent.Clone();
        pClone->ForcePersistence(bForcePersistence);
        if (m_pPed)
            pClone->ReportCriminalEvent(m_pPed);
        m_events[m_iNoOfEvents] = pClone;
        m_iNoOfEvents++;
        return pClone;
    }
    return NULL;
}

// Leaves a NULL hole in m_events (m_iNoOfEvents is unchanged); Reorganise packs the list again
void CEventGroup::Remove(CEvent *pEvent)
{
    if (pEvent)
    {
        for (int i = 0; i < m_iNoOfEvents; i++)
        {
            if (m_events[i] == pEvent)
            {
                m_events[i] = NULL;
                delete pEvent;
                return;
            }
        }
    }
}

bool CEventGroup::HasEventOfType(const CEvent *pEvent) const
{
    if (!pEvent)
        return true;
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        if (pEvent->GetEventType() == m_events[i]->GetEventType())
            return true;
    }
    return false;
}

CEvent *CEventGroup::GetEventOfType(const int iEventType) const
{
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        if (m_events[i]->GetEventType() == iEventType)
            return m_events[i];
    }
    return NULL;
}

bool CEventGroup::HasEvent(const CEvent *pEvent) const
{
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        if (m_events[i] == pEvent)
            return true;
    }
    return false;
}

void CEventGroup::TickEvents()
{
    for (int i = 0; i < m_iNoOfEvents; i++)
        m_events[i]->Tick();
}

void CEventGroup::Reorganise()
{
    CEvent *events[MAX_NUM_EVENTS];
    int i;
    int iNoOfEvents = 0;
    for (i = 0; i < m_iNoOfEvents; i++)
    {
        if (m_events[i])
        {
            events[iNoOfEvents] = m_events[i];
            m_events[i] = NULL;
            iNoOfEvents++;
        }
    }
    m_iNoOfEvents = iNoOfEvents;
    for (i = 0; i < m_iNoOfEvents; i++)
        m_events[i] = events[i];
}

void CEventGroup::RemoveInvalidEvents(bool bEverythingButScriptEvents)
{
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        CEvent *pEvent = m_events[i];
        if (pEvent)
        {
            if (!pEvent->IsValid(m_pPed) ||
                (bEverythingButScriptEvents && pEvent->GetEventType() != CEventTypes::EVENT_SCRIPT_COMMAND))
            {
                delete pEvent;
                m_events[i] = NULL;
            }
        }
    }
}

// On equal priorities the later event wins, except that a script command has to be strictly higher to take over
CEvent *CEventGroup::GetHighestPriorityEvent() const
{
    CEvent *pHighestPriorityEvent = NULL;
    int iHighestPriority = -1;
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        CEvent *pEvent = m_events[i];
        int iPriority = pEvent->GetEventPriority();
        if (pEvent->GetEventType() == CEventTypes::EVENT_SCRIPT_COMMAND ? iPriority > iHighestPriority
                                                                        : iPriority >= iHighestPriority)
        {
            if (m_events[i]->AffectsPed(m_pPed))
            {
                pHighestPriorityEvent = pEvent;
                iHighestPriority = iPriority;
            }
        }
    }
    return pHighestPriorityEvent;
}

bool CEventGroup::HasScriptCommandOfTaskType(const int iTaskType) const
{
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        if (m_events[i] && m_events[i]->GetEventType() == CEventTypes::EVENT_SCRIPT_COMMAND)
        {
            CTask *pTask = ((CEventScriptCommand *)m_events[i])->GetTask();
            if (pTask && pTask->GetTaskType() == iTaskType)
                return true;
        }
    }
    return false;
}

CEventGlobalGroup *GetEventGlobalGroup()
{
    static CEventGlobalGroup *pEventGlobalGroup = NULL;
    if (!pEventGlobalGroup)
        pEventGlobalGroup = new CEventGlobalGroup;
    return pEventGlobalGroup;
}

CEventGlobalGroup::CEventGlobalGroup()
    : CEventGroup(NULL)
{
}

CEventGlobalGroup::~CEventGlobalGroup()
{
}

void CEventGlobalGroup::AddEventsToPed(CPed *pPed)
{
    CPedIntelligence *pPedIntelligence = pPed->GetPedIntelligence();
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        CEvent *pClone = m_events[i]->Clone();
        pPedIntelligence->AddEvent(*pClone, false);
        delete pClone;
    }
}

void CEventGlobalGroup::AddEventsToGroup(CPedGroup *pPedGroup)
{
    CPedGroupIntelligence *pGroupIntelligence = pPedGroup->GetGroupIntelligence();
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        CEvent *pClone = m_events[i]->Clone();
        pGroupIntelligence->AddEvent(*pClone);
        delete pClone;
    }
}

float CEventGlobalGroup::GetSoundLevel(CEntity *pCause, CVector &vecPos)
{
    float fSoundLevel = 0.0f;
    for (int i = 0; i < m_iNoOfEvents; i++)
    {
        CEntity *pSource = m_events[i]->GetSourceEntity();
        if (!pCause || pSource == pCause)
        {
            float fLevel = m_events[i]->GetSoundLevel(pCause, vecPos);
            if (fLevel > 0.0f)
                fSoundLevel += CEvent::CalcSoundLevelIncrement(fSoundLevel, fLevel);
        }
    }
    return fSoundLevel;
}
