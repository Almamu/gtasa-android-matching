#include "AEPedWeaponAudioEntity.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Weapons/Weapon.h"

void CAEPedWeaponAudioEntity::AddAudioEvent(tAudioEvent AudioEvent)
{
    if (!m_bInitialised)
    {
        return;
    }

    if (m_pParentPed)
    {
        CWeapon *pWeapon = m_pParentPed->GetWeapon();

        switch (AudioEvent)
        {
        case 145:
        case 150:
        case 151:
            WeaponFire(pWeapon->m_eWeaponType, m_pParentPed, AudioEvent);
            break;
        case 156:
            ReportStealthKill(pWeapon->m_eWeaponType, m_pParentPed, AudioEvent);
            break;
        case 146:
        case 147:
            WeaponReload(pWeapon->m_eWeaponType, m_pParentPed, AudioEvent);
            break;
        case 153:
        case 154:
        case 155:
            ReportChainsawEvent(m_pParentPed, AudioEvent);
            break;
        }
    }
}

void CAEPedWeaponAudioEntity::Initialise(CEntity *pPed)
{
    m_pParentPed = (CPed *)pPed;
    CAEWeaponAudioEntity::Initialise();
    m_bInitialised = TRUE;
}

void CAEPedWeaponAudioEntity::Terminate()
{
    m_bInitialised = FALSE;
    m_pParentPed = NULL;
    CAEWeaponAudioEntity::Terminate();
}

void CAEPedWeaponAudioEntity::Service()
{
    Bool8 bFlameThrowerActive = FALSE;

    if (m_pParentPed)
    {
        if (!m_pParentPed->m_nPedFlags.bInVehicle && !m_pParentPed->GetPedIntelligence()->GetTaskSwim())
        {
            CWeapon *pWeapon = m_pParentPed->GetWeapon();

            if (pWeapon->m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
            {
                bFlameThrowerActive = TRUE;
            }
        }
    }

    if (bFlameThrowerActive)
    {
        PlayFlameThrowerIdleGasLoop(m_pParentPed);
    }
    else
    {
        StopFlameThrowerIdleGasLoop();
    }
}
