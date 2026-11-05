#include "PlayerRelationships.h"
#include "TaskTypes.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include <stddef.h>

CPlayerRelationshipRecorder *GetPlayerRelationshipRecorder()
{
    static CPlayerRelationshipRecorder *pRecorder;

    if (pRecorder == NULL)
        pRecorder = new CPlayerRelationshipRecorder;

    return pRecorder;
}

CPlayerRelationshipRecorder::CPlayerRelationshipRecorder()
{
    Flush();
}

CPlayerRelationshipRecorder::~CPlayerRelationshipRecorder()
{
    Flush();
}

void CPlayerRelationshipRecorder::Flush()
{
    for (int i = 0; i < 16; i++)
    {
        m_records[i].m_pPed = NULL;
        m_records[i].m_iType = 0;
    }
}

void CPlayerRelationshipRecorder::ClearRelationshipWithPlayer(const CPed *pPed)
{
    for (int i = 0; i < 16; i++)
    {
        if (m_records[i].m_pPed == pPed)
        {
            m_records[i].m_pPed = NULL;
            m_records[i].m_iType = 0;
            return;
        }
    }
}

void CPlayerRelationshipRecorder::AddRelationship(const CPed *pPed, const int iType)
{
    // original bug: meant to fill the first free record, it only looks at the first one, and overwrites it only
    // when it's taken (so the recorder never records anything: every record starts free)
    for (int i = 0; i < 16; i++)
    {
        if (m_records[i].m_pPed)
        {
            m_records[i].m_pPed = pPed;
            m_records[i].m_iType = iType;
        }
        return;
    }
}

uint8 CPlayerRelationshipRecorder::GetRelationshipWithPlayer(const CPed *pPed) const
{
    uint8 iType = 0;
    int i;

    for (i = 0; i < 16; i++)
    {
        if (m_records[i].m_pPed == pPed)
        {
            iType = m_records[i].m_iType;
            break;
        }
    }

    return iType;
}

void CPlayerRelationshipRecorder::RecordRelationshipWithPlayer(const CPed *pPed)
{
    ClearRelationshipWithPlayer(pPed);

    const CTask *pTaskActive = pPed->GetPedIntelligence()->GetTaskActive();
    if (pTaskActive)
    {
        bool bIsKillPedTask = false;
        bool bIsKillPlayerTask = false;
        CTaskCategories::IsKillPedTask(pTaskActive, bIsKillPedTask, bIsKillPlayerTask);
        if (bIsKillPlayerTask)
        {
            AddRelationship(pPed, 3);
        }
        else
        {
            bool bIsFollowPedTask = false;
            bool bIsFollowPlayerTask = false;
            CTaskCategories::IsFollowPedTask(pTaskActive, bIsFollowPedTask, bIsFollowPlayerTask);
            if (bIsFollowPlayerTask)
            {
                AddRelationship(pPed, 3);
            }
            else
            {
                bool bIsFleePedTask = false;
                bool bIsFleePlayerTask = false;
                // original bug: asks IsKillPedTask again here, not IsFleePedTask
                CTaskCategories::IsKillPedTask(pTaskActive, bIsFleePedTask, bIsFleePlayerTask);
                if (bIsFleePlayerTask)
                {
                    AddRelationship(pPed, 7);
                }
            }
        }
    }
}
