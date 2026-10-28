// Doesn't match yet (4 of 5 functions match):
// - Update is 1192 bytes against the original's 1188. Only the layout of the nearby-peds loop differs: ours
//   if-converts the IsPointerValid()/bInVehicle tests into one branch and places the loop's header blocks after
//   its body (an extra `b` into the loop); the original keeps them as separate branches at the loop's top. The
//   loop's instructions are otherwise identical. Spellings of the null/IsPointerValid/bInVehicle test (separate
//   ifs, continue, == true/false, != NULL), the loop's bounds and direction, and the body's if shapes all give the
//   same code.
// Retried in the wip sweep (batch 2): `IsPointerValid() != false`, `bInVehicle == false`/`== 0`, `!= NULL`; all
// compile the same (cmp #1 and one if-converted test where the original has cmp #0 and separate branches).
#include "ShotInfo.h"
#include "Weapon.h"
#include "../Audio/AudioEngine.h"
#include "../Core/Fire.h"
#include "../Core/General.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Maths/Maths.h"
#include "../Maths/Vector2D.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"

float CShotInfo::ms_afRandTable[20];
static CShotInfo gaShotInfo[100];

void CShotInfo::Initialise()
{
    int32 i;

    for (i = 0; i < 100; i++)
    {
        gaShotInfo[i].m_bShotActive = false;
        gaShotInfo[i].m_bSprayPaintDone = false;
        gaShotInfo[i].m_eShotType = WEAPONTYPE_PISTOL;
        gaShotInfo[i].m_vecShotPosition = CVector(0.0f, 0.0f, 0.0f);
        gaShotInfo[i].m_vecShotVelocity = CVector(0.0f, 0.0f, 0.0f);
        gaShotInfo[i].m_fShotRadius = 1.0f;
        gaShotInfo[i].m_pEntShotOwner = NULL;
        gaShotInfo[i].m_fTimeExpires = 0.0f;
    }

    float fRandValue = -0.05f;
    for (i = 0; i < 20; i++)
    {
        ms_afRandTable[i] = fRandValue;
        fRandValue += 0.005f;
    }
}

void CShotInfo::Shutdown()
{
}

bool CShotInfo::AddShot(CEntity *pEntShotOwner, eWeaponType eShotType, CVector vecInitialPosition,
                        CVector vecTargetPosition)
{
    int32 i;
    int32 nRandTableIndex;
    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(eShotType, 1);

    i = 0;
    while (gaShotInfo[i].m_bShotActive && i < 100)
    {
        i++;
    }

    if (i == 100)
        return false;

    gaShotInfo[i].m_bShotActive = true;
    gaShotInfo[i].m_bSprayPaintDone = false;
    gaShotInfo[i].m_eShotType = eShotType;
    gaShotInfo[i].m_vecShotPosition = vecInitialPosition;

    gaShotInfo[i].m_vecShotVelocity = vecTargetPosition - vecInitialPosition;

    gaShotInfo[i].m_fShotRadius = pWeaponInfo->GetWeaponRadius();

    if (pWeaponInfo->GetWeaponSpread() != 0.0f)
    {
        nRandTableIndex = CGeneral::GetRandomNumber() % 20;
        gaShotInfo[i].m_vecShotVelocity.x += ms_afRandTable[nRandTableIndex] * pWeaponInfo->GetWeaponSpread();
        nRandTableIndex = CGeneral::GetRandomNumber() % 20;
        gaShotInfo[i].m_vecShotVelocity.y += ms_afRandTable[nRandTableIndex] * pWeaponInfo->GetWeaponSpread();
        nRandTableIndex = CGeneral::GetRandomNumber() % 20;
        gaShotInfo[i].m_vecShotVelocity.z += ms_afRandTable[nRandTableIndex];
    }

    gaShotInfo[i].m_vecShotVelocity.Normalise();

    if (pWeaponInfo->IsWeaponFlagSet(WEAPONINFO_RANDSPEED))
    {
        nRandTableIndex = CGeneral::GetRandomNumber() % 20;
        gaShotInfo[i].m_vecShotVelocity *= pWeaponInfo->GetWeaponSpeed() + ms_afRandTable[nRandTableIndex];
    }
    else
        gaShotInfo[i].m_vecShotVelocity *= pWeaponInfo->GetWeaponSpeed();

    gaShotInfo[i].m_pEntShotOwner = pEntShotOwner;
    gaShotInfo[i].m_fTimeExpires = (int32)(pWeaponInfo->GetWeaponLifeSpan() + CTimer::GetTimeInMilliseconds());

    return true;
}

void CShotInfo::Update()
{
    CWeaponInfo *pWeaponInfo;
    CShotInfo *pShotInfo;
    int32 i, nNumNearbyPeds;

    for (i = 0; i < 100; i++)
    {
        pShotInfo = &gaShotInfo[i];

        if (pShotInfo->m_pEntShotOwner && pShotInfo->m_pEntShotOwner->GetType() == ENTITY_TYPE_PED &&
            !((CPed *)pShotInfo->m_pEntShotOwner)->IsPointerValid())
            pShotInfo->m_pEntShotOwner = NULL;

        if (!pShotInfo->m_bShotActive)
            continue;

        pWeaponInfo = CWeaponInfo::GetWeaponInfo(pShotInfo->m_eShotType, 1);
        int32 nFlags = pWeaponInfo->GetWeaponFlags();

        if (pShotInfo->m_fTimeExpires < CTimer::GetTimeInMilliseconds())
            pShotInfo->m_bShotActive = false;

        if (nFlags & WEAPONINFO_SLOWSDOWN)
            pShotInfo->m_vecShotVelocity *= CMaths::Pow(0.96f, CTimer::ms_fTimeStep);

        if (nFlags & WEAPONINFO_EXPANDS)
            pShotInfo->m_fShotRadius += CTimer::ms_fTimeStep * 0.075f;

        pShotInfo->m_vecShotPosition += pShotInfo->m_vecShotVelocity * CTimer::ms_fTimeStep;

        if (pShotInfo->m_pEntShotOwner)
        {
            float fRadSqr;
            CPed *pThisPed;
            CVector vecPedPos;

            fRadSqr = CMaths::Max(pShotInfo->m_fShotRadius, 1.0f);

            CEntity **ppNearbyPeds = ((CPed *)pShotInfo->m_pEntShotOwner)->GetPedIntelligence()->GetNearbyPeds();

            for (nNumNearbyPeds = 16; nNumNearbyPeds > 0; nNumNearbyPeds--)
            {
                pThisPed = (CPed *)ppNearbyPeds[nNumNearbyPeds];

                if (pThisPed && pThisPed->IsPointerValid() && !pThisPed->m_nPedFlags.bInVehicle)
                {
                    vecPedPos = pThisPed->GetPosition() - pShotInfo->m_vecShotPosition;

                    if (!pThisPed->m_nPhysicalFlags.bNotDamagedByFlames && pThisPed->IsPedInControl() == true &&
                        vecPedPos.MagnitudeSqr() < fRadSqr)
                    {
                        if (pShotInfo->m_eShotType == WEAPONTYPE_SPRAYCAN ||
                            pShotInfo->m_eShotType == WEAPONTYPE_EXTINGUISHER)
                        {
                            if (!pShotInfo->m_bSprayPaintDone)
                            {
                                CVector2D vec2dPedDist =
                                    pShotInfo->m_pEntShotOwner->GetPosition() - pThisPed->GetPosition();
                                int32 dir = pThisPed->GetLocalDirection(vec2dPedDist);
                                CWeapon::GenerateDamageEvent(pThisPed, pShotInfo->m_pEntShotOwner,
                                                             pShotInfo->m_eShotType, pWeaponInfo->m_nDamage,
                                                             PED_SPHERE_CHEST, dir);
                                pShotInfo->m_bSprayPaintDone = true;
                            }
                        }
                        else
                            gFireManager.StartFire(pThisPed, pShotInfo->m_pEntShotOwner, 0.8f, 1, 7000, 100);
                    }
                }
            }
        }

        switch (pShotInfo->m_eShotType)
        {
        case WEAPONTYPE_SPRAYCAN:
            if (!pShotInfo->m_bSprayPaintDone)
            {
                CVector vecHitNormal;
                int SprayResult = CWorld::SprayPaintWorld(pShotInfo->m_vecShotPosition, vecHitNormal,
                                                          pShotInfo->m_fShotRadius * 1.5f, true);
                if (SprayResult)
                {
                    pShotInfo->m_bSprayPaintDone = true;
                    float fVelTowardTag = DotProduct(pShotInfo->m_vecShotVelocity, vecHitNormal);
                    pShotInfo->m_vecShotVelocity -= fVelTowardTag * vecHitNormal;
                    pShotInfo->m_vecShotVelocity *= 2.0f;
                    if (SprayResult == 2 && pShotInfo->m_pEntShotOwner == FindPlayerPed(-1))
                        AudioEngine.ReportFrontendAudioEvent(43, 0.0f, 1.0f);
                }
            }
            break;
        case WEAPONTYPE_EXTINGUISHER:
            if (!pShotInfo->m_bSprayPaintDone &&
                gFireManager.ExtinguishPointWithWater(pShotInfo->m_vecShotPosition, pShotInfo->m_fShotRadius, 2.0f) ==
                    true)
                pShotInfo->m_bSprayPaintDone = true;
            break;
        default:
            if (((CTimer::m_FrameCounter + i) & 3) == 0)
                CWorld::SetCarsOnFire(pShotInfo->m_vecShotPosition.x, pShotInfo->m_vecShotPosition.y,
                                      pShotInfo->m_vecShotPosition.z, 4.0f, pShotInfo->m_pEntShotOwner);
            CWorld::SetWorldOnFire(pShotInfo->m_vecShotPosition.x, pShotInfo->m_vecShotPosition.y,
                                   pShotInfo->m_vecShotPosition.z, 0.1f, pShotInfo->m_pEntShotOwner);
            break;
        }
    }
}

Bool8 CShotInfo::GetPositionOfPossibleFlame(UInt8 ShotIndex, CVector &vecFlamePosition)
{
    Bool8 bResult = false;
    vecFlamePosition = CVector(0.0f, 0.0f, 0.0f);

    if (gaShotInfo[ShotIndex].m_bShotActive && gaShotInfo[ShotIndex].m_eShotType == WEAPONTYPE_FLAMETHROWER)
    {
        vecFlamePosition = gaShotInfo[ShotIndex].m_vecShotPosition;
        bResult = true;
    }

    return bResult;
}
