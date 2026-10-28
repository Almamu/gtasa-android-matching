// Not matching yet (chunk #196). Drafted and matching: 36 of the unit's 47 functions. Left:
// - not drafted: the static initialiser (ms_PelletTestCol and the specialfx.h statics), Fire, FireInstantHit,
//   DoBulletImpact, FireInstantHitFromCar;
// - DoWeaponEffect: same instructions, but `this` lands in r8 instead of r4 (16 bytes longer);
// - FindNearestTargetEntityWithScreenCoors: same size; the screen-distance temporaries swap s0 and s2, and the
//   pTargetScreenX load is scheduled earlier;
// - DoTankDoomAiming: 4 bytes short; HorizontalDist's vsqrt and ShotGoingUpPerMeter * HorizontalDist are scheduled
//   before the tank's GetMatrix() instead of after it;
// - DoDriveByAutoAiming: same size; the constants 16 and 1 swap registers (r6 and sl);
// - FireProjectile: 24 bytes short; the original keeps pTargetEnt in a stack slot ([sp, #0x24]) and places the
//   TestSphereAgainstWorld miss (AddProjectile) out of line;
// - Update: 4 bytes long; the original lays out the reload-anim path before the timer-only path and puts the
//   MELEE_MADECONTACT case between them;
// - CVehicle::DoDriveByShootings: 32 bytes short; register allocation differs (sl/fp/sb/r8 permuted) and the
//   camera-looking block is laid out differently.
#include "Weapon.h"
#include "BulletInfo.h"
#include "explosion.h"
#include "ProjectileInfo.h"
#include "ShotInfo.h"
#include "WeaponEffects.h"
#include "WeaponInfo.h"
#include "../Audio/AEPedWeaponAudioEntity.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimBlendClumpData.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Audio/AudioEngine.h"
#include "../Collision/ColLine.h"
#include "../Collision/ColModel.h"
#include "../Collision/ColSphere.h"
#include "../Collision/ColTriangle.h"
#include "../Collision/ColPoint.h"
#include "../Collision/Collision.h"
#include "../Control/cheat.h"
#include "../Control/darkel.h"
#include "../Control/pickups.h"
#include "../Control/script.h"
#include "../Core/Camera.h"
#include "../Core/Crime.h"
#include "../Core/localisation.h"
#include "../Core/Fire.h"
#include "../Core/General.h"
#include "../Core/Haptics.h"
#include "../Core/Pools.h"
#include "../Core/SurfaceTable.h"
#include "../Core/Pad.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Effects/fx.h"
#include "../Effects/fxManager.h"
#include "../Effects/fxSystem.h"
#include "../Effects/fxUtils.h"
#include "../Event/EventGroup.h"
#include "../Event/Events.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/copped.h"
#include "../Peds/PedIntelligence.h"
#include "../Task/TaskTypes.h"
#include "../Renderer/Shadows.h"
#include "../Renderer/Coronas.h"
#include "../Renderer/Sprite.h"
#include "../Renderer/birds.h"
#include "../Renderer/pointlights.h"
#include "../Renderer/specialfx.h"
#include "../RwStuff/handy.h"
#include "../Vehicles/Automobile.h"
#include "../skeleton/skeleton.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/WaterLevel.h"
#include "../Vehicles/Vehicle.h"

float CWeapon::ms_fExtinguisherAimAngle = -0.34906587f;
float fPlayerAimScale = 0.75f;
float fPlayerAimScaleDist = 5.0f;
float fPlayerAimRotRate = 0.0062831854f;
float SHOTGUN_SPREAD_RATE = 0.05f;
int SHOTGUN_NUM_PELLETS = 15;
int SPAS_NUM_PELLETS = 8;
float PELLET_COL_SCALE_RATIO_MULT = 1.3f;
float fReloadAnimSampleFraction[5] = {0.5f, 0.7f, 0.75f, 0.75f, 0.7f};

bool CWeapon::ms_bPhotographHasBeenTaken;
bool CWeapon::ms_bTakePhoto;
int CWeapon::m_nTakePhotoFrames;
CColModel CWeapon::ms_PelletTestCol;

CWeapon::CWeapon(eWeaponType WeaponType, int32 nAmmoTotal)
{
    m_eWeaponType = WeaponType;
    m_eState = WEAPONSTATE_READY;
    m_nAmmoTotal = MIN(nAmmoTotal, 99999);
    m_nAmmoInClip = 0;
    Reload(NULL);
    m_nTimer = 0;
    m_bDontPlaceInHand = false;
    m_pWeaponFxSys = NULL;
    SetFirstPersonWeaponMode(false);
}

void CWeapon::InitialiseWeapons()
{
    CWeaponInfo::Initialise();
    CShotInfo::Initialise();
    CExplosion::Initialise();
    CProjectileInfo::Initialise();
    CBulletInfo::Initialise();
    ms_bPhotographHasBeenTaken = false;
    ms_bTakePhoto = false;
}

void CWeapon::ShutdownWeapons()
{
    CWeaponInfo::Shutdown();
    CShotInfo::Shutdown();
    CExplosion::Shutdown();
    CProjectileInfo::Shutdown();
    CBulletInfo::Shutdown();

    ms_PelletTestCol.RemoveCollisionVolumes();
}

void CWeapon::UpdateWeapons()
{
    CShotInfo::Update();
    CExplosion::Update();
    CProjectileInfo::Update();
    CBulletInfo::Update();
}

void CWeapon::Initialise(eWeaponType WeaponType, int32 nAmmoTotal, CPed *pOwnerPed)
{
    m_eWeaponType = WeaponType;
    m_eState = WEAPONSTATE_READY;
    m_nAmmoTotal = MIN(nAmmoTotal, 99999);
    m_nAmmoInClip = 0;
    Reload(pOwnerPed);
    m_nTimer = 0;

    int32 id = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD)->GetModelId();
    int32 id2 = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD)->GetModelId2();
    if (id != -1)
    {
        CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(id);
        pModelInfo->AddRef();
    }
    if (id2 != -1)
    {
        CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(id2);
        pModelInfo->AddRef();
    }

    m_pWeaponFxSys = NULL;
    m_bDontPlaceInHand = false;
}

void CWeapon::Shutdown()
{
    int32 id = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD)->GetModelId();
    if (id != -1)
        CModelInfo::GetModelInfo(id)->RemoveRef();
    id = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD)->GetModelId2();
    if (id != -1)
        CModelInfo::GetModelInfo(id)->RemoveRef();

    m_eWeaponType = WEAPONTYPE_UNARMED;
    m_eState = WEAPONSTATE_READY;
    m_nAmmoInClip = 0;
    m_nAmmoTotal = 0;
    m_nTimer = 0;
}

bool CWeapon::FireFromCar(CVehicle *pVehicle, bool LeftIsTrue_FalseIsRight, bool RightIsTrue_ForceForBikes)
{
    if (m_eState != WEAPONSTATE_READY && m_eState != WEAPONSTATE_FIRING)
        return false;
    if (m_nAmmoInClip <= 0)
        return false;

    FireInstantHitFromCar(pVehicle, LeftIsTrue_FalseIsRight, RightIsTrue_ForceForBikes);

    if (pVehicle->pDriver)
        pVehicle->pDriver->m_PedWeaponAudioEntity.AddAudioEvent(145);

    if (FindPlayerVehicle(-1, false) == pVehicle)
        CHaptics::PlayEffect(2, 3);

    if (!CCheat::IsCheatActive(CCheat::AMMO_CHEAT))
    {
        if (m_nAmmoInClip > 0)
            m_nAmmoInClip--;
        if (m_nAmmoTotal > 0 && m_nAmmoTotal < 25000 &&
            (pVehicle->GetStatus() != STATUS_PLAYER || CStats::GetPercentageProgress() < 100.0f))
            m_nAmmoTotal--;
    }

    m_eState = WEAPONSTATE_FIRING;
    if (m_nAmmoInClip == 0)
    {
        if (m_nAmmoTotal == 0)
            return true;
        m_eState = WEAPONSTATE_RELOADING;
        m_nTimer = CTimer::GetTimeInMilliseconds() +
                   CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD)->GetWeaponReloadTime();
        return true;
    }
    m_nTimer = CTimer::GetTimeInMilliseconds() + 1000;
    return true;
}

void CWeapon::AddGunshell(CEntity *pEntity, const CVector &posGunshell, const CVector2D &dirGunshell,
                          float fGunshellSize)
{
    if (pEntity == NULL)
        return;

    if (!pEntity->GetIsOnScreen())
        return;

    CVector vec = TheCamera.GetPosition() - pEntity->GetPosition();
    if (vec.MagnitudeSqr() > 100.0f)
        return;

    CVector gunshellSpeed;
    gunshellSpeed.x = dirGunshell.x * 20.0f * 0.05f;
    gunshellSpeed.y = dirGunshell.y * 20.0f * 0.05f;
    gunshellSpeed.z = CGeneral::GetRandomNumberInRange(0.02f, 0.08f) * 20.0f;

    const int32 rot_spd = CGeneral::GetRandomNumberInRange(-10, 10);

    FxPrtMult_c fxMults(0.5f, 0.5f, 0.5f, 1.0f, fGunshellSize, 1.0f, 1.0f);
    if (m_eWeaponType == WEAPONTYPE_SHOTGUN || m_eWeaponType == WEAPONTYPE_SPAS12_SHOTGUN)
    {
        fxMults.m_red = 0.6f;
        fxMults.m_green = 0.1f;
        fxMults.m_blue = 0.1f;
    }

    g_fx.m_fxSysGunshell->AddParticle((RwV3d *)&posGunshell, (RwV3d *)&gunshellSpeed, 0.0f, &fxMults, -1.0f, 1.2f, 0.6f,
                                      0);
}

bool8 CWeapon::GenerateDamageEvent(CPed *pHitPed, CEntity *pEntity, eWeaponType WeaponType, Int32 WeaponDamage,
                                   ePedPieceTypes PieceType, Int32 dir)
{
    bool8 bReturnVal;

    CPedDamageResponseCalculator damageResponseCalculator(pEntity, (float)WeaponDamage, WeaponType, PieceType, false);
    CEventDamage event(pEntity, CTimer::GetTimeInMilliseconds(), WeaponType, PieceType, dir, false,
                       pHitPed->m_nPedFlags.bInVehicle);

    if (pHitPed->m_nHealth <= 0.0f && CLocalisation::Blood() && CLocalisation::KickingWhenDown() &&
        pHitPed->GetPedIntelligence()->GetTaskActiveSimplest() &&
        pHitPed->GetPedIntelligence()->GetTaskActiveSimplest()->GetTaskType() == CTaskTypes::TASK_SIMPLE_DEAD)
    {
        CAnimBlendAssociation *pNewAnim;
        // 0x800: ABA_FLAG_USER4
        if (RpAnimBlendClumpGetFirstAssociation((RpClump *)pHitPed->GetRwObject(), 0x800))
            pNewAnim = CAnimManager::BlendAnimation((RpClump *)pHitPed->GetRwObject(), ANIM_STD_PED,
                                                    ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
        else
            pNewAnim =
                CAnimManager::BlendAnimation((RpClump *)pHitPed->GetRwObject(), ANIM_STD_PED, ANIM_STD_HIT_FLOOR, 8.0f);
        if (pNewAnim)
        {
            pNewAnim->SetCurrentTime(0.0f);
            // ABA_FLAG_ISPLAYING, ABA_FLAG_ISFINISHAUTOREMOVE
            pNewAnim->SetFlag(1);
            pNewAnim->ClearFlag(8);
        }
        return true;
    }

    if (!pHitPed->IsAlive())
        return true;

    if (!event.AffectsPed(pHitPed))
        return false;

    if (FindPlayerPed(-1) == pEntity)
        CCrime::ReportCrime(CRIME_HIT_PED, pHitPed, (CPed *)pEntity);

    damageResponseCalculator.ComputeDamageResponse(pHitPed, event.GetDamageResponseData(), true);

    bReturnVal = true;
    if (CWeaponInfo::GetWeaponInfo(WeaponType, WEAPONSKILL_STD)->GetWeaponFireType() == FIRETYPE_MELEE ||
        (pEntity && WeaponType == WEAPONTYPE_FALL && pEntity->GetIsTypeObject()))
    {
        if (!pHitPed->m_nPedFlags.bInVehicle)
        {
            if (pHitPed->m_nHealth <= 0.0f)
                event.ComputeDeathAnim(pHitPed, true);
            else
                event.ComputeDamageAnim(pHitPed, true);

            CAnimBlendAssociation *pAnim;
            if (event.GetAnimId() >= ANIM_STD_HITBYGUN_FRONT && event.GetAnimId() <= ANIM_STD_HITBYGUN_RIGHT)
            {
                pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pHitPed->GetRwObject(), event.GetAnimId());
                if (pAnim == NULL)
                    pAnim = CAnimManager::AddAnimation((RpClump *)pHitPed->GetRwObject(), event.GetAnimGroup(),
                                                       event.GetAnimId());
                pAnim->SetBlendAmount(0.0f);
                pAnim->SetBlendDelta(event.GetAnimBlend());
                pAnim->SetSpeed(event.GetAnimSpeed());
                pAnim->SetCurrentTime(0.0f);
                event.SetAnimAdded();
            }
            else if (event.GetAnimId() != ANIM_STD_NUM && event.GetAnimId() != ANIM_DOOR_OPENLEFT)
            {
                pAnim = CAnimManager::BlendAnimation((RpClump *)pHitPed->GetRwObject(), event.GetAnimGroup(),
                                                     event.GetAnimId(), event.GetAnimBlend());
                pAnim->SetSpeed(event.GetAnimSpeed());
                event.SetAnimAdded();
            }
            else
            {
                bReturnVal = event.GetAnimId() != ANIM_DOOR_OPENLEFT;
            }
        }
    }

    {
        bool bIsStealthKill = false;
        if (pEntity && pEntity->GetType() == ENTITY_TYPE_PED)
        {
            CPed *pInflictorPed = (CPed *)pEntity;
            CTask *pTaskActive = pInflictorPed->GetPedIntelligence()->GetTaskActive();
            if (pTaskActive && pTaskActive->GetTaskType() == CTaskTypes::TASK_SIMPLE_STEALTH_KILL)
                bIsStealthKill = true;
            else if (WeaponType == WEAPONTYPE_PISTOL_SILENCED)
                bIsStealthKill = true;
        }
        event.SetIsStealthMode(bIsStealthKill);
    }

    if (!pHitPed->m_nPedFlags.bInVehicle || pHitPed->m_nHealth <= 0.0f ||
        !(pHitPed->GetPedIntelligence()->GetTaskActive() &&
          pHitPed->GetPedIntelligence()->GetTaskActive()->GetTaskType() == CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY))
        pHitPed->GetPedIntelligence()->AddEvent(event, false);

    return bReturnVal;
}

bool CWeapon::FireProjectile(CEntity *pEntity, CVector *pPosn, CEntity *pTargetEnt, CVector *pTargetPosn,
                             float fThrowForce)
{
    CVector vecStart;
    CVector vecEnd;
    eWeaponType FireWeaponType;

    FireWeaponType = m_eWeaponType;

    if (m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER || m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER_HS)
    {
        vecStart = *pPosn;

        if (m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER_HS)
            FireWeaponType = WEAPONTYPE_ROCKET_HS;
        else
            FireWeaponType = WEAPONTYPE_ROCKET;

        if (pEntity->GetIsTypePed() && ((CPed *)pEntity)->IsPlayer())
        {
            if (!(TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_SNIPER ||
                  TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
                  TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
                  TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
                  TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
                  TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
                  TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAMERA ||
                  TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_HS ||
                  TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT_HS))
                return false;

            *pPosn += TheCamera.Cams[TheCamera.ActiveCam].Front;
        }
        else
            *pPosn += pEntity->GetMatrix().GetForward();

        if (pEntity->GetIsTypePed())
        {
            if (((CPed *)pEntity)->IsPlayer())
            {
                CPlayerPedData *pPlayerPedData = ((CPed *)pEntity)->GetPlayerData();

                if (m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER_HS && CWeaponEffects::IsLockedOn(0) &&
                    pPlayerPedData->m_FireHSMissilePressedTime)
                {
                    CEntity *pTargetEntity =
                        PickTargetForHeatSeekingMissile(pEntity->GetPosition(), pEntity->GetMatrix().GetForward(), 1.2f,
                                                        pEntity, false, pPlayerPedData->m_LastHSMissileTarget);

                    uint32 delta_ms = CTimer::GetTimeInMilliseconds() - pPlayerPedData->m_FireHSMissilePressedTime;
                    if (pTargetEntity && pTargetEntity == pPlayerPedData->m_LastHSMissileTarget && delta_ms > 1500)
                    {
                        gCrossHair[0].m_red = 255;
                        gCrossHair[0].m_green = 0;
                        gCrossHair[0].m_blue = 0;
                        gCrossHair[0].m_bLockedOn = true;
                        gCrossHair[0].clearTargetTimer = 0;

                        pTargetEnt = pTargetEntity;
                    }
                    else
                    {
                        FireWeaponType = WEAPONTYPE_ROCKET;
                        pTargetEnt = NULL;
                    }
                }
                else
                {
                    FireWeaponType = WEAPONTYPE_ROCKET;
                    pTargetEnt = NULL;
                }
            }
            else if (pTargetEnt || pTargetPosn)
            {
                CVector vecDirn;
                vecDirn = (pTargetEnt ? pTargetEnt->GetPosition() : *pTargetPosn) - vecStart;
                vecDirn.Normalise();
                vecDirn *= 8.0f;
                vecDirn += vecStart;

                CWorld::pIgnoreEntity = pEntity;
                if (!CWorld::GetIsLineOfSightClear(vecStart, vecDirn, true, false, false, false, false, false, false))
                {
                    CWorld::pIgnoreEntity = NULL;
                    return false;
                }
                CWorld::pIgnoreEntity = NULL;
            }
        }

        vecEnd = *pPosn;
    }
    else
    {
        float fIniForwardPos = DotProduct(*pPosn - pEntity->GetPosition(), pEntity->GetMatrix().GetForward());
        if (fIniForwardPos < 0.3f)
            *pPosn += (0.3f - fIniForwardPos) * pEntity->GetMatrix().GetForward();

        vecEnd = *pPosn;

        if (pPosn->z - pEntity->GetPosition().z > 0.0f)
            vecEnd += 0.6f * pEntity->GetMatrix().GetForward();

        vecStart = *pPosn - pEntity->GetPosition();
        float fDotForward = DotProduct(vecStart, pEntity->GetMatrix().GetForward());
        vecStart = *pPosn - fDotForward * pEntity->GetMatrix().GetForward();
    }

    CWorld::pIgnoreEntity = pEntity;

    if (CWorld::GetIsLineOfSightClear(vecStart, vecEnd, true, true, false, true, false, false, false))
    {
        if (FireWeaponType == WEAPONTYPE_ROCKET && (pTargetEnt || pTargetPosn))
        {
            CVector vecDirn;
            vecDirn = (pTargetEnt ? pTargetEnt->GetPosition() : *pTargetPosn) - vecStart;
            vecDirn.Normalise();
            CProjectileInfo::AddProjectile(pEntity, WEAPONTYPE_ROCKET, *pPosn, fThrowForce, &vecDirn, pTargetEnt);
        }
        else
            CProjectileInfo::AddProjectile(pEntity, FireWeaponType, *pPosn, fThrowForce, NULL, pTargetEnt);
    }
    else
    {
        if (FireWeaponType != WEAPONTYPE_GRENADE && FireWeaponType != WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
            CProjectileInfo::RemoveNotAdd(pEntity, FireWeaponType, *pPosn);
        else if (pEntity->GetIsTypePed())
        {
            vecStart = pEntity->GetPosition() - pEntity->GetMatrix().GetForward();
            vecStart.z -= 0.4f;
            if (!CWorld::TestSphereAgainstWorld(vecStart, 0.3f, NULL, false, false, true, false, false, false))
                CProjectileInfo::AddProjectile(pEntity, FireWeaponType, vecStart, 0.0f, NULL, pTargetEnt);
            else
                CProjectileInfo::RemoveNotAdd(pEntity, FireWeaponType, *pPosn);
        }
    }

    CWorld::pIgnoreEntity = NULL;

    if (pEntity->GetIsTypePed())
    {
        CCrime::ReportCrime(CRIME_CAUSE_EXPLOSION, pEntity, (CPed *)pEntity);
        g_InterestingEvents.Add(CInterestingEvents::EGunshotFired, pEntity);
    }
    else if (pEntity->GetIsTypeVehicle() && ((CVehicle *)pEntity)->pDriver)
    {
        CCrime::ReportCrime(CRIME_POSSESSION_GUN, pEntity, ((CVehicle *)pEntity)->pDriver);
        g_InterestingEvents.Add(CInterestingEvents::EGunshotFired, ((CVehicle *)pEntity)->pDriver);
    }

    CVector vecShotVector;
    if (pTargetEnt)
        vecShotVector = pTargetEnt->GetPosition();
    else if (pTargetPosn)
        vecShotVector = *pTargetPosn;
    else
        vecShotVector = *pPosn;

    CEventGunShot eventGunShot(pEntity, *pPosn, vecShotVector,
                               m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED || m_eWeaponType == WEAPONTYPE_TEARGAS);
    GetEventGlobalGroup()->Add(eventGunShot, false);

    return true;
}

bool CWeapon::FireAreaEffect(CEntity *pEntity, CVector *pPosn, CEntity *pTargetEnt, CVector *pTargetPosn)
{
    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD);
    CVector vecShotVector, vecShotDestination;

    CVector vecShotOrigin = *pPosn;

    float fShotHeading;
    if (pTargetEnt)
        fShotHeading = CGeneral::GetAngleBetweenPoints(pTargetEnt->GetPosition().x, pTargetEnt->GetPosition().y,
                                                       vecShotOrigin.x, vecShotOrigin.y);
    else if (pTargetPosn)
        fShotHeading =
            CGeneral::GetAngleBetweenPoints(pTargetPosn->x, pTargetPosn->y, vecShotOrigin.x, vecShotOrigin.y);
    else
        fShotHeading = pEntity->GetHeading() * 180.0f / PI;

    if (pTargetEnt || pTargetPosn)
    {
        vecShotDestination = CVector(0.0f, 0.0f, 0.0f);

        if (pTargetPosn)
            vecShotDestination = *pTargetPosn;
        else if (pTargetEnt->GetIsTypePed())
            // 3: BONE_SPINE1
            ((CPed *)pTargetEnt)->GetBonePosition(vecShotDestination, 3, false);
        else
            vecShotDestination = pTargetEnt->GetPosition();

        vecShotVector = vecShotDestination - vecShotOrigin;
        vecShotVector.Normalise();
    }
    else if (pEntity == FindPlayerPed(-1) && TheCamera.Cams[0].Using3rdPersonMouseCam())
    {
        CVector vecStartPos;
        TheCamera.Find3rdPersonCamTargetVector(pWeaponInfo->GetWeaponRange(), vecShotOrigin, vecStartPos,
                                               vecShotDestination);

        vecShotVector = vecShotDestination - vecStartPos;
        vecShotVector = vecShotVector / pWeaponInfo->GetWeaponRange();
    }
    else
    {
        // the original's degrees-to-radians factor is 0x3c8efa0c, a few ULPs below PI / 180.0f; its spelling is unknown
        vecShotVector.x = -CMaths::Sin(fShotHeading * 0.017453216f);
        vecShotVector.y = CMaths::Cos(fShotHeading * 0.017453216f);
        vecShotVector.z = 0.0f;

        if (pEntity->GetIsTypePed() && ((CPed *)pEntity)->GetPlayerData())
        {
            vecShotVector.z = -CMaths::Tan(((CPed *)pEntity)->GetPlayerData()->m_fLookPitch);
            vecShotVector.Normalise();
        }

        vecShotDestination = vecShotVector + vecShotOrigin;
    }

    CShotInfo::AddShot(pEntity, m_eWeaponType, vecShotOrigin, vecShotDestination);

    DoWeaponEffect(vecShotOrigin, vecShotVector);

    if (m_eWeaponType == WEAPONTYPE_FLAMETHROWER && (CGeneral::GetRandomNumber() & 3) == 2)
    {
        if (CCreepingFire::TryToStartFireAtCoors(vecShotVector * CGeneral::GetRandomNumberInRange(3.5f, 6.0f) +
                                                     vecShotOrigin + CVector(0.0f, 0.0f, 0.5f),
                                                 0, true, false, 2.3f))
        {
            // 216: fires started
            CStats::IncrementStat(216, 1.0f);
        }
    }

    CCrime::ReportCrime(CRIME_POSSESSION_GUN, NULL, (CPed *)pEntity);

    return true;
}

bool CWeapon::LaserScopeDot(CVector *ScreenCoords, float *fScale)
{
    CVector vecShotVector, vecShotOrigin, vecPos;
    CColPoint colPoint;
    CEntity *pHitEntity = NULL;
    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD);
    float fRange = pWeaponInfo->GetWeaponRange();

    vecShotOrigin = TheCamera.Cams[TheCamera.ActiveCam].Front * 0.5f + TheCamera.Cams[TheCamera.ActiveCam].Source;
    vecShotVector = TheCamera.Cams[TheCamera.ActiveCam].Front;
    vecShotVector.Normalise();
    vecShotVector *= fRange;
    vecShotVector += vecShotOrigin;

    if (CWorld::ProcessLineOfSight(vecShotOrigin, vecShotVector, colPoint, pHitEntity, true, true, true, true, false,
                                   false, false, false))
    {
        RwV3d ScreenPos = colPoint.GetPosition();
        float ScaleX, ScaleY;

        if (CSprite::CalcScreenCoors(colPoint.GetPosition(), &ScreenPos, &ScaleX, &ScaleY, true, true))
        {
            ScreenCoords->x = ScreenPos.x;
            ScreenCoords->y = ScreenPos.y;
            ScreenCoords->z = ScreenPos.z;
            *fScale = ScaleX / 20.0f;

            CCoronas::RegisterCorona((u_native)this + 7, NULL, 128, 0, 0, 255, colPoint.GetPosition(), 1.2f, 50.0f,
                                     (UInt8)0, 0, 1, 0, 1, 0.0f, false, 1.5f, false, 15.0f, false, false);
            return true;
        }
    }
    return false;
}

bool CWeapon::FireSniper(CPed *pEntity, CEntity *pTargetEnt, CVector *pTargetPosn)
{
    CWeaponInfo *pWeaponInfo;
    CVector vecShotVelocity, vecShotOrigin;
    bool bFiredByPlayer = false;

    if (pEntity == FindPlayerPed(-1))
    {
        bFiredByPlayer = true;

        if (!(TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_SNIPER ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAMERA ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_HS ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT_HS))
            return false;
    }

    pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD);

    vecShotOrigin = TheCamera.Cams[TheCamera.ActiveCam].Source;
    vecShotVelocity = TheCamera.Cams[TheCamera.ActiveCam].Front;

    if (DotProduct(TheCamera.Cams[TheCamera.ActiveCam].Front, CVector(0.0f, -0.9894f, 0.145f)) > 0.997f)
    {
        CCoronas::MoonSize = (CCoronas::MoonSize + 1) & 7;
    }

    vecShotVelocity.Normalise();
    vecShotVelocity *= 16.0f;

    CBulletInfo::AddBullet(pEntity, m_eWeaponType, vecShotOrigin, vecShotVelocity);

    if (pEntity->GetPedType() == PEDTYPE_PLAYER1 || pEntity->GetPedType() == PEDTYPE_PLAYER2)
    {
        CPad::GetPad(pEntity->GetPedType())
            ->StartShake_Distance(240, 128, FindPlayerPed(-1)->GetPosition().x, FindPlayerPed(-1)->GetPosition().y,
                                  FindPlayerPed(-1)->GetPosition().z);

        CamShakeNoPos(&TheCamera, 0.2f);
    }

    if (pEntity->GetIsTypePed())
        CCrime::ReportCrime(CRIME_POSSESSION_GUN, pEntity, pEntity);
    else if (pEntity->GetIsTypeVehicle() && ((CVehicle *)pEntity)->pDriver)
        CCrime::ReportCrime(CRIME_POSSESSION_GUN, pEntity, ((CVehicle *)pEntity)->pDriver);

    CEventGunShot eventGunShot(pEntity, vecShotOrigin, vecShotVelocity * 40.0f + vecShotOrigin,
                               m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED || m_eWeaponType == WEAPONTYPE_TEARGAS);
    GetEventGlobalGroup()->Add(eventGunShot, false);
    vecShotVelocity.Normalise();
    CEventGunShotWhizzedBy eventGunShotWhizzedBy(pEntity, vecShotOrigin, vecShotVelocity * 40.0f + vecShotOrigin,
                                                 m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED ||
                                                     m_eWeaponType == WEAPONTYPE_TEARGAS);
    GetEventGlobalGroup()->Add(eventGunShotWhizzedBy, false);

    g_InterestingEvents.Add(CInterestingEvents::EGunshotFired, pEntity);

    return true;
}

bool CWeapon::TakePhotograph(CEntity *pEntity, CVector *cameraPos)
{
    CVector vecShotOrigin, vecShotVelocity;

    if (cameraPos)
    {
        CVector offset;
        FxSystem_c *pFxSys = g_fxMan.CreateFxSystem("camflash", (RwV3d *)cameraPos, NULL, false);
        if (pFxSys)
        {
            pFxSys->PlayAndKill();
        }
    }

    if (TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_CAMERA)
        return false;

    CPickups::PictureTaken();

    ms_bPhotographHasBeenTaken = true;
    ms_bTakePhoto = true;
    m_nTakePhotoFrames = 2;

    // 166: photographs taken
    CStats::IncrementStat(166, 1.0f);

    CPedPool &pool = CPools::GetPedPool();
    CPed *pPed;
    int32 i;
    float Distance, ScaleX, ScaleY;
    RwV3d ScreenCoors, PedCoors, ObjectCoors;
    CColPoint colPoint;
    CEntity *pHitEntity;

    i = pool.GetSize();
    while (i--)
    {
        pPed = pool.GetSlot(i);
        if (pPed)
        {
            Distance = (pPed->GetPosition() - TheCamera.GetPosition()).Magnitude();

            if (Distance < 125.0f)
            {
                // 5: BONE_HEAD
                pPed->GetBonePosition(PedCoors, 5, false);

                if (CSprite::CalcScreenCoors(PedCoors, &ScreenCoors, &ScaleX, &ScaleY, false, true))
                {
                    if (ScreenCoors.x > RsGlobal.screenWidth * 0.1f && ScreenCoors.x < RsGlobal.screenWidth * 0.9f &&
                        ScreenCoors.y > RsGlobal.screenHeight * 0.1f && ScreenCoors.y < RsGlobal.screenHeight * 0.9f)
                    {
                        CVector PullIn;
                        PullIn = TheCamera.GetPosition() - CVector(PedCoors);
                        PullIn.Normalise();
                        PullIn *= 1.5f;
                        PedCoors.x += PullIn.x;
                        PedCoors.y += PullIn.y;
                        PedCoors.z += PullIn.z;

                        if (!CWorld::ProcessLineOfSight(TheCamera.m_cameraMatrix.GetForward() * 2.0f +
                                                            TheCamera.GetPosition(),
                                                        CVector(PedCoors), colPoint, pHitEntity, true, true, true, true,
                                                        true, true, false, false) ||
                            pHitEntity == pPed)
                        {
                            pPed->m_nPedFlags.bHasBeenPhotographed = true;
                        }
                    }
                }
            }
        }
    }

    CObjectPool &obj_pool = CPools::GetObjectPool();
    CObject *pObject;

    i = obj_pool.GetSize();
    while (i--)
    {
        pObject = obj_pool.GetSlot(i);
        if (pObject)
        {
            ObjectCoors = pObject->GetPosition();
            Distance = (CVector(ObjectCoors) - TheCamera.GetPosition()).Magnitude();

            if (Distance < 125.0f)
            {
                if (CSprite::CalcScreenCoors(ObjectCoors, &ScreenCoors, &ScaleX, &ScaleY, false, true))
                {
                    if (ScreenCoors.x > RsGlobal.screenWidth * 0.1f && ScreenCoors.x < RsGlobal.screenWidth * 0.9f &&
                        ScreenCoors.y > RsGlobal.screenHeight * 0.1f && ScreenCoors.y < RsGlobal.screenHeight * 0.9f)
                    {
                        if (!CWorld::ProcessLineOfSight(TheCamera.m_cameraMatrix.GetForward() * 2.0f +
                                                            TheCamera.GetPosition(),
                                                        CVector(ObjectCoors), colPoint, pHitEntity, true, true, true,
                                                        true, true, true, false, false) ||
                            pHitEntity == pObject)
                        {
                            pObject->m_nObjectFlags.bHasBeenPhotographed = true;
                        }
                    }
                }
            }
        }
    }

    return true;
}

bool CWeapon::FireM16_1stPerson(CPed *pEntity)
{
    CWeaponInfo *pWeaponInfo;
    CVector vecShotTarget, vecShotOrigin, HeliCollCoors;
    CColPoint colPoint;
    CEntity *pHitEntity;
    CVector2D vec2DShotVector;

    if (!(TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_SNIPER ||
          TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
          TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
          TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
          TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
          TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
          TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAMERA ||
          TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
          TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_HS ||
          TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT_HS))
        return false;

    pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD);

    vecShotOrigin = TheCamera.Cams[TheCamera.ActiveCam].Source;
    vecShotTarget = vecShotOrigin + TheCamera.Cams[TheCamera.ActiveCam].Front * 3.0f * pWeaponInfo->GetWeaponRange();

    CWorld::bIncludeDeadPeds = true;
    CWorld::bIncludeCarTyres = true;
    CWorld::bIncludeBikers = true;
    CWorld::pIgnoreEntity = pEntity;
    if (ProcessLineOfSight(vecShotOrigin, vecShotTarget, colPoint, pHitEntity, m_eWeaponType, pEntity, true, true, true,
                           true, true, false, false))
    {
        CheckForShootingVehicleOccupant(&pHitEntity, &colPoint, m_eWeaponType, vecShotOrigin, vecShotTarget);
    }
    CWorld::bIncludeDeadPeds = false;
    CWorld::bIncludeCarTyres = false;
    CWorld::bIncludeBikers = false;
    CWorld::pIgnoreEntity = NULL;

    if (pHitEntity)
    {
        if ((colPoint.GetPosition() - vecShotOrigin).Magnitude2D() >
            TargetWeaponRangeMultiplier(pHitEntity, pEntity) * pWeaponInfo->GetWeaponRange())
        {
            pHitEntity = NULL;
        }
    }

    DoBulletImpact(pEntity, pHitEntity, &vecShotOrigin, &vecShotTarget, &colPoint, 0);

    int32 nHeliDamage;

    if (pEntity->GetPedType() == PEDTYPE_PLAYER1 || pEntity->GetPedType() == PEDTYPE_PLAYER2)
    {
        float fCameraShakeMult;
        if (m_eWeaponType == WEAPONTYPE_AK47)
            fCameraShakeMult = 0.00015f;
        else if (m_eWeaponType == WEAPONTYPE_M4)
            fCameraShakeMult = 0.0003f;
        else
            fCameraShakeMult = 0.0002f;

        if (FindPlayerPed(-1)->m_nPedFlags.bIsDucking || FindPlayerPed(-1)->m_pAttachToEntity)
            fCameraShakeMult *= 0.3f;

        TheCamera.Cams[TheCamera.ActiveCam].Beta += fCameraShakeMult * ((CGeneral::GetRandomNumber() & 127) - 64);
        TheCamera.Cams[TheCamera.ActiveCam].Alpha += fCameraShakeMult * ((CGeneral::GetRandomNumber() & 127) - 64);

        uint8 nFreq = 130 + MIN(1.0, MAX(0.0, (20.0 - pWeaponInfo->GetWeaponFiringRate()) / 80.0)) * 80.0;
        uint16 nLength = CTimer::GetTimeStep() * 20000.0f / nFreq;
        CPad::GetPad(pEntity->GetPedType())->StartShake(nLength, nFreq, 0);
    }

    return true;
}

void CWeapon::SetUpPelletCol(int nNumPellets, CEntity *pEntity, CEntity *pHitEntity, CVector &vecStart,
                             CColPoint &colPoint, CMatrix &testMat)
{
    if (ms_PelletTestCol.GetCollisionData() == NULL)
    {
        ms_PelletTestCol.AllocateData(0, 0, 15, 0, 0, false);

        ms_PelletTestCol.m_level = 0;
        ms_PelletTestCol.SetBoundOffset(CVector(0.0f, 0.0f, 0.0f));
        ms_PelletTestCol.SetBoundRadius(1.0f);
    }

    CCollisionData *pColData = ms_PelletTestCol.GetCollisionData();
    CVector vecShot = colPoint.GetPosition() - vecStart;

    float fRad = PELLET_COL_SCALE_RATIO_MULT * CWorld::fWeaponSpreadRate * vecShot.Magnitude();

    CVector vecPos(0.0f, -fRad, 0.0f);
    pColData->GetLine(0).m_vecStart = vecPos;
    vecPos.y = fRad;
    pColData->GetLine(0).m_vecEnd = vecPos;

    for (int i = 1; i < nNumPellets; i++)
    {
        float fAngle = CGeneral::GetRandomNumberInRange(-PI, PI);
        float fMag = CGeneral::GetRandomNumberInRange(fRad * 0.2f, fRad);

        vecPos.x = CMaths::Cos(fAngle) * fMag;
        vecPos.y = fRad * -2.0f;
        vecPos.z = CMaths::Sin(fAngle) * fMag;
        pColData->GetLine(i).m_vecStart = vecPos;
        vecPos.y = fRad * 2.0f;
        pColData->GetLine(i).m_vecEnd = vecPos;
    }

    pColData->m_nNoOfLines = nNumPellets;

    ms_PelletTestCol.SetBoundRadius(fRad * 2.5f);
    ms_PelletTestCol.SetBoundBoxMin(CVector(-fRad, fRad * -2.0f, -fRad));
    ms_PelletTestCol.SetBoundBoxMax(CVector(fRad, fRad * 2.0f, fRad));

    if (pHitEntity->GetIsTypeBuilding())
    {
        testMat.GetForward() = -colPoint.GetNormal();
        if (CMaths::Abs(colPoint.GetNormal().x) < 0.9f)
            testMat.GetRight() = CrossProduct(colPoint.GetNormal(), CVector(1.0f, 0.0f, 0.0f));
        else
            testMat.GetRight() = CrossProduct(colPoint.GetNormal(), CVector(0.0f, 1.0f, 0.0f));
    }
    else
    {
        vecShot.Normalise();
        testMat.GetForward() = vecShot;
        if (CMaths::Abs(vecShot.z) > 0.9f)
        {
            if (pEntity->GetIsTypePed())
                testMat.GetRight() = CrossProduct(pEntity->GetMatrix().GetForward(), vecShot);
            else
                testMat.GetRight() = CrossProduct(vecShot, CVector(1.0f, 0.0f, 0.0f));
        }
        else
            testMat.GetRight() = CrossProduct(vecShot, CVector(0.0f, 0.0f, 1.0f));
    }

    testMat.GetRight().Normalise();
    testMat.GetUp() = CrossProduct(testMat.GetRight(), testMat.GetForward());
    testMat.GetTranslate() = colPoint.GetPosition();

    if (!pHitEntity->GetIsTypeBuilding())
        testMat.GetTranslate() += -fRad * testMat.GetForward() * DotProduct(testMat.GetForward(), colPoint.GetNormal());
}

void CWeapon::FireInstantHitFromCar2(CVector vecShotOrigin, CVector vecShotTarget, CVehicle *pVehicle,
                                     CEntity *pShotOwner)
{
    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD);
    CEntity *pHitEntity = NULL;

    CColPoint colPoint;

    CCrime::ReportCrime(CRIME_POSSESSION_GUN, FindPlayerPed(-1), FindPlayerPed(-1));

    CEventGunShot eventGunShot(pShotOwner ? pShotOwner : pVehicle, vecShotOrigin, vecShotTarget,
                               m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED || m_eWeaponType == WEAPONTYPE_TEARGAS);
    GetEventGlobalGroup()->Add(eventGunShot, false);

    g_InterestingEvents.Add(CInterestingEvents::EGunshotFired, pShotOwner);

    CPointLights::AddLight(0, vecShotOrigin, CVector(0.0f, 0.0f, 0.0f), 3.0f, 0.25f, 0.22f, 0.0f, 0, false, NULL);

    CWorld::bIncludeBikers = true;
    CWorld::pIgnoreEntity = pVehicle;
    ProcessLineOfSight(vecShotOrigin, vecShotTarget, colPoint, pHitEntity, m_eWeaponType, pShotOwner, true, true, true,
                       true, true, false, false);
    CWorld::ResetLineTestOptions();

    DoBulletImpact(pShotOwner, pHitEntity, &vecShotOrigin, &vecShotTarget, &colPoint, 0);
}

void CWeapon::DoDoomAiming(CEntity *pEntity, CVector *pShotOrigin, CVector *pShotTarget)
{
    CEntity *ppResults[16];
    int16 nNum, i, BestOne;
    float BestDist = 10000.0f, Dist;
    float ShotDist, TargetDist, TargetZ;
    float HorizontalDist, VerticalDist;

    CWorld::FindObjectsInRange(*pShotOrigin, (*pShotTarget - *pShotOrigin).Magnitude(), true, &nNum, 15, ppResults,
                               false, true, true, false, false);

    for (i = 0; i < nNum; i++)
    {
        if (ppResults[i] != pEntity && ((CPed *)pEntity)->CanSeeEntity(ppResults[i], PI / 8.0f))
        {
            if (ppResults[i]->GetStatus() != STATUS_WRECKED && ppResults[i]->GetStatus() != STATUS_TRAIN_MOVING &&
                ppResults[i]->GetStatus() != STATUS_TRAIN_NOT_MOVING)
            {
                bool bIgnore = false;

                HorizontalDist = CMaths::Sqrt((pEntity->GetMatrix().tx - ppResults[i]->GetMatrix().tx) *
                                                  (pEntity->GetMatrix().tx - ppResults[i]->GetMatrix().tx) +
                                              (pEntity->GetMatrix().ty - ppResults[i]->GetMatrix().ty) *
                                                  (pEntity->GetMatrix().ty - ppResults[i]->GetMatrix().ty));
                VerticalDist = ABS(pEntity->GetMatrix().tz - ppResults[i]->GetMatrix().tz);

                if (VerticalDist * 1.5f < HorizontalDist && !bIgnore)
                {
                    Dist = CMaths::Sqrt(HorizontalDist * HorizontalDist + VerticalDist * VerticalDist);
                    if (Dist < BestDist)
                    {
                        BestDist = Dist;
                        BestOne = i;
                    }
                }
            }
        }
    }

    if (BestDist < 9000.0f)
    {
        CColPoint colPoint;
        CEntity *pHitEntity;

        if (!CWorld::ProcessLineOfSight(*pShotOrigin, ppResults[BestOne]->GetPosition(), colPoint, pHitEntity, true,
                                        false, false, false, false, false, false, true))
        {
            ShotDist = CMaths::Sqrt((pShotTarget->x - pShotOrigin->x) * (pShotTarget->x - pShotOrigin->x) +
                                    (pShotTarget->y - pShotOrigin->y) * (pShotTarget->y - pShotOrigin->y));
            TargetDist = CMaths::Sqrt((ppResults[BestOne]->GetPosition().x - pShotOrigin->x) *
                                          (ppResults[BestOne]->GetPosition().x - pShotOrigin->x) +
                                      (ppResults[BestOne]->GetPosition().y - pShotOrigin->y) *
                                          (ppResults[BestOne]->GetPosition().y - pShotOrigin->y));
            TargetZ = ppResults[BestOne]->GetPosition().z + 0.3f;

            if (ppResults[BestOne]->GetIsTypePed() && ((CPed *)ppResults[BestOne])->m_nPedFlags.bIsDucking)
                TargetZ -= 0.8f;

            pShotTarget->z = pShotOrigin->z + ShotDist / TargetDist * (TargetZ - pShotOrigin->z);
        }
    }
}

void CWeapon::DoTankDoomAiming(CEntity *pTankEntity, CEntity *pDriverEntity, CVector *pShotOrigin, CVector *pShotTarget)
{
    CEntity *ppResults[16];
    int16 nNum, i, BestOne;
    float BestDist = 10000.0f, Dist;
    float ShotDist, TargetDist, TargetZ;
    float HorizontalDist, VerticalDist;
    float ShotLength, ShotGoingUpPerMeter;
    CVector FlatOrigin, FlatTarget, FlatPoint;

    FlatOrigin = *pShotOrigin;
    FlatOrigin.z = 0.0f;
    FlatTarget = *pShotTarget;
    FlatTarget.z = 0.0f;

    ShotLength = (*pShotTarget - *pShotOrigin).Magnitude();

    CWorld::FindObjectsInRange(*pShotOrigin, ShotLength, true, &nNum, 15, ppResults, false, true, false, false, false);

    ShotGoingUpPerMeter = (pShotTarget->z - pShotOrigin->z) / ShotLength;

    for (i = 0; i < nNum; i++)
    {
        if (ppResults[i] != pTankEntity && ppResults[i] != pDriverEntity &&
            ppResults[i]->GetStatus() != STATUS_TRAIN_MOVING && ppResults[i]->GetStatus() != STATUS_TRAIN_NOT_MOVING &&
            !(ppResults[i]->GetIsTypeVehicle() && ((CVehicle *)ppResults[i])->m_nPhysicalFlags.bRenderScorched))
        {
            HorizontalDist = CMaths::Sqrt((pTankEntity->GetMatrix().tx - ppResults[i]->GetMatrix().tx) *
                                              (pTankEntity->GetMatrix().tx - ppResults[i]->GetMatrix().tx) +
                                          (pTankEntity->GetMatrix().ty - ppResults[i]->GetMatrix().ty) *
                                              (pTankEntity->GetMatrix().ty - ppResults[i]->GetMatrix().ty));
            VerticalDist = ABS(pTankEntity->GetMatrix().tz -
                               (ShotGoingUpPerMeter * HorizontalDist + ppResults[i]->GetMatrix().tz));

            if (VerticalDist * 3.0f < HorizontalDist)
            {
                FlatPoint = ppResults[i]->GetPosition();
                FlatPoint.z = 0.0f;
                if (CCollision::DistToLine(&FlatOrigin, &FlatTarget, &FlatPoint) <
                    ppResults[i]->GetBoundRadius() * 3.0f)
                {
                    Dist = CMaths::Sqrt(HorizontalDist * HorizontalDist + VerticalDist * VerticalDist);
                    if (Dist < BestDist)
                    {
                        BestDist = Dist;
                        BestOne = i;
                    }
                }
            }
        }
    }

    if (BestDist < 9000.0f)
    {
        ShotDist = CMaths::Sqrt((pShotTarget->x - pShotOrigin->x) * (pShotTarget->x - pShotOrigin->x) +
                                (pShotTarget->y - pShotOrigin->y) * (pShotTarget->y - pShotOrigin->y));
        TargetDist = CMaths::Sqrt((ppResults[BestOne]->GetPosition().x - pShotOrigin->x) *
                                      (ppResults[BestOne]->GetPosition().x - pShotOrigin->x) +
                                  (ppResults[BestOne]->GetPosition().y - pShotOrigin->y) *
                                      (ppResults[BestOne]->GetPosition().y - pShotOrigin->y));
        TargetZ = ppResults[BestOne]->GetPosition().z + 0.3f;
        pShotTarget->z = pShotOrigin->z + (TargetZ - pShotOrigin->z) * (ShotDist / TargetDist);
    }
}

void CWeapon::DoDriveByAutoAiming(CEntity *pEntity, CVehicle *pVehicle, CVector *pShotOrigin, CVector *pShotTarget,
                                  bool bDoVehicles)
{
    CEntity *ppResults[32];
    int16 nNum, nNumPeds = 0, nNumVehicles = 0, i, BestOne;
    float BestDist = 10000.0f, Dist;
    float fAutoAimAngle, fDistanceLimit, ShotLength, LengthToTarget;

    float radius;

    if (pEntity == NULL)
        return;

    ShotLength = (*pShotTarget - *pShotOrigin).Magnitude();

    CWorld::FindObjectsInRange(*pShotOrigin, ShotLength, true, &nNumPeds, 16, ppResults, false, false, true, false,
                               false);

    if (bDoVehicles)
    {
        CWorld::FindObjectsInRange(*pShotOrigin, ShotLength, true, &nNumVehicles, 16, &ppResults[nNumPeds], false, true,
                                   false, false, false);
    }

    nNum = nNumPeds + nNumVehicles;

    for (i = 0; i < nNum; i++)
    {
        if (ppResults[i] != pEntity)
        {
            if (ppResults[i]->GetType() == ENTITY_TYPE_PED && (((CPed *)ppResults[i])->GetPedState() == PED_DIE ||
                                                               ((CPed *)ppResults[i])->GetPedState() == PED_DEAD ||
                                                               ((CPed *)ppResults[i])->m_pAttachToEntity == pVehicle))
                continue;

            Dist = CCollision::DistToLine(pShotOrigin, pShotTarget, &ppResults[i]->GetPosition());

            if (pVehicle->GetVehicleType() == VEHICLE_TYPE_HELI || pVehicle->GetVehicleType() == VEHICLE_TYPE_PLANE)
            {
                LengthToTarget = (ppResults[i]->GetPosition() - pVehicle->GetPosition()).Magnitude();
                if (LengthToTarget < 5.0f)
                    Dist /= 5.0f;
                else
                    Dist /= LengthToTarget;
            }
            else
                Dist += (ppResults[i]->GetPosition() - pEntity->GetPosition()).Magnitude() * 0.15f;

            if (DotProduct(*pShotTarget - *pShotOrigin, ppResults[i]->GetPosition() - *pShotOrigin) > 0.0f &&
                Dist < BestDist)
            {
                BestDist = Dist;
                BestOne = i;
            }
        }
    }

    fAutoAimAngle = pVehicle->GetPlaneGunsAutoAimAngle();

    if (fAutoAimAngle > 0.5f)
        fDistanceLimit = CMaths::Tan(fAutoAimAngle * PI / 180.0f);
    else
        fDistanceLimit = 2.5f;

    if (BestDist < fDistanceLimit)
    {
        ShotLength = (*pShotOrigin - *pShotTarget).Magnitude();
        LengthToTarget = (*pShotOrigin - ppResults[BestOne]->GetPosition()).Magnitude();
        *pShotTarget =
            *pShotOrigin + (ppResults[BestOne]->GetPosition() - *pShotOrigin) * (ShotLength / LengthToTarget);
    }
}

void CWeapon::Reload(CPed *pOwnerPed)
{
    if (m_nAmmoTotal == 0)
        return;

    uint32 nClipSize =
        pOwnerPed ? CWeaponInfo::GetWeaponInfo(m_eWeaponType, pOwnerPed->GetWeaponSkill(m_eWeaponType))->GetWeaponAmmo()
                  : CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD)->GetWeaponAmmo();

    m_nAmmoInClip = MIN((uint32)m_nAmmoTotal, nClipSize);
}

void CWeapon::Update(CPed *pOwnerPed)
{
    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(
        m_eWeaponType, pOwnerPed ? pOwnerPed->GetWeaponSkill(m_eWeaponType) : WEAPONSKILL_STD);

    switch (m_eState)
    {
    case WEAPONSTATE_MELEE_MADECONTACT:
        m_eState = WEAPONSTATE_READY;
        StopWeaponEffect();
        break;

    case WEAPONSTATE_FIRING:
        if (pOwnerPed && (m_eWeaponType == WEAPONTYPE_SHOTGUN || m_eWeaponType == WEAPONTYPE_SPAS12_SHOTGUN))
        {
            uint16 SampleTimer = pWeaponInfo->GetReloadSampleTimeA(pOwnerPed->m_nPedFlags.bIsDucking);

            if (SampleTimer && CTimer::GetPreviousTimeInMilliseconds() < m_nTimer + SampleTimer &&
                CTimer::GetTimeInMilliseconds() >= m_nTimer + SampleTimer)
            {
                pOwnerPed->m_PedWeaponAudioEntity.AddAudioEvent(146);
            }

            SampleTimer = pWeaponInfo->GetReloadSampleTimeB(pOwnerPed->m_nPedFlags.bIsDucking);

            if (SampleTimer && CTimer::GetPreviousTimeInMilliseconds() < m_nTimer + SampleTimer &&
                CTimer::GetTimeInMilliseconds() >= m_nTimer + SampleTimer)
            {
                pOwnerPed->m_PedWeaponAudioEntity.AddAudioEvent(147);
            }
        }

        if (CTimer::GetTimeInMilliseconds() > m_nTimer)
        {
            if (pWeaponInfo->GetWeaponFireType() != FIRETYPE_MELEE && m_nAmmoTotal == 0)
                m_eState = WEAPONSTATE_OUT_OF_AMMO;
            else
                m_eState = WEAPONSTATE_READY;
        }
        break;

    case WEAPONSTATE_RELOADING:
        if (pOwnerPed && m_eWeaponType < WEAPONTYPE_LAST_WEAPONTYPE)
        {
            bool bForceUseAnim = false;
            CAnimBlendAssociation *pReloadAnim;

            if (pWeaponInfo->GetReloadAnim() &&
                !(CWorld::Players[CWorld::PlayerInFocus].FastReload && pOwnerPed->IsPlayer()))
            {
                pReloadAnim =
                    RpAnimBlendClumpGetAssociation((RpClump *)pOwnerPed->GetRwObject(), pWeaponInfo->GetReloadAnim());
                if (pReloadAnim == NULL)
                    pReloadAnim = RpAnimBlendClumpGetAssociation((RpClump *)pOwnerPed->GetRwObject(),
                                                                 pWeaponInfo->GetCrouchReloadAnim());

                if (pOwnerPed->GetPedIntelligence()->GetTaskUseGun())
                    bForceUseAnim = true;

                if (pReloadAnim)
                {
                    float fSampleTime = pWeaponInfo->GetReloadSampleTimeA(pOwnerPed->m_nPedFlags.bIsDucking) * 0.001f;
                    if (pReloadAnim->GetCurrentTime() >= fSampleTime &&
                        pReloadAnim->GetCurrentTime() - pReloadAnim->GetTimeStep() < fSampleTime)
                    {
                        pOwnerPed->m_PedWeaponAudioEntity.AddAudioEvent(146);
                    }

                    fSampleTime = pWeaponInfo->GetReloadSampleTimeB(pOwnerPed->m_nPedFlags.bIsDucking) * 0.001f;
                    if (pReloadAnim->GetCurrentTime() >= fSampleTime &&
                        pReloadAnim->GetCurrentTime() - pReloadAnim->GetTimeStep() < fSampleTime)
                    {
                        pOwnerPed->m_PedWeaponAudioEntity.AddAudioEvent(147);
                    }

                    if (CTimer::GetTimeInMilliseconds() > m_nTimer &&
                        pReloadAnim->GetCurrentTime() / pReloadAnim->GetTotalTime() < 0.9f)
                    {
                        m_nTimer = CTimer::GetTimeInMilliseconds();
                    }
                }
                else if (bForceUseAnim)
                {
                    if (CTimer::GetTimeInMilliseconds() > m_nTimer)
                        m_nTimer = CTimer::GetTimeInMilliseconds();
                }
            }
            else
            {
                UInt32 CurrentTimer = m_nTimer - pWeaponInfo->GetWeaponReloadTime();
                uint16 SampleTimer = pWeaponInfo->GetReloadSampleTimeA(pOwnerPed->m_nPedFlags.bIsDucking);

                if (SampleTimer && CTimer::GetPreviousTimeInMilliseconds() < CurrentTimer + SampleTimer &&
                    CTimer::GetTimeInMilliseconds() >= CurrentTimer + SampleTimer)
                {
                    pOwnerPed->m_PedWeaponAudioEntity.AddAudioEvent(146);
                }

                SampleTimer = pWeaponInfo->GetReloadSampleTimeB(pOwnerPed->m_nPedFlags.bIsDucking);

                if (SampleTimer && CTimer::GetPreviousTimeInMilliseconds() < CurrentTimer + SampleTimer &&
                    CTimer::GetTimeInMilliseconds() >= CurrentTimer + SampleTimer)
                {
                    pOwnerPed->m_PedWeaponAudioEntity.AddAudioEvent(147);
                }
            }
        }

        if (CTimer::GetTimeInMilliseconds() > m_nTimer)
        {
            Reload(pOwnerPed);
            m_eState = WEAPONSTATE_READY;
        }
        // fall through
    case WEAPONSTATE_OUT_OF_AMMO:
        StopWeaponEffect();
        break;
    default:
        StopWeaponEffect();
        break;
    }
}

void CWeapon::StaticUpdate()
{
    if (ms_bTakePhoto || m_nTakePhotoFrames > 0)
    {
        m_nTakePhotoFrames = CMaths::Max(m_nTakePhotoFrames - 1, 0.0f);

        if (m_nTakePhotoFrames == 0)
            ms_bTakePhoto = false;
    }
}

void FireOneInstantHitRound(CVector *pStartCoors, CVector *pEndCoors, Int32 Damage)
{
    CColPoint colPoint;
    CEntity *pHitEntity = NULL;
    CPed *pHitPed;

    CVector Temp;

    CPointLights::AddLight(0, *pStartCoors, CVector(0.0f, 0.0f, 0.0f), 3.0f, 0.25f, 0.22f, 0.0f, 0, false, NULL);

    CWorld::ProcessLineOfSight(*pStartCoors, *pEndCoors, colPoint, pHitEntity, true, true, true, true, true, true,
                               false, false);

    if (pHitEntity)
        CBulletTraces::AddTrace(pStartCoors, &colPoint.GetPosition(), 0.02f, 750, 150);
    else
        CBulletTraces::AddTrace(pStartCoors, pEndCoors, 0.02f, 750, 150);

    if (pHitEntity)
    {
        if (pHitEntity->GetIsTypePed())
        {
            pHitPed = (CPed *)pHitEntity;
            int32 nPedState = pHitPed->GetPedState();
            if (!(nPedState == PED_DIE || nPedState == PED_DEAD))
            {
                CVector vecSpatter;
                CVector vecTarget = pHitPed->GetPosition();
                CVector2D vec2DPedDist(pStartCoors->x - vecTarget.x, pStartCoors->y - vecTarget.y);
                int32 dir = pHitPed->GetLocalDirection(vec2DPedDist);
                CAnimBlendAssociation *pNewAnim;
                AnimationId koBaseAnim;

                pNewAnim = CAnimManager::AddAnimation((RpClump *)pHitPed->GetRwObject(), ANIM_STD_PED,
                                                      (AnimationId)(ANIM_STD_HITBYGUN_FRONT + dir));
                pNewAnim->SetBlendAmount(0.0f);
                pNewAnim->SetBlendDelta(8.0f);

                CWeapon::GenerateDamageEvent(pHitPed, NULL, WEAPONTYPE_UZI_DRIVEBY, Damage,
                                             (ePedPieceTypes)colPoint.GetPieceTypeB(), dir);
            }
        }
        else if (pHitEntity->GetIsTypeVehicle())
        {
            ((CVehicle *)pHitEntity)
                ->InflictDamage(NULL, WEAPONTYPE_MICRO_UZI, (float)Damage, CVector(0.0f, 0.0f, 0.0f));
        }

        {
            CVector vBulletPath = *pEndCoors - *pStartCoors;
            vBulletPath.Normalise();
            float fDotP = DotProduct(vBulletPath, colPoint.GetNormal());
            if (fDotP < 0.0f)
            {
                float fAngleOfIncidence = CMaths::ASin(-fDotP) * 180.0f / PI;
                AudioEngine.ReportBulletHit(pHitEntity, colPoint.GetSurfaceTypeB(), colPoint.GetPosition(),
                                            fAngleOfIncidence);
            }
        }
    }
    else
    {
        float WaterLevel;
        CVector SplashPoint;
        if (CWaterLevel::GetWaterLevel(pEndCoors->x, pEndCoors->y, pEndCoors->z + 10.0f, &WaterLevel, true, NULL))
        {
            SplashPoint = *pEndCoors;
            SplashPoint.z = WaterLevel;
            // 39: SURFACE_TYPE_WATER_SHALLOW
            AudioEngine.ReportBulletHit(NULL, 39, SplashPoint, 0.0f);
        }
    }
}

bool CWeapon::IsTypeMelee() const
{
    return CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD)->GetWeaponFireType() == FIRETYPE_MELEE;
}

bool CWeapon::IsType2Handed()
{
    switch (m_eWeaponType)
    {
    case WEAPONTYPE_SHOTGUN:
    case WEAPONTYPE_SPAS12_SHOTGUN:
    case WEAPONTYPE_AK47:
    case WEAPONTYPE_M4:
    case WEAPONTYPE_COUNTRYRIFLE:
    case WEAPONTYPE_SNIPERRIFLE:
    case WEAPONTYPE_FLAMETHROWER:
        return true;
    default:
        return false;
    }
}

bool CWeapon::IsTypeProjectile()
{
    switch (m_eWeaponType)
    {
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_TEARGAS:
    case WEAPONTYPE_MOLOTOV:
    case WEAPONTYPE_FREEFALL_BOMB:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
        return true;
    default:
        return false;
    }
}

bool CWeapon::CanBeUsedFor2Player()
{
    return CanBeUsedFor2Player(m_eWeaponType);
}

bool CWeapon::CanBeUsedFor2Player(eWeaponType WeaponType)
{
    switch (WeaponType)
    {
    case WEAPONTYPE_CHAINSAW:
    case WEAPONTYPE_ROCKET:
    case WEAPONTYPE_ROCKET_HS:
    case WEAPONTYPE_COUNTRYRIFLE:
    case WEAPONTYPE_SNIPERRIFLE:
    case WEAPONTYPE_ROCKETLAUNCHER:
    case WEAPONTYPE_ROCKETLAUNCHER_HS:
    case WEAPONTYPE_PARACHUTE:
        return false;
    default:
        return true;
    }
}

void CVehicle::DoDriveByShootings()
{
    CPlayerPed *pPlayerPed = (CPlayerPed *)pDriver;
    if (pPlayerPed == NULL)
        return;

    CPlayerInfo *pPlayer = pPlayerPed->GetPlayerInfoForThisPlayerPed();
    if (pPlayer == NULL || !pPlayer->bCanDoDriveBy)
        return;

    CPad *pPad = pPlayerPed->GetPadFromPlayer();
    if (pPad == NULL)
        return;

    CWeapon *pWeapon = pPlayerPed->GetWeapon();

    if (CWeaponInfo::GetWeaponInfo(pWeapon->m_eWeaponType, WEAPONSKILL_STD)->m_nWeaponSlot != 4)
        return;

    AnimationId nAnimIds[3];
    AssocGroupId nAnimGroup;

    bool bCanShootFwd;

    if (GetRideAnimData())
    {
        nAnimGroup = GetRideAnimData()->m_animGroup;
        nAnimIds[0] = ANIM_BIKE_DRIVEBY_LHS;
        nAnimIds[1] = ANIM_BIKE_DRIVEBY_RHS;
        nAnimIds[2] = ANIM_BIKE_DRIVEBY_FORWARD;
        bCanShootFwd = true;
    }
    else
    {
        nAnimGroup = ANIM_STD_PED;
        if (m_nVehicleFlags.bLowVehicle)
        {
            nAnimIds[0] = ANIM_STD_CAR_DRIVEBY_LEFT_LO;
            nAnimIds[1] = ANIM_STD_CAR_DRIVEBY_RIGHT_LO;
        }
        else
        {
            nAnimIds[0] = ANIM_STD_CAR_DRIVEBY_LEFT;
            nAnimIds[1] = ANIM_STD_CAR_DRIVEBY_RIGHT;
        }
        nAnimIds[2] = ANIM_STD_NUM;
        bCanShootFwd = false;
    }

    bool bFireWeapon;

    if (GetVehicleType() == VEHICLE_TYPE_BMX)
        bFireWeapon = pPad->GetCarGunFired(bCanShootFwd, false) == 1;
    else
        bFireWeapon = pPad->GetCarGunFired(bCanShootFwd, false);

    pWeapon->Update(NULL);

    bool bLookLeft;
    bool bLookRight;
    CAnimBlendAssociation *pAnim = NULL;

    if (TheCamera.m_bObbeCinematicCarCamOn ||
        TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TWOPLAYER_IN_CAR_AND_SHOOTING ||
        TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN)
    {
        bLookLeft = pPad->GetLookLeft(true);
        bLookRight = pPad->GetLookRight(true);
    }
    else
    {
        bLookLeft = TheCamera.Cams[TheCamera.ActiveCam].LookingLeft;
        bLookRight = TheCamera.Cams[TheCamera.ActiveCam].LookingRight;
    }

    if (((bCanShootFwd && bFireWeapon) || (!bCanShootFwd && (bLookLeft || bLookRight))) && pWeapon->m_nAmmoTotal > 0)
    {
        if (bLookLeft)
        {
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->GetRwObject(), nAnimIds[0]);
            if (pAnim == NULL || pAnim->GetBlendDelta() < 0.0f)
                pAnim =
                    CAnimManager::BlendAnimation((RpClump *)pPlayerPed->GetRwObject(), nAnimGroup, nAnimIds[0], 16.0f);
        }
        else if (bLookRight)
        {
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->GetRwObject(), nAnimIds[1]);
            if (pAnim == NULL || pAnim->GetBlendDelta() < 0.0f)
                pAnim =
                    CAnimManager::BlendAnimation((RpClump *)pPlayerPed->GetRwObject(), nAnimGroup, nAnimIds[1], 16.0f);
        }
        else if (bCanShootFwd)
        {
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->GetRwObject(), nAnimIds[2]);
            if (pAnim == NULL || pAnim->GetBlendDelta() < 0.0f)
                pAnim =
                    CAnimManager::BlendAnimation((RpClump *)pPlayerPed->GetRwObject(), nAnimGroup, nAnimIds[2], 16.0f);
        }

        // 1: ABA_FLAG_ISPLAYING
        if (pAnim == NULL || (!pAnim->IsFlagSet(1) && pAnim->GetBlendAmount() > 0.99f))
        {
            if (bFireWeapon)
            {
                if (CTimer::GetTimeInMilliseconds() > pWeapon->m_nTimer)
                {
                    pWeapon->FireFromCar(this, bLookLeft, bLookRight);
                    pWeapon->m_nTimer = CTimer::GetTimeInMilliseconds() + 70;

                    pPlayerPed->DoGunFlash(250, false);
                }
            }
        }
    }
    else
    {
        pWeapon->Reload(NULL);

        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->GetRwObject(), nAnimIds[0]);
        if (pAnim)
            pAnim->SetBlendDelta(-8.0f);

        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->GetRwObject(), nAnimIds[1]);
        if (pAnim)
            pAnim->SetBlendDelta(-8.0f);

        if (bCanShootFwd)
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->GetRwObject(), nAnimIds[2]);
        if (pAnim)
            pAnim->SetBlendDelta(-8.0f);
    }
}

void CVehicle::DoFixedMachineGuns()
{
    // DirectionWasLooking 3: looking forward (no enum name found yet)
    if (TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == 3)
    {
        CPad *pPad = CPad::GetPad(0);
        if (pDriver && pDriver->GetPedType() == PEDTYPE_PLAYER2)
            pPad = CPad::GetPad(1);

        if (pPad->GetCarGunFired(false, false) && !m_nVehicleFlags.bGunSwitchedOff)
            FireFixedMachineGuns();
        else
        {
            if (CTimer::GetTimeInMilliseconds() > TimeOfLastShotFired + 1400)
                AmmoInClip = 20;
        }
    }
}

void CVehicle::FireFixedMachineGuns()
{
    CVector Temp, StartCoors, EndCoors;

    if (CTimer::GetTimeInMilliseconds() > TimeOfLastShotFired + 150)
    {
        float ForwardX = GetMatrix().GetForward().x;
        float ForwardY = GetMatrix().GetForward().y;
        float Length = CMaths::Max(CMaths::Sqrt(ForwardX * ForwardX + ForwardY * ForwardY), 0.1f);
        ForwardX /= Length;
        ForwardY /= Length;

        TimeOfLastShotFired = CTimer::GetTimeInMilliseconds();

        Temp = CVector(2.0f, 2.5f, 1.0f);
        StartCoors = GetMatrix() * Temp;
        EndCoors = StartCoors + CVector(ForwardX * 60.0f, ForwardY * 60.0f, 0.0f);
        EndCoors += CVector(((CGeneral::GetRandomNumber() & 255) - 128) * 0.015f,
                            ((CGeneral::GetRandomNumber() & 255) - 128) * 0.015f,
                            ((CGeneral::GetRandomNumber() & 255) - 128) * 0.02f);
        CWeapon::DoTankDoomAiming(this, pDriver, &StartCoors, &EndCoors);
        FireOneInstantHitRound(&StartCoors, &EndCoors, 15);

        Temp = CVector(-2.0f, 2.5f, 1.0f);
        StartCoors = GetMatrix() * Temp;
        EndCoors = StartCoors + CVector(ForwardX * 60.0f, ForwardY * 60.0f, 0.0f);
        EndCoors += CVector(((CGeneral::GetRandomNumber() & 255) - 128) * 0.015f,
                            ((CGeneral::GetRandomNumber() & 255) - 128) * 0.015f,
                            ((CGeneral::GetRandomNumber() & 255) - 128) * 0.02f);
        CWeapon::DoTankDoomAiming(this, pDriver, &StartCoors, &EndCoors);
        FireOneInstantHitRound(&StartCoors, &EndCoors, 15);

        AudioEngine.ReportWeaponEvent(149, WEAPONTYPE_M4, this);

        if (FindPlayerVehicle(-1, false) == this)
            CHaptics::PlayEffect(1, 666);

        AmmoInClip--;
        if (AmmoInClip == 0)
        {
            AmmoInClip = 20;
            TimeOfLastShotFired = CTimer::GetTimeInMilliseconds() + 1400;
        }
    }
}

bool CWeapon::HasWeaponAmmoToBeUsed()
{
    switch (m_eWeaponType)
    {
    case WEAPONTYPE_UNARMED:
    case WEAPONTYPE_BRASSKNUCKLE:
    case WEAPONTYPE_GOLFCLUB:
    case WEAPONTYPE_NIGHTSTICK:
    case WEAPONTYPE_KNIFE:
    case WEAPONTYPE_BASEBALLBAT:
    case WEAPONTYPE_KATANA:
    case WEAPONTYPE_CHAINSAW:
    case WEAPONTYPE_DILDO1:
    case WEAPONTYPE_DILDO2:
    case WEAPONTYPE_VIBE1:
    case WEAPONTYPE_VIBE2:
    case WEAPONTYPE_FLOWERS:
    case WEAPONTYPE_PARACHUTE:
        return true;
    default:
        return m_nAmmoTotal != 0;
    }
}

void CWeapon::CheckForShootingVehicleOccupant(CEntity **ppHitEntity, CColPoint *pColPoint, eWeaponType nWeaponType,
                                              const CVector &vecShotStart, const CVector &vecShotEnd)
{
    CColPoint TempColPoint;

    bool bHitAPedInAVehicle = false;
    CVehicle *pHitVehicle;

    CColLine BulletLine;
    CColSphere HeadSphere;
    float CollisionRatio;

    UInt16 passenger_loop;

    if (!(*ppHitEntity)->GetIsTypeVehicle())
        return;

    pHitVehicle = (CVehicle *)*ppHitEntity;

    TempColPoint = *pColPoint;

    CollisionRatio = 1.0f;

    BulletLine = CColLine(vecShotStart, vecShotEnd);

    if (pHitVehicle->pDriver && pHitVehicle->pDriver->m_nPedFlags.bCanBeShotInVehicle)
    {
        CVector vec(0.0f, 0.0f, 0.0f);
        RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)pHitVehicle->pDriver->GetRwObject());
        // 2: PED_HEAD
        int32 nBone = RpHAnimIDGetIndex(pHierarchy, pHitVehicle->pDriver->m_aPedFrames[2]->boneTag);

        RwMatrix *pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];

        RwV3dTransformPoints(&vec, &vec, 1, pMatrix);

        HeadSphere.Set(0.2f, CVector(vec.x, vec.y, vec.z + 0.1f), 0, 9, 255);

        if (CCollision::ProcessLineSphere(BulletLine, HeadSphere, *pColPoint, CollisionRatio))
        {
            *ppHitEntity = pHitVehicle->pDriver;
            bHitAPedInAVehicle = true;
        }
    }

    for (passenger_loop = 0; passenger_loop < 8; passenger_loop++)
    {
        if (pHitVehicle->pPassengers[passenger_loop] &&
            pHitVehicle->pPassengers[passenger_loop]->m_nPedFlags.bCanBeShotInVehicle)
        {
            CVector vec(0.0f, 0.0f, 0.0f);
            RpHAnimHierarchy *pHierarchy =
                GetAnimHierarchyFromSkinClump((RpClump *)pHitVehicle->pPassengers[passenger_loop]->GetRwObject());
            int32 nBone =
                RpHAnimIDGetIndex(pHierarchy, pHitVehicle->pPassengers[passenger_loop]->m_aPedFrames[2]->boneTag);

            RwMatrix *pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];

            RwV3dTransformPoints(&vec, &vec, 1, pMatrix);

            HeadSphere.Set(0.2f, CVector(vec.x, vec.y, vec.z + 0.1f), 0, 9, 255);

            if (CCollision::ProcessLineSphere(BulletLine, HeadSphere, *pColPoint, CollisionRatio))
            {
                *ppHitEntity = pHitVehicle->pPassengers[passenger_loop];
                bHitAPedInAVehicle = true;
            }
        }
    }

    if (pHitVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR &&
        DotProduct(vecShotEnd - vecShotStart, pHitVehicle->GetMatrix().GetForward()) < 0.0f &&
        (DotProduct(vecShotEnd - vecShotStart, pHitVehicle->GetMatrix().GetUp()) <= 0.0f ||
         pHitVehicle->m_nVehicleFlags.bIsBig))
    {
        CColModel &VehicleCol = pHitVehicle->GetColModel();
        CCollisionData *pColData = VehicleCol.GetCollisionData();

        if (pColData->m_nNoOfTriangles > 0)
        {
            bool bHitWindScreen = false;

            CMatrix &matA = pHitVehicle->GetMatrix();
            CMatrix matBA(Invert(matA, matBA));

            BulletLine.m_vecStart = matBA * BulletLine.m_vecStart;
            BulletLine.m_vecEnd = matBA * BulletLine.m_vecEnd;

            CCollision::CalculateTrianglePlanes(&VehicleCol);
            for (int16 i = 0; i < pColData->m_nNoOfTriangles; i++)
            {
                if (g_surfaceInfos.IsGlass(pColData->m_pTriangleArray[i].m_nSurfaceType))
                {
                    if (CCollision::TestLineTriangle(BulletLine, pColData->m_pTriCompressedVectorArray,
                                                     pColData->m_pTriangleArray[i], pColData->m_pTrianglePlaneArray[i]))
                    {
                        bHitWindScreen = true;
                        break;
                    }
                }
            }

            if (bHitWindScreen)
            {
                CAutomobile *pCar = (CAutomobile *)pHitVehicle;
                if (pCar->Damage.ProgressPanelDamage(WINDSCREEN_PANEL))
                {
                    if (pCar->Damage.GetPanelStatus(WINDSCREEN_PANEL) == 2)
                        pCar->Damage.ProgressPanelDamage(WINDSCREEN_PANEL);
                    pCar->SetPanelDamage(WINDSCREEN_PANEL, true);
                }
            }
        }
    }

    if (!bHitAPedInAVehicle)
    {
        *ppHitEntity = pHitVehicle;
        *pColPoint = TempColPoint;
    }
}

bool CWeapon::ProcessLineOfSight(const CVector &vecShotOrigin, const CVector &vecShotVector, CColPoint &colPoint,
                                 CEntity *&pHitEntity, eWeaponType WeaponType, CEntity *pOwner, bool bCheckBuildings,
                                 bool bCheckVehicles, bool bCheckPeds, bool bCheckObjects, bool bCheckDummies,
                                 bool bSeeThroughStuff, bool bIgnoreSomeObjectsForCamera)
{
    CBirds::HandleGunShot(&vecShotOrigin, &vecShotVector);
    CShadows::GunShotSetsOilOnFire(&vecShotOrigin, &vecShotVector);

    return CWorld::ProcessLineOfSight(vecShotOrigin, vecShotVector, colPoint, pHitEntity, bCheckBuildings,
                                      bCheckVehicles, bCheckPeds, bCheckObjects, bCheckDummies, false,
                                      bIgnoreSomeObjectsForCamera, true);
}

CEntity *CWeapon::FindNearestTargetEntityWithScreenCoors(float ScreenX, float ScreenY, float fRange, CVector vecSource,
                                                         float *pTargetScreenX, float *pTargetScreenY)
{
    CVector ScreenCoords;
    CEntity *pResult = NULL;
    float TestDist = RsGlobal.screenWidth / 15.0f, ScaleX, ScaleY, Distance;

    ScreenX = (ScreenX + 1.0f) * 0.5f * RsGlobal.screenWidth;
    ScreenY = (ScreenY + 1.0f) * 0.5f * RsGlobal.screenHeight;

    CPedPool &PedPool = CPools::GetPedPool();
    CPed *pPed;
    Int32 i = PedPool.GetSize();

    bool freeRoaming2PlayerMode = false;

    if (!strcmp(CTheScripts::CurrentMissionName(), "run_co") || !strcmp(CTheScripts::CurrentMissionName(), "run_de") ||
        !strcmp(CTheScripts::CurrentMissionName(), "run_ls") || !strcmp(CTheScripts::CurrentMissionName(), "run_lv") ||
        !strcmp(CTheScripts::CurrentMissionName(), "run_sf"))
        freeRoaming2PlayerMode = true;

    while (i--)
    {
        pPed = PedPool.GetSlot(i);
        if (pPed && pPed->GetPedState() != PED_DEAD && !pPed->m_nPedFlags.bInVehicle)
        {
            if (CDarkel::ThisPedShouldBeKilledForFrenzy(pPed) || freeRoaming2PlayerMode)
            {
                if (CSprite::CalcScreenCoors(pPed->GetPosition(), &ScreenCoords, &ScaleX, &ScaleY, true, true))
                {
                    Distance = CMaths::Sqrt((ScreenCoords.x - ScreenX) * (ScreenCoords.x - ScreenX) +
                                            (ScreenCoords.y - ScreenY) * (ScreenCoords.y - ScreenY));

                    if (Distance < TestDist && (pPed->GetPosition() - vecSource).MagnitudeSqr() < fRange * fRange)
                    {
                        if (pTargetScreenX)
                        {
                            *pTargetScreenX = ScreenCoords.x / (RsGlobal.screenWidth * 0.5f) - 1.0f;
                            *pTargetScreenY = ScreenCoords.y / (RsGlobal.screenHeight * 0.5f) - 1.0f;
                        }
                        TestDist = Distance;
                        pResult = pPed;
                    }
                }
            }
        }
    }

    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    i = VehiclePool.GetSize();

    while (i--)
    {
        pVehicle = VehiclePool.GetSlot(i);
        if (pVehicle && pVehicle != FindPlayerVehicle(-1, false))
        {
            if (CDarkel::ThisVehicleShouldBeKilledForFrenzy(pVehicle) || freeRoaming2PlayerMode)
            {
                if (CSprite::CalcScreenCoors(pVehicle->GetPosition(), &ScreenCoords, &ScaleX, &ScaleY, true, true))
                {
                    Distance = CMaths::Sqrt((ScreenCoords.x - ScreenX) * (ScreenCoords.x - ScreenX) +
                                            (ScreenCoords.y - ScreenY) * (ScreenCoords.y - ScreenY));

                    if (Distance < TestDist && (pVehicle->GetPosition() - vecSource).MagnitudeSqr() < fRange * fRange)
                    {
                        if (pTargetScreenX)
                        {
                            *pTargetScreenX = ScreenCoords.x / (RsGlobal.screenWidth * 0.5f) - 1.0f;
                            *pTargetScreenY = ScreenCoords.y / (RsGlobal.screenHeight * 0.5f) - 1.0f;
                        }
                        TestDist = Distance;
                        pResult = pVehicle;
                    }
                }
            }
        }
    }

    return pResult;
}

CEntity *CWeapon::PickTargetForHeatSeekingMissile(CVector Origin, CVector AimingVector, float Tolerance,
                                                  CEntity *pException, bool bPlanesPriority,
                                                  CEntity *pPreferredExistingTarget)
{
    CEntity *pResult = NULL;
    float BestValSoFar = 99999.9f, TestVal;

    Origin += AimingVector * 5.0f;

    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    Int32 i = VehiclePool.GetSize();

    while (i--)
    {
        pVehicle = VehiclePool.GetSlot(i);
        if (pVehicle && pVehicle != pException && pVehicle->m_nVehicleFlags.bVehicleCanBeTargettedByHS &&
            pVehicle->m_nHealth > 0.0f)
        {
            TestVal = EvaluateTargetForHeatSeekingMissile(pVehicle, Origin, AimingVector, Tolerance, bPlanesPriority,
                                                          pPreferredExistingTarget);

            if (TestVal >= 0.0f)
            {
                if (TestVal < BestValSoFar)
                {
                    BestValSoFar = TestVal;
                    pResult = pVehicle;
                }
            }
        }
    }
    return pResult;
}

float CWeapon::EvaluateTargetForHeatSeekingMissile(CEntity *pPotentialTarget, CVector &vOrigin, CVector &vAimingVector,
                                                   float fTolerance, bool bPlanesPriority,
                                                   CEntity *pPreferredExistingTarget)
{
    float Distance = (pPotentialTarget->GetPosition() - vOrigin).Magnitude();
    CVector EndOfTestLine = vOrigin + 250.0f * vAimingVector;
    CVector TestPos = pPotentialTarget->GetPosition();
    float DistanceFromLine = CCollision::DistToLine(&vOrigin, &EndOfTestLine, &TestPos);
    float TestVal = DistanceFromLine / Distance + CMaths::Sqrt(Distance) * 0.1f;

    if (DistanceFromLine * fTolerance < Distance)
    {
        if (bPlanesPriority && pPotentialTarget->GetType() == ENTITY_TYPE_VEHICLE)
        {
            CVehicle *pVehicle = (CVehicle *)pPotentialTarget;
            if (pVehicle->GetVehicleType() == VEHICLE_TYPE_HELI || pVehicle->GetVehicleType() == VEHICLE_TYPE_PLANE)
            {
                TestVal *= 0.25f;
            }
        }

        if (pPreferredExistingTarget && pPreferredExistingTarget == pPotentialTarget)
        {
            TestVal *= 0.25f;
        }
        return TestVal;
    }
    return -1.0f;
}

void CWeapon::DoWeaponEffect(CVector shotOrigin, CVector shotVector)
{
    char fxName[32];
    bool8 createFx = false;
    eWeaponType weaponType = GetWeaponType();

    if (weaponType == WEAPONTYPE_FLAMETHROWER)
    {
        strcpy(fxName, "flamethrower");
        createFx = true;
    }
    else if (weaponType == WEAPONTYPE_SPRAYCAN)
    {
        strcpy(fxName, "spraycan");
        createFx = true;
    }
    else if (weaponType == WEAPONTYPE_EXTINGUISHER)
    {
        strcpy(fxName, "extinguisher");
        createFx = true;
    }

    if (createFx)
    {
        if (m_pWeaponFxSys == NULL)
        {
            RwMatrix *pAimMat = RwMatrixCreate();
            g_fx.CreateMatFromVec(pAimMat, &shotOrigin, &shotVector);
            CVector offset(0.0f, 0.0f, 0.0f);
            m_pWeaponFxSys = g_fxMan.CreateFxSystem(fxName, (RwV3d *)&offset, pAimMat, false);

            if (m_pWeaponFxSys)
            {
                m_pWeaponFxSys->CopyParentMatrix();
                m_pWeaponFxSys->Play();
                m_pWeaponFxSys->SetMustCreatePrts(true);
                m_pWeaponFxSys->SetConstTime(true, 1.0f);
            }
            RwMatrixDestroy(pAimMat);
        }
        else
        {
            RwMatrix *pAimMat = RwMatrixCreate();
            g_fx.CreateMatFromVec(pAimMat, &shotOrigin, &shotVector);
            m_pWeaponFxSys->SetMatrix(pAimMat);
            RwMatrixDestroy(pAimMat);
        }
    }
    else
        StopWeaponEffect();
}

void CWeapon::StopWeaponEffect()
{
    if (m_pWeaponFxSys && GetWeaponType() != WEAPONTYPE_MOLOTOV)
    {
        m_pWeaponFxSys->Kill();
        m_pWeaponFxSys = NULL;
    }
}

float CWeapon::TargetWeaponRangeMultiplier(CEntity *pTarget, CEntity *pOwner)
{
    if (pTarget && pOwner)
    {
        if (pTarget->GetIsTypeVehicle())
        {
            CVehicle *pVeh = (CVehicle *)pTarget;
            if (pVeh->GetBaseVehicleType() != VEHICLE_TYPE_BIKE)
                return 3.0f;
        }
        else if (pTarget->GetType() == ENTITY_TYPE_PED)
        {
            CPed *pPed = (CPed *)pTarget;
            if (pPed->m_pMyVehicle && pPed->m_pMyVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BIKE)
                return 3.0f;
            if (pPed->m_pAttachToEntity && pPed->m_pAttachToEntity->GetIsTypeVehicle() &&
                ((CVehicle *)pPed->m_pAttachToEntity)->GetBaseVehicleType() != VEHICLE_TYPE_BIKE)
                return 3.0f;
        }

        if (pOwner->GetIsTypePed() && ((CPed *)pOwner)->IsPlayer())
        {
            float fMult = 1.0f;
            if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON)
                fMult = 3.0f;
            if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TWOPLAYER_IN_CAR_AND_SHOOTING)
                fMult = 2.0f;
            return fMult;
        }
    }
    return 1.0f;
}
