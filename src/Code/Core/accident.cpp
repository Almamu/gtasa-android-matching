#include "Accident.h"
#include "../Peds/Ped.h"
#include <float.h>

bool CAccident::IsFree() const
{
    return m_pInjuredPed && !m_bBeingDealtWith && !m_bHealed && !m_pInjuredPed->m_nPhysicalFlags.bIsInWater;
}

CAccidentManager *GetAccidentManager()
{
    static CAccidentManager *spAccidentManager = NULL;
    if (!spAccidentManager)
        spAccidentManager = new CAccidentManager;
    return spAccidentManager;
}

CAccidentManager::CAccidentManager()
{
    for (int i = 0; i < 16; i++)
    {
        m_accidents[i].m_pInjuredPed = NULL;
        m_accidents[i].m_bBeingDealtWith = false;
        m_accidents[i].m_bHealed = false;
    }
}

CAccidentManager::~CAccidentManager()
{
}

void CAccidentManager::ReportAccident(CPed *pInjuredPed)
{
    if (pInjuredPed->GetCharCreatedBy() == MISSION_CHAR)
        return;
    if (!pInjuredPed->m_nPedFlags.bAllowMedicsToReviveMe)
        return;
    int i;
    int iFreeSlot = -1;
    for (i = 0; i < 16; i++)
    {
        if (m_accidents[i].m_pInjuredPed == pInjuredPed)
            return;
        if (iFreeSlot == -1 && !m_accidents[i].m_pInjuredPed)
            iFreeSlot = i;
    }
    if (iFreeSlot != -1)
    {
        CAccident &accident = m_accidents[iFreeSlot];
        accident.m_pInjuredPed = pInjuredPed;
        accident.m_bBeingDealtWith = false;
        accident.m_bHealed = false;
        pInjuredPed->RegisterReference((CEntity **)&accident.m_pInjuredPed);
    }
}

int CAccidentManager::ComputeNoOfFreeAccidents() const
{
    int i = 0;
    int iNoOfFreeAccidents = 0;
    while (i < 16)
    {
        const CAccident &accident = m_accidents[i];
        i++;
        if (accident.IsFree())
            iNoOfFreeAccidents++;
    }
    return iNoOfFreeAccidents;
}

CAccident *CAccidentManager::GetNearestFreeAccident(const CVector &vPos, bool bCorpseMustHaveHead)
{
    return GetNearestFreeAccidentExceptThisOne(vPos, NULL, bCorpseMustHaveHead);
}

CAccident *CAccidentManager::GetNearestFreeAccidentExceptThisOne(const CVector &vPos, CAccident *exclude,
                                                                 bool bCorpseMustHaveHead)
{
    // FAKEMATCH: the DWARF lists the locals as i, fMinDistSquared, pNearestAccident, but that order zeroes i and
    // pNearestAccident into each other's registers
    CAccident *pNearestAccident = NULL;
    int i = 0;
    float fMinDistSquared = FLT_MAX;
    while (i < 16)
    {
        CAccident *accident = &m_accidents[i];
        i++;
        if (accident->IsFree())
        {
            if (bCorpseMustHaveHead && accident->m_pInjuredPed->m_nPedFlags.bRemoveHead)
                continue;
            if (exclude && accident == exclude)
                continue;
            CVector vDiff;
            vDiff.FromSubtract(vPos, accident->m_pInjuredPed->GetPosition());
            float fDistSquared = vDiff.MagnitudeSqr();
            if (fDistSquared < fMinDistSquared)
            {
                fMinDistSquared = fDistSquared;
                pNearestAccident = accident;
            }
        }
    }
    return pNearestAccident;
}
