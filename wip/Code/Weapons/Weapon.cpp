// Not matching yet (chunk #196). All 47 of the unit's functions are drafted; 43 match. Left (all codegen so far;
// FireInstantHitFromCar and FireProjectile are same-size candidates for config/nonmatching.csv once Fire and
// FireInstantHit reach the original's sizes). Fire's grenade force clamp is `MAX` then `if (fForce > 1.0f) fForce =
// 1.0f;` (fForce's location list ends with the constant 1.0, as in the original; same code):
// - Fire: 32 bytes short (ratio 0.77); the code lines up except registers. The original keeps pWeaponInfo in
//   registers (r4, then r6 from the switch dispatch) and spills bUseTimer to [sp, #0x14] (a store on each path into
//   the post-switch block); ours keeps bUseTimer (the post-switch phi, 17 defs, weight 1.17e-4 against
//   pWeaponInfo's 8.2e-5 in -debug-only=regalloc) in r4 and spills pWeaponInfo. FireInstantHit and FireAreaEffect
//   always return true, so IPSCCP drops their results' tests in both builds. Settled: the Say line's test is
//   `bPlayerFired && pTargetEnt && ...` (the draft's `pTargetEnt && bPlayerFired` let SimplifyCFG fold the two tests
//   into one or; this order gives the original's cbz/cmp #1 pair and makes the post-switch part identical but for
//   registers; the columns, first && at 23 and third at 79 from a condition at 8, still say the first two operands
//   are 2 and 12 characters longer than written: unconfirmed); bWeaponFired is declared without a value and set
//   before the switch (the original's only DBG_VALUE for it comes after offset's: DWARF order bUseTimer, pThisPed,
//   pWeaponInfo, offset, bWeaponFired; setting it in the detonator and default cases instead gives the same).
//   The pistol case's test is one line in the original (349: `if(pThisPed && (!...bInVehicle || (...GetTaskActive()
//   && ...GetTaskType()==TASK_SIMPLE_GANG_DRIVEBY)))`, columns 24/57/109/161/174 fit it exactly).
//   bUseTimer's DW_AT_const_value 1 (no DBG_VALUE 0 at all, where ours has one in the pistol case's then-block and
//   one after FireAreaEffect) is still unexplained: `if (FireAreaEffect(...)) bUseTimer = false;` and
//   `bUseTimer = !(pistol test)` don't remove ours (the second reaches 1928 bytes but turns the pistol test into an
//   eor, not the original's branches; `bUseTimer = !pThisPed || (bInVehicle && (!GetTaskActive() || type !=
//   DRIVEBY));` keeps the branches and the size but changes nothing else). DBG_VALUEs don't change this function's
//   code: deleting ours from the IR changes nothing. The deciding step in the greedy trace (pass 7): the interval
//   loaded in the switch dispatch (`ldrd` of pTargetPosn/pAltPosn, weight 1.41e-4) finds r4 held by bUseTimer's
//   phi (1.17e-4) and r9 by pWeaponInfo (8.2e-5) and evicts the cheaper, pWeaponInfo; the original splits
//   pWeaponInfo into r6 around the switch instead and spills bUseTimer. Before that, the sin/cos argument held
//   across sinf (line 283) evicts `this` from r4 (ours: this r8, the original r9). Not it (same 1896 bytes): the
//   reload test as `&&` of both counts, `> 0 ... else return false`, `< 1`, `&& total > 0 ... else if`.
// - FireInstantHit: 24 bytes short (ratio 0.72). The original places the player-camera branch's pTargetPosn == NULL
//   part (Find3rdPersonCamTargetVector, line 930) and the IK branch's ped/vehicle targeting (833-910) after the
//   function's return block, and spills pWeaponInfo to [sp, #0x4c] (and nNumPellets to [sp, #0x40]); pTargetEnt has
//   a register location in the original's DWARF, none in ours. There is no second copy of lines 934-938; the
//   Find3rd block falls through into the shared 934-938 tail and the pTargetPosn != NULL block (932) jumps into it
//   (b.w), as in ours; only the chain's position differs (ours +0x668, the original +0xc0c), so it's block
//   placement's chain order. 8 of the bytes: in the TargetWeaponRangeMultiplier copy inlined at line 861 the
//   original keeps pTargetEnt in r2, so its `ldr r0, [r2, #0x5a0]` (4413) and the attached vehicle's
//   `ldr r0, [r0, #0x5a0]` (4435) stay apart; ours reloads pTargetEnt from [r7, #8] each time, both become
//   `ldr r0, [r0, #0x5a0]` and branch folding merges them (dwcmp: "call missing GetBaseVehicleType line 4435").
//   Settled by the DWARF (pass 5): fAccuracy/pThisPed/pUseGunTask are declared with their null values and the if
//   has no else (lines 771-788 leave no room for one); both `CVector vecRight, vecUp;` pairs are declared in that
//   order (the frame offsets: 874's vecRight at +152, 943's vecUp at +272); bDoGunFlash starts true and is cleared
//   (its location list is 1 then 0; gives the original's it eq/moveq); the gun-shell switch starts with the AK case
//   (its static counter is declared at 1177, 7 lines after the switch), then the Uzi case (whose constants the
//   original hoists above the tbb), pistols, shotguns; both floats start at 0, every case sets both, and the AK
//   case sets them after its counter test (the location lists then equal the original's: 0, 0.25/0.2, 0.45/0.3).
//   The pellet retrace condition and the water test's ternary are unconfirmed shapes.
//   `if (pTargetPosn) copy; else Find3rd...;` gives the same code. In the original pTargetEnt is loaded into r2 in
//   the GetSkipAim test's block (line 794) and kept to the IK test (825); ours reloads it there with pTargetPosn
//   (one ldrd).
// - FireInstantHitFromCar: same size (ratio 0.99), scheduling only. The bike-with-driver block's += after
//   RwV3dTransformPoints: the original loads origin.y and .z, then the time step, multiplies y, z, x and loads x last;
//   ours loads z, the time step, multiplies y, x, z, loads x, then y. The non-bike block's end (two ldr/ldrd of the
//   saved pointers before the vstr's in the original, after them in ours) follows. In ours the loads are one cluster
//   (ScheduleDAGSDNodes::ClusterNeighboringLoads); the original's x load is outside the y/z cluster (a different chain
//   or base for x). Not GVN PRE's pointer phis after the 1.8f branch: removing or reordering them in the IR changes
//   nothing.
// - FireProjectile: same size, two instructions apart: the original reloads pTargetEnt ([sp, #0x24]) after the
//   grenade/satchel test and after the RemoveNotAdd call, ours once before the test (greedy register allocation's
//   split; the != chain written either way and as !(== || ==) changes nothing);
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
#include "../Objects/ObjectData.h"
#include "../Renderer/glass.h"
#include "../Core/LoadMonitor.h"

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

bool CWeapon::Fire(CEntity *pEntity, CVector *pStartPosn, CVector *pBarrelPosn, CEntity *pTargetEnt,
                   CVector *pTargetPosn, CVector *pAltPosn)
{
    bool bWeaponFired;
    bool bUseTimer = true;
    CVector offset(0.0f, 0.0f, 0.6f);
    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD);
    CPed *pThisPed = NULL;

    if (pEntity && pEntity->GetIsTypePed())
    {
        pThisPed = (CPed *)pEntity;
        pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, pThisPed->GetWeaponSkill(m_eWeaponType));
    }

    if (pStartPosn == NULL)
    {
        offset = pEntity->GetMatrix() * offset;
        pStartPosn = &offset;
        pBarrelPosn = &offset;
    }

    if (m_bFirstPersonWeaponModeSelected)
    {
        float fShotHeading = pEntity->GetHeading() * 180.0f / PI;
        pStartPosn->x -= sinf(fShotHeading * 0.017453216f) * 0.15f;
        pStartPosn->y += cosf(fShotHeading * 0.017453216f) * 0.15f;
    }

    if (m_eState != WEAPONSTATE_READY && m_eState != WEAPONSTATE_FIRING)
        return false;

    if (m_nAmmoInClip <= 0)
    {
        if (m_nAmmoTotal <= 0)
            return false;
        Reload(NULL);
    }

    bWeaponFired = true;
    switch (m_eWeaponType)
    {
    case WEAPONTYPE_SNIPERRIFLE:

        if (pThisPed && pThisPed->GetPedType() == PEDTYPE_PLAYER1 &&
            TheCamera.PlayerWeaponMode.Mode == CCam::MODE_SNIPER)
            bWeaponFired = FireSniper(pThisPed, pTargetEnt, pTargetPosn);
        else
            bWeaponFired = FireInstantHit(pEntity, pStartPosn, pBarrelPosn, pTargetEnt, pTargetPosn, NULL, false, true);
        break;
    case WEAPONTYPE_PISTOL:
    case WEAPONTYPE_PISTOL_SILENCED:
    case WEAPONTYPE_DESERT_EAGLE:
    case WEAPONTYPE_MICRO_UZI:
    case WEAPONTYPE_MP5:
    case WEAPONTYPE_AK47:
    case WEAPONTYPE_M4:
    case WEAPONTYPE_TEC9:
    case WEAPONTYPE_COUNTRYRIFLE:
    case WEAPONTYPE_MINIGUN:
        if (pThisPed && pThisPed->GetPedType() == PEDTYPE_PLAYER1 &&
            (TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
             TheCamera.PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON))
            bWeaponFired = FireM16_1stPerson(pThisPed);
        else
        {
            bWeaponFired =
                FireInstantHit(pEntity, pStartPosn, pBarrelPosn, pTargetEnt, pTargetPosn, pAltPosn, false, true);
            if (pThisPed &&
                (!pThisPed->m_nPedFlags.bInVehicle || (pThisPed->GetPedIntelligence()->GetTaskActive() &&
                                                       pThisPed->GetPedIntelligence()->GetTaskActive()->GetTaskType() ==
                                                           CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY)))
                bUseTimer = false;
        }
        break;
    case WEAPONTYPE_SHOTGUN:
    case WEAPONTYPE_SAWNOFF_SHOTGUN:
    case WEAPONTYPE_SPAS12_SHOTGUN:
        bWeaponFired = FireInstantHit(pEntity, pStartPosn, pBarrelPosn, pTargetEnt, pTargetPosn, pAltPosn, false, true);
        break;
    case WEAPONTYPE_ROCKETLAUNCHER:
    case WEAPONTYPE_ROCKETLAUNCHER_HS:
        if (pEntity->GetIsTypePed() && (pTargetEnt || pTargetPosn))
        {
            CVector vecDiff;
            if (pTargetEnt)
                vecDiff = pTargetEnt->GetPosition() - pEntity->GetPosition();
            else
                vecDiff = *pTargetPosn - pEntity->GetPosition();

            if (vecDiff.Magnitude() > 8.0f || ((CPed *)pEntity)->IsPlayer())
                bWeaponFired = FireProjectile(pEntity, pBarrelPosn, pTargetEnt, pTargetPosn, 0.0f);
            else
                bWeaponFired = false;
        }
        else
            bWeaponFired = FireProjectile(pEntity, pBarrelPosn, pTargetEnt, pTargetPosn, 0.0f);
        break;
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_TEARGAS:
    case WEAPONTYPE_MOLOTOV:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
        if (pTargetPosn)
        {
            CVector vecDiff = *pTargetPosn - pEntity->GetPosition();
            float fForce = (vecDiff.Magnitude() - 10.0f) * 0.1f;
            fForce = MAX(fForce, 0.2f);
            if (fForce > 1.0f)
                fForce = 1.0f;
            bWeaponFired = FireProjectile(pEntity, pBarrelPosn, pTargetEnt, pTargetPosn, fForce);
        }
        else if (pEntity == FindPlayerPed(-1))
            bWeaponFired = FireProjectile(pEntity, pBarrelPosn, pTargetEnt, NULL,
                                          ((CPed *)pEntity)->GetPlayerData()->m_fAttackButtonCounter / 26.666666f);
        else
            bWeaponFired = FireProjectile(pEntity, pBarrelPosn, pTargetEnt, NULL, 0.3f);
        break;
    case WEAPONTYPE_FLAMETHROWER:
    case WEAPONTYPE_SPRAYCAN:
    case WEAPONTYPE_EXTINGUISHER:
        bWeaponFired = FireAreaEffect(pEntity, pBarrelPosn, pTargetEnt, pTargetPosn);
        bUseTimer = false;
        break;
    case WEAPONTYPE_DETONATOR:
        CWorld::UseDetonator(pEntity);
        m_nAmmoInClip = m_nAmmoTotal = 1;
        break;
    case WEAPONTYPE_CAMERA:
        bWeaponFired = TakePhotograph(pEntity, pBarrelPosn);
        break;
    default:
        break;
    }

    if (bWeaponFired)
    {
        bool bPlayerFired = false;

        if (pEntity->GetIsTypePed())
        {
            if (m_eWeaponType != WEAPONTYPE_CAMERA)
            {
                ((CPed *)pEntity)->m_nPedFlags.bFiringWeapon = true;

                if (((CPed *)pEntity)->IsPlayer())
                {
                    bPlayerFired = true;
                    switch (m_eWeaponType)
                    {
                    case WEAPONTYPE_SHOTGUN:
                    case WEAPONTYPE_SAWNOFF_SHOTGUN:
                    case WEAPONTYPE_SPAS12_SHOTGUN:
                        CHaptics::PlayEffect(2, 77);
                        break;
                    case WEAPONTYPE_COUNTRYRIFLE:
                    case WEAPONTYPE_SNIPERRIFLE:
                        CHaptics::PlayEffect(2, 88);
                        break;
                    case WEAPONTYPE_PISTOL:
                    case WEAPONTYPE_PISTOL_SILENCED:
                    case WEAPONTYPE_DESERT_EAGLE:
                        CHaptics::PlayEffect(2, 86);
                        break;
                    case WEAPONTYPE_MICRO_UZI:
                    case WEAPONTYPE_TEC9:
                        CHaptics::PlayEffect(2, 4);
                        break;
                    case WEAPONTYPE_AK47:
                    case WEAPONTYPE_M4:
                        CHaptics::PlayEffect(2, 22);
                        break;
                    case WEAPONTYPE_ROCKETLAUNCHER:
                        CHaptics::PlayEffect(2, 43);
                        break;
                    case WEAPONTYPE_MINIGUN:
                        CHaptics::StartContinuousEffect(2, 121);
                        break;
                    case WEAPONTYPE_FLAMETHROWER:
                        CHaptics::StartContinuousEffect(2, 111);
                        break;
                    case WEAPONTYPE_MP5:
                        CHaptics::PlayEffect(2, 87);
                        break;
                    default:
                        break;
                    }
                }
            }

            ((CPed *)pEntity)->m_PedWeaponAudioEntity.AddAudioEvent(145);

            if (bPlayerFired && pTargetEnt && pTargetEnt->GetIsTypePed() && m_eWeaponType != WEAPONTYPE_PISTOL_SILENCED)

                ((CPed *)pEntity)->Say(182, 200, 1.0f, false, false, false);
        }

        if (m_eWeaponType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
        {
            ((CPed *)pEntity)->GiveWeapon(WEAPONTYPE_DETONATOR, 1, true);
            if (((CPed *)pEntity)
                    ->m_WeaponSlots[((CPed *)pEntity)->GetWeaponSlot(WEAPONTYPE_REMOTE_SATCHEL_CHARGE)]
                    .m_nAmmoTotal <= 1)
            {
                ((CPed *)pEntity)->m_WeaponSlots[((CPed *)pEntity)->GetWeaponSlot(WEAPONTYPE_DETONATOR)].m_eState =
                    WEAPONSTATE_READY;
                ((CPed *)pEntity)->SetCurrentWeapon(WEAPONTYPE_DETONATOR);
            }
        }

        if (bPlayerFired)
        {
            switch (m_eWeaponType)
            {
            case WEAPONTYPE_PISTOL:
            case WEAPONTYPE_PISTOL_SILENCED:
            case WEAPONTYPE_DESERT_EAGLE:
            case WEAPONTYPE_SHOTGUN:
            case WEAPONTYPE_SAWNOFF_SHOTGUN:
            case WEAPONTYPE_SPAS12_SHOTGUN:
            case WEAPONTYPE_MICRO_UZI:
            case WEAPONTYPE_MP5:
            case WEAPONTYPE_AK47:
            case WEAPONTYPE_M4:
            case WEAPONTYPE_TEC9:
            case WEAPONTYPE_COUNTRYRIFLE:
            case WEAPONTYPE_SNIPERRIFLE:
            case WEAPONTYPE_MINIGUN:
                CStats::IncrementStat(126, 1.0f);
                break;
            case WEAPONTYPE_GRENADE:
            case WEAPONTYPE_MOLOTOV:
            case WEAPONTYPE_ROCKET:
            case WEAPONTYPE_ROCKETLAUNCHER:
            case WEAPONTYPE_ROCKETLAUNCHER_HS:
            case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
            case WEAPONTYPE_DETONATOR:
                CStats::IncrementStat(127, 1.0f);
                break;
            default:
                break;
            }
        }

        if (!CCheat::IsCheatActive(CCheat::AMMO_CHEAT))
        {
            if (m_nAmmoInClip > 0)
                m_nAmmoInClip--;
            if (m_nAmmoTotal > 0 && (m_nAmmoTotal < 25000 || bPlayerFired))
                if (!bPlayerFired || CStats::GetPercentageProgress() < 100.0f || m_eWeaponType == WEAPONTYPE_DETONATOR)
                    m_nAmmoTotal--;
        }

        m_eState = WEAPONSTATE_FIRING;

        if (m_nAmmoInClip == 0)
        {
            if (m_nAmmoTotal == 0)
            {
                if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAMERA)
                    CPad::GetPad(0)->Clear(false, true);
                return true;
            }
            m_eState = WEAPONSTATE_RELOADING;
            m_nTimer = CTimer::GetTimeInMilliseconds() + pWeaponInfo->GetWeaponReloadTime();
            if (FindPlayerPed(-1) == pEntity && CWorld::Players[CWorld::PlayerInFocus].FastReload)
                m_nTimer = CTimer::GetTimeInMilliseconds() + pWeaponInfo->GetWeaponReloadTime() / 4;
            return true;
        }

        if (bUseTimer)
        {
            if (m_eWeaponType == WEAPONTYPE_CAMERA)
                m_nTimer = CTimer::GetTimeInMilliseconds() + 1100;
            else
                m_nTimer = CTimer::GetTimeInMilliseconds() + pWeaponInfo->GetWeaponFiringRate();
        }
        else
            m_nTimer = CTimer::GetTimeInMilliseconds();
    }

    if (m_eWeaponType == WEAPONTYPE_UNARMED || m_eWeaponType == WEAPONTYPE_BASEBALLBAT)
        return true;
    return bWeaponFired;
}

bool CWeapon::FireInstantHit(CEntity *pEntity, CVector *pStartPosn, CVector *pBarrelPosn, CEntity *pTargetEnt,
                             CVector *pTargetPosn, CVector *pAltPosn, bool bCrossHairGun, bool bCreateGunFx)
{
    CWeaponInfo *pWeaponInfo;
    if (pEntity && pEntity->GetIsTypePed())
        pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, ((CPed *)pEntity)->GetWeaponSkill(m_eWeaponType));
    else
        pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD);

    CVector vecShotVector(0.0f, 0.0f, 0.0f);
    CVector vecShotOrigin;
    CVector vecShotGunBarrel = *pBarrelPosn;
    CVector fxShotVector;
    CColPoint colPoint;
    CEntity *pHitEntity = NULL;

    vecShotOrigin = *pStartPosn;
    if (pAltPosn)
        vecShotOrigin = *pAltPosn;

    float fAccuracy = 0.0f;
    CPed *pThisPed = NULL;
    CTaskSimpleUseGun *pUseGunTask = NULL;
    if (pEntity->GetIsTypePed())
    {
        pThisPed = (CPed *)pEntity;
        fAccuracy = 100.0f - pThisPed->m_nShootingAccuracy;
        fAccuracy /= pWeaponInfo->GetAccuracy();
        if (pThisPed->GetPlayerData() && pThisPed->m_nPedFlags.bIsDucking)
            fAccuracy *= 0.5f;
        pUseGunTask = pThisPed->GetPedIntelligence()->GetTaskUseGun();
    }

    if (m_eWeaponType == WEAPONTYPE_SHOTGUN || m_eWeaponType == WEAPONTYPE_SAWNOFF_SHOTGUN ||
        m_eWeaponType == WEAPONTYPE_SPAS12_SHOTGUN)
    {
        CWorld::fWeaponSpreadRate = SHOTGUN_SPREAD_RATE / pWeaponInfo->GetAccuracy();
        fAccuracy = 0.0f;
    }

    if (pUseGunTask && pUseGunTask->GetSkipAim())
    {
        vecShotVector = CVector(pWeaponInfo->GetWeaponRange(), 0.0f, 0.0f);

        RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)pEntity->m_pRwObject);
        int32 nBone = RpHAnimIDGetIndex(pHierarchy, pThisPed->m_aPedFrames[6]->boneTag);
        RwMatrix *pMatrix = RpHAnimHierarchyGetMatrixArray(pHierarchy) + nBone;

        RwV3dTransformPoints(&vecShotVector, &vecShotVector, 1, pMatrix);

        fxShotVector = vecShotVector - vecShotOrigin;
        fxShotVector.Normalise();

        if (pThisPed->m_nPedFlags.bInVehicle && pThisPed->m_pMyVehicle)
            CWorld::pIgnoreEntity = pThisPed->m_pMyVehicle;
        else if (pThisPed->m_pAttachToEntity && pThisPed->m_pAttachToEntity->GetIsTypeVehicle())
            CWorld::pIgnoreEntity = pThisPed->m_pAttachToEntity;

        CWorld::bIncludeBikers = true;
        ProcessLineOfSight(vecShotOrigin, vecShotVector, colPoint, pHitEntity, m_eWeaponType, pEntity, true, true, true,
                           true, true, false, false);
    }
    else if (pThisPed && (pTargetEnt || pTargetPosn) && (pThisPed->m_ik.IsFlagSet(1) || bCrossHairGun))
    {
        if (pTargetPosn)
            vecShotVector = *pTargetPosn;
        else if (pTargetEnt->GetIsTypePed())
        {
            if (pThisPed->GetPlayerData())
            {
                vecShotVector = pThisPed->GetPlayerData()->m_vecTargetBoneOffset;
                ((CPed *)pTargetEnt)
                    ->GetTransformedBonePosition(vecShotVector, pThisPed->GetPlayerData()->m_nTargetBone, false);
            }
            else
                ((CPed *)pTargetEnt)->GetBonePosition(vecShotVector, 3, false);
        }
        else if (pTargetEnt->GetIsTypeVehicle() && CVehicle::GetTappedGasTankVehicle() == pTargetEnt)
            vecShotVector = ((CVehicle *)pTargetEnt)->GetGasTankPosition();
        else
            vecShotVector = pTargetEnt->GetPosition();

        vecShotVector -= vecShotOrigin;
        float fShotLength = MAX(vecShotVector.Magnitude(), 0.01f);
        vecShotVector /= fShotLength;
        fxShotVector = vecShotVector;

        float WeaponRange = pWeaponInfo->GetWeaponRange();
        WeaponRange *= TargetWeaponRangeMultiplier(pTargetEnt, pEntity);
        vecShotVector *= WeaponRange;

        vecShotVector += vecShotOrigin;

        if (fAccuracy != 0.0f && pThisPed->GetPlayerData())
        {
            fAccuracy *= MIN(1.0f, fPlayerAimScaleDist / pWeaponInfo->GetWeaponRange());
            fAccuracy *= fPlayerAimScale * pThisPed->GetPlayerData()->m_fAttackButtonCounter;

            fAccuracy = CGeneral::GetRandomNumberInRange(CMaths::Min(fAccuracy * 0.5f, 0.2f), fAccuracy);

            CVector vecRight, vecUp;
            if (TheCamera.Cams[0].Mode == CCam::MODE_AIMWEAPON ||
                TheCamera.Cams[0].Mode == CCam::MODE_AIMWEAPON_FROMCAR)
            {
                vecUp = TheCamera.Cams[0].Up;
                vecRight = CrossProduct(TheCamera.Cams[0].Front, vecUp);
                vecRight.Normalise();
            }
            else
            {
                vecRight = CrossProduct(vecShotVector, CVector(0.0f, 0.0f, 1.0f));
                vecRight.Normalise();
                vecUp = CrossProduct(vecRight, vecShotVector);
                vecUp.Normalise();
            }

            vecShotVector += fAccuracy * vecRight * CMaths::Sin(CTimer::GetTimeInMilliseconds() * fPlayerAimRotRate);
            vecShotVector += fAccuracy * vecUp * CMaths::Cos(CTimer::GetTimeInMilliseconds() * fPlayerAimRotRate);

            pThisPed->GetPlayerData()->m_fAttackButtonCounter += pWeaponInfo->GetWeaponDamage() / 25.0f;
        }
        else if (fAccuracy > 0.0f)
        {
            if (pTargetEnt && pTargetEnt->GetIsTypePed() && ((CPed *)pTargetEnt)->IsPlayer())
                fAccuracy *= 0.8f + 0.3f * MIN(((CPed *)pTargetEnt)->GetMoveSpeed().Magnitude(), 0.33f) / 0.33f;

            vecShotVector += fAccuracy * CVector(CGeneral::GetRandomNumberInRange(-0.2f, 0.2f),
                                                 CGeneral::GetRandomNumberInRange(-0.2f, 0.2f),
                                                 CGeneral::GetRandomNumberInRange(-0.1f, 0.1f));
        }

        if (pThisPed->m_nPedFlags.bInVehicle && pThisPed->m_pMyVehicle &&
            !pThisPed->m_pMyVehicle->m_nVehicleFlags.bVehicleCanBeTargetted)
            CWorld::pIgnoreEntity = pThisPed->m_pMyVehicle;
        else if (pThisPed->m_pAttachToEntity && pThisPed->m_pAttachToEntity->GetIsTypeVehicle() &&
                 !((CVehicle *)pThisPed->m_pAttachToEntity)->m_nVehicleFlags.bVehicleCanBeTargetted)
            CWorld::pIgnoreEntity = pThisPed->m_pAttachToEntity;

        if (pThisPed->IsPlayer())
            CWorld::bIncludeDeadPeds = true;
        CWorld::bIncludeBikers = true;
        ProcessLineOfSight(vecShotOrigin, vecShotVector, colPoint, pHitEntity, m_eWeaponType, pEntity, true, true, true,
                           true, true, false, false);
    }
    else if (pThisPed && pThisPed->IsPlayer() &&
             (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_AIMWEAPON ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_AIMWEAPON_FROMCAR ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_AIMWEAPON_ATTACHED ||
              TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TWOPLAYER_IN_CAR_AND_SHOOTING))
    {
        CVector vecStartPos;
        if (pTargetPosn == NULL)
            TheCamera.Find3rdPersonCamTargetVector(pWeaponInfo->GetWeaponRange() * 3.0f, vecShotOrigin, vecStartPos,
                                                   vecShotVector);
        else
            vecShotVector = *pTargetPosn;

        fxShotVector = vecShotVector - vecShotOrigin;
        fxShotVector.Normalise();

        if (fAccuracy != 0.0f)
        {
            fAccuracy *= MIN(1.0f, 3.0f * fPlayerAimScaleDist / pWeaponInfo->GetWeaponRange());
            fAccuracy *= fPlayerAimScale * pThisPed->GetPlayerData()->m_fAttackButtonCounter;

            CVector vecRight, vecUp;
            if (TheCamera.Cams[0].Mode == CCam::MODE_AIMWEAPON ||
                TheCamera.Cams[0].Mode == CCam::MODE_AIMWEAPON_FROMCAR)
            {
                vecUp = TheCamera.Cams[0].Up;
                vecRight = CrossProduct(TheCamera.Cams[0].Front, vecUp);
                vecRight.Normalise();
            }
            else if (TheCamera.Cams[0].Mode == CCam::MODE_TWOPLAYER_IN_CAR_AND_SHOOTING)
            {
                CVector vecTempFront;
                TheCamera.Cams[0].Get_TwoPlayer_AimVector(vecTempFront);
                vecUp = TheCamera.Cams[0].Up;
                vecRight = CrossProduct(TheCamera.Cams[0].Front, vecUp);
                vecRight.Normalise();
            }
            else
            {
                vecRight = CrossProduct(vecShotVector, CVector(0.0f, 0.0f, 1.0f));
                vecRight.Normalise();
                vecUp = CrossProduct(vecRight, vecShotVector);
                vecUp.Normalise();
            }

            vecShotVector += fAccuracy * vecRight * CMaths::Sin(CTimer::GetTimeInMilliseconds() * fPlayerAimRotRate);
            vecShotVector += fAccuracy * vecUp * CMaths::Cos(CTimer::GetTimeInMilliseconds() * fPlayerAimRotRate);

            pThisPed->GetPlayerData()->m_fAttackButtonCounter += pWeaponInfo->GetWeaponDamage() / 25.0f;
        }

        if (pThisPed->m_nPedFlags.bInVehicle && pThisPed->m_pMyVehicle &&
            !pThisPed->m_pMyVehicle->m_nVehicleFlags.bVehicleCanBeTargetted)
            CWorld::pIgnoreEntity = pThisPed->m_pMyVehicle;
        else if (pThisPed->m_pAttachToEntity && pThisPed->m_pAttachToEntity->GetIsTypeVehicle() &&
                 !((CVehicle *)pThisPed->m_pAttachToEntity)->m_nVehicleFlags.bVehicleCanBeTargetted)
            CWorld::pIgnoreEntity = pThisPed->m_pAttachToEntity;
        else
            CWorld::pIgnoreEntity = pEntity;

        CWorld::bIncludeDeadPeds = true;
        CWorld::bIncludeCarTyres = true;
        CWorld::bIncludeBikers = true;
        ProcessLineOfSight(vecStartPos, vecShotVector, colPoint, pHitEntity, m_eWeaponType, pEntity, true, true, true,
                           true, true, false, false);

        if (pHitEntity)
        {
            if ((colPoint.GetPosition() - vecStartPos).Magnitude2D() >
                TargetWeaponRangeMultiplier(pHitEntity, pEntity) * pWeaponInfo->GetWeaponRange())
                pHitEntity = NULL;
        }

        if (pHitEntity)
            CheckForShootingVehicleOccupant(&pHitEntity, &colPoint, m_eWeaponType, vecStartPos, vecShotVector);
    }
    else if (pEntity->GetIsTypeVehicle())
    {
        float fHunterGunAccuracy = 0.6f;
        vecShotVector = pEntity->GetMatrix().GetForward();

        fxShotVector = vecShotVector;

        if (pEntity->GetStatus() == STATUS_PLAYER || pEntity->GetStatus() == STATUS_PLAYER_REMOTE)
        {
            vecShotVector *= pWeaponInfo->GetWeaponRange();
            vecShotVector += vecShotOrigin;

            bool bDoVehicles = ((CVehicle *)pEntity)->GetVehicleType() == VEHICLE_TYPE_HELI ||
                               ((CVehicle *)pEntity)->GetVehicleType() == VEHICLE_TYPE_PLANE;

            DoDriveByAutoAiming(pEntity->GetStatus() == STATUS_PLAYER_REMOTE ? FindPlayerPed(-1)
                                                                             : ((CVehicle *)pEntity)->pDriver,
                                (CVehicle *)pEntity, &vecShotOrigin, &vecShotVector, bDoVehicles);

            vecShotVector -= vecShotOrigin;
            vecShotVector.Normalise();
            if (pEntity->GetModelIndex() == 447 || pEntity->GetModelIndex() == 469 || pEntity->GetModelIndex() == 564)
                fHunterGunAccuracy = 0.1f;
            else
                fHunterGunAccuracy = 0.3f;
        }

        vecShotVector += fHunterGunAccuracy * CVector(CGeneral::GetRandomNumberInRange(-0.2f, 0.2f),
                                                      CGeneral::GetRandomNumberInRange(-0.2f, 0.2f),
                                                      CGeneral::GetRandomNumberInRange(-0.1f, 0.1f));
        vecShotVector.Normalise();
        vecShotVector *= pWeaponInfo->GetWeaponRange();
        vecShotVector += vecShotOrigin;

        CWorld::pIgnoreEntity = pEntity;
        ProcessLineOfSight(vecShotOrigin, vecShotVector, colPoint, pHitEntity, m_eWeaponType, pEntity, true, true, true,
                           true, true, false, false);
    }
    else
    {
        vecShotVector = pEntity->GetMatrix().GetForward() * pWeaponInfo->GetWeaponRange() + vecShotGunBarrel;
        fxShotVector = pEntity->GetMatrix().GetForward();

        if (pThisPed && pThisPed->m_nPedFlags.bDoomAim &&
            !(pThisPed->IsPlayer() && pWeaponInfo->IsWeaponFlagSet(WEAPONINFO_CANAIM)))
            DoDoomAiming(pEntity, &vecShotOrigin, &vecShotVector);

        if (pThisPed && pThisPed->m_nPedFlags.bInVehicle && pThisPed->m_pMyVehicle)
            CWorld::pIgnoreEntity = pThisPed->m_pMyVehicle;
        else if (pThisPed && pThisPed->m_pAttachToEntity && pThisPed->m_pAttachToEntity->GetIsTypeVehicle())
            CWorld::pIgnoreEntity = pThisPed->m_pAttachToEntity;
        else
            CWorld::pIgnoreEntity = pEntity;

        CWorld::bIncludeBikers = true;
        ProcessLineOfSight(vecShotOrigin, vecShotVector, colPoint, pHitEntity, m_eWeaponType, pEntity, true, true, true,
                           true, true, false, false);
    }

    CEventGunShot eventGunShot(pEntity, vecShotOrigin, vecShotVector,
                               m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED || m_eWeaponType == WEAPONTYPE_TEARGAS);
    GetEventGlobalGroup()->Add(eventGunShot, false);

    CEventGunShotWhizzedBy eventGunShotWhizzedBy(pEntity, vecShotOrigin, vecShotVector,
                                                 m_eWeaponType == WEAPONTYPE_PISTOL_SILENCED);
    GetEventGlobalGroup()->Add(eventGunShotWhizzedBy, false);

    g_InterestingEvents.Add(CInterestingEvents::EGunshotFired, pEntity);

    vecShotOrigin = *pStartPosn;

    if (bCreateGunFx)
    {
        float fGunShellSize = 0.0f;
        float fGunShellPosAdd = 0.0f;

        switch (m_eWeaponType)
        {
        case WEAPONTYPE_AK47:
        case WEAPONTYPE_M4:
        case WEAPONTYPE_MINIGUN:
        {
            static uint8 counter = 0;
            if (pWeaponInfo->GetWeaponFiringRate() < 50)
            {
                if (++counter & 1)
                    break;
            }
            fGunShellSize = 0.25f;
            fGunShellPosAdd = 0.65f;
            break;
        }
        case WEAPONTYPE_MICRO_UZI:
        case WEAPONTYPE_MP5:
        case WEAPONTYPE_TEC9:
            fGunShellSize = 0.3f;
            fGunShellPosAdd = 0.2f;
            break;
        case WEAPONTYPE_PISTOL:
        case WEAPONTYPE_PISTOL_SILENCED:
        case WEAPONTYPE_DESERT_EAGLE:
        case WEAPONTYPE_SNIPERRIFLE:
            fGunShellSize = 0.25f;
            fGunShellPosAdd = 0.2f;
            break;
        case WEAPONTYPE_SHOTGUN:
        case WEAPONTYPE_SAWNOFF_SHOTGUN:
        case WEAPONTYPE_SPAS12_SHOTGUN:
            fGunShellSize = 0.45f;
            fGunShellPosAdd = 0.3f;
            break;
        default:
            break;
        }

        if (fGunShellSize > 0.0f)
        {
            CPointLights::AddLight(0, vecShotGunBarrel, CVector(0.0f, 0.0f, 0.0f), 3.0f, 0.25f, 0.22f, 0.0f, 0, false,
                                   NULL);

            bool bDoGunFlash = true;
            if (pEntity->GetIsTypePed() && ((CPed *)pEntity)->m_pWeaponFlashFrame)
                bDoGunFlash = false;

            g_fx.TriggerGunshot(pEntity, vecShotGunBarrel, fxShotVector, bDoGunFlash);

            CVector gunshellPos = vecShotGunBarrel;
            gunshellPos.x -= fxShotVector.x * fGunShellPosAdd;
            gunshellPos.y -= fxShotVector.y * fGunShellPosAdd;
            gunshellPos.z -= fxShotVector.z * fGunShellPosAdd;
            AddGunshell(pEntity, gunshellPos, CVector2D::ConvertTo2D(pEntity->GetMatrix().GetRight()), fGunShellSize);
        }
    }

    if (pTargetEnt ? (pTargetEnt->GetIsPhysical() && ((CPhysical *)pTargetEnt)->m_nPhysicalFlags.bIsInWater)
                   : ((pThisPed && pThisPed->IsPlayer() && vecShotVector.z < vecShotOrigin.z) ||
                      (pEntity->GetStatus() == STATUS_PLAYER && vecShotVector.z < vecShotOrigin.z)))
    {
        CVector waterPos;
        if ((pHitEntity && CWaterLevel::TestLineAgainstWater(vecShotOrigin, colPoint.GetPosition(), &waterPos)) ||
            (!pHitEntity && CWaterLevel::TestLineAgainstWater(vecShotOrigin, vecShotVector, &waterPos)))
        {
            g_fx.TriggerBulletSplash(waterPos);

            AudioEngine.ReportBulletHit(NULL, 39, waterPos, 0.0f);
        }
    }

    int nLookSpreadShots = 0;
    if (CWorld::fWeaponSpreadRate > 0.0f && pHitEntity &&
        !(pHitEntity->GetIsTypeVehicle() && colPoint.GetPieceTypeB() >= 13 && colPoint.GetPieceTypeB() <= 16))
    {
        while (pHitEntity)
        {
            nLookSpreadShots++;
            int p;
            int nNumPellets = m_eWeaponType == WEAPONTYPE_SPAS12_SHOTGUN ? SPAS_NUM_PELLETS : SHOTGUN_NUM_PELLETS;

            CMatrix hitPointMatrix;
            SetUpPelletCol(nNumPellets, pEntity, pHitEntity, vecShotOrigin, colPoint, hitPointMatrix);

            float aPelletLineRatios[15];
            for (p = 0; p < 15; p++)
                aPelletLineRatios[p] = 1.0f;

            CColModel *pHitCol;
            if (pHitEntity->GetIsTypePed())
                pHitCol = ((CPedModelInfo *)CModelInfo::GetModelInfo(pHitEntity->GetModelIndex()))
                              ->AnimatePedColModelSkinned((RpClump *)pHitEntity->m_pRwObject);
            else
                pHitCol = &pHitEntity->GetColModel();

            CCollision::ProcessColModels(hitPointMatrix, ms_PelletTestCol, pHitEntity->GetMatrix(), *pHitCol,
                                         CWorld::m_aTempColPts, CWorld::m_aTempColPts, aPelletLineRatios, false);

            int nCountHits = 0;
            int nLastHit = 0;
            for (p = 0; p < nNumPellets; p++)
            {
                if (aPelletLineRatios[p] < 1.0f)
                {
                    nCountHits++;
                    nLastHit = p;
                }
            }

            for (p = 0; p < nNumPellets; p++)
            {
                if (aPelletLineRatios[p] < 1.0f)
                {
                    if (p == nLastHit)
                        DoBulletImpact(pEntity, pHitEntity, &vecShotGunBarrel, &CWorld::m_aTempColPts[p].GetPosition(),
                                       &CWorld::m_aTempColPts[p], -nCountHits);
                    else
                        DoBulletImpact(pEntity, pHitEntity, &vecShotGunBarrel, &CWorld::m_aTempColPts[p].GetPosition(),
                                       &CWorld::m_aTempColPts[p], 1);
                }
            }

            if (pHitEntity->GetIsTypePed() || pHitEntity->GetIsTypeVehicle())
            {
                if ((aPelletLineRatios[0] == 1.0f || (float)nCountHits / (float)nNumPellets < 0.5f) &&
                    nLookSpreadShots < 2)
                {
                    CWorld::pIgnoreEntity = pHitEntity;
                    pHitEntity = NULL;
                    vecShotOrigin = colPoint.GetPosition();
                    ProcessLineOfSight(vecShotOrigin, vecShotVector, colPoint, pHitEntity, m_eWeaponType, pEntity, true,
                                       true, true, true, true, false, false);
                }
                else
                    pHitEntity = NULL;
            }
            else
            {
                DoBulletImpact(pEntity, pHitEntity, &vecShotGunBarrel, &vecShotVector, &colPoint, 0);
                pHitEntity = NULL;
            }
        }
    }
    else
        DoBulletImpact(pEntity, pHitEntity, &vecShotGunBarrel, &vecShotVector, &colPoint, 0);

    CWorld::ResetLineTestOptions();

    return true;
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

bool CWeapon::FireInstantHitFromCar(CVehicle *pVehicle, bool LeftIsTrue_FalseIsRight, bool RightIsTrue_ForceForBikes)
{
    // vecShotVector first: the original has vecShotOrigin at sp+0x40 and vecShotVector at sp+0x50 (location lists)
    CVector vecShotVector, vecShotOrigin, vecFlashOrigin;

    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, WEAPONSKILL_STD);
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex());

    if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        if (pVehicle->pDriver)
        {
            vecShotOrigin = pWeaponInfo->GetWeaponFireOffset();
            RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)pVehicle->pDriver->m_pRwObject);
            // ped frame 6: no name in the DWARF
            int32 nBone = RpHAnimIDGetIndex(pHierarchy, pVehicle->pDriver->m_aPedFrames[6]->boneTag);

            RwMatrix *pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];

            RwV3dTransformPoints(&vecShotOrigin, &vecShotOrigin, 1, pMatrix);
            vecShotOrigin += pVehicle->m_vecMoveSpeed * CTimer::GetTimeStep();

            if (LeftIsTrue_FalseIsRight)
                vecShotVector = vecShotOrigin - pWeaponInfo->GetWeaponRange() * pVehicle->GetMatrix().GetRight();
            else if (RightIsTrue_ForceForBikes)
                vecShotVector = vecShotOrigin + pWeaponInfo->GetWeaponRange() * pVehicle->GetMatrix().GetRight();
            else
                vecShotVector = vecShotOrigin + pWeaponInfo->GetWeaponRange() * pVehicle->GetMatrix().GetForward();
        }
        else
        {
            if (LeftIsTrue_FalseIsRight)
            {
                vecShotOrigin = pVehicle->GetMatrix() * CVector(-pVehicle->GetColModel().GetBoundBoxMax().x - 0.25f,
                                                                pModelInfo->GetFrontSeatPosn().y - 0.05f +
                                                                    (CGeneral::GetRandomNumber() & 255) * 0.001f,
                                                                pModelInfo->GetFrontSeatPosn().z + 0.63f);
                vecShotOrigin += pVehicle->m_vecMoveSpeed * CTimer::GetTimeStep();
                vecShotVector =
                    pVehicle->GetMatrix() * CVector(-pWeaponInfo->GetWeaponRange(), pModelInfo->GetFrontSeatPosn().y,
                                                    pModelInfo->GetFrontSeatPosn().z + 0.6f);
            }
            else if (RightIsTrue_ForceForBikes)
            {
                vecShotOrigin = pVehicle->GetMatrix() * CVector(pVehicle->GetColModel().GetBoundBoxMax().x + 0.25f,
                                                                pModelInfo->GetFrontSeatPosn().y - 0.18f +
                                                                    (CGeneral::GetRandomNumber() & 255) * 0.001f,
                                                                pModelInfo->GetFrontSeatPosn().z + 0.52f);
                vecShotOrigin += pVehicle->m_vecMoveSpeed * CTimer::GetTimeStep();
                vecShotVector =
                    pVehicle->GetMatrix() * CVector(pWeaponInfo->GetWeaponRange(), pModelInfo->GetFrontSeatPosn().y,
                                                    pModelInfo->GetFrontSeatPosn().z + 0.5f);
            }
            else
            {
                vecShotOrigin = pVehicle->GetMatrix() * CVector(-0.4f + (CGeneral::GetRandomNumber() & 255) * 0.001f,
                                                                pModelInfo->GetFrontSeatPosn().y +
                                                                    pVehicle->GetColModel().GetBoundBoxMax().y + 0.2f,
                                                                pModelInfo->GetFrontSeatPosn().z + 0.55f);
                vecShotOrigin += pVehicle->m_vecMoveSpeed * CTimer::GetTimeStep();
                vecShotVector = pVehicle->GetMatrix() *
                                CVector(0.0f, pWeaponInfo->GetWeaponRange(), pModelInfo->GetFrontSeatPosn().z + 0.5f);
            }
        }
    }
    else
    {
        if (RightIsTrue_ForceForBikes)
        {
            vecShotOrigin = pWeaponInfo->GetWeaponFireOffset() * 1.8f;
            vecShotOrigin.z -= 0.1f;
        }
        else
            vecShotOrigin = pWeaponInfo->GetWeaponFireOffset();

        RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)pVehicle->pDriver->m_pRwObject);
        const int32 nBone = RpHAnimIDGetIndex(pHierarchy, pVehicle->pDriver->m_aPedFrames[6]->boneTag);

        RwMatrix *pMatrix = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[nBone];

        RwV3dTransformPoints(&vecShotOrigin, &vecShotOrigin, 1, pMatrix);
        vecShotOrigin += pVehicle->m_vecMoveSpeed * CTimer::GetTimeStep();

        if (LeftIsTrue_FalseIsRight)
            vecShotVector = vecShotOrigin - pWeaponInfo->GetWeaponRange() * pVehicle->GetMatrix().GetRight();
        else if (RightIsTrue_ForceForBikes)
            vecShotVector = vecShotOrigin + pWeaponInfo->GetWeaponRange() * pVehicle->GetMatrix().GetRight();
        else
            vecShotVector = vecShotOrigin + pWeaponInfo->GetWeaponRange() * pVehicle->GetMatrix().GetForward();
    }

    vecShotVector += CVector((CGeneral::GetRandomNumber() & 255) * 0.01f - 1.28f,
                             (CGeneral::GetRandomNumber() & 255) * 0.01f - 1.28f,
                             (CGeneral::GetRandomNumber() & 255) * 0.01f - 1.28f);

    DoDriveByAutoAiming(FindPlayerPed(-1), pVehicle, &vecShotOrigin, &vecShotVector, false);

    CWeapon::FireInstantHitFromCar2(vecShotOrigin, vecShotVector, pVehicle, pVehicle->pDriver);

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

    if (!CWorld::GetIsLineOfSightClear(vecStart, vecEnd, true, true, false, true, false, false, false))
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
    else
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

void CWeapon::DoBulletImpact(CEntity *pEntity, CEntity *pHitEntity, CVector *pShotOrigin, CVector *pShotTarget,
                             CColPoint *pColPoint, int nIncrementalHit)
{
    CVector Temp;
    CWeaponInfo *pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, 1);
    if (pEntity && pEntity->GetIsTypePed())
        pWeaponInfo = CWeaponInfo::GetWeaponInfo(m_eWeaponType, ((CPed *)pEntity)->GetWeaponSkill());

    CPlayerPed *pPlayerPed = NULL;
    if (pEntity && pEntity->GetIsTypePed() && ((CPed *)pEntity)->IsPlayer() == true)
    {
        pPlayerPed = (CPlayerPed *)pEntity;
        CCrime::ReportCrime(CRIME_POSSESSION_GUN, pHitEntity, pPlayerPed);
    }

    if (pHitEntity)
    {
        if (nIncrementalHit)
        {
            Temp = pColPoint->GetPosition() - *pShotOrigin;
            Temp = 0.4f * Temp + *pShotOrigin;
        }
        else
            Temp = *pShotOrigin;

        CBulletTraces::AddTrace(&Temp, &pColPoint->GetPosition(), m_eWeaponType, pEntity);

        if ((pPlayerPed && pHitEntity != pEntity) || pEntity->GetStatus() == STATUS_PLAYER)
        {
            if (pHitEntity->GetIsTypePed() || pHitEntity->GetIsTypeVehicle() || pHitEntity->GetIsTypeObject())
            {
                if (CStats::GetStatValue(128) <= CStats::GetStatValue(126))
                {
                    CStats::IncrementStat(128, 1.0f);
                }
            }

            if (m_eWeaponType >= WEAPONTYPE_PISTOL && m_eWeaponType <= WEAPONTYPE_TEC9)
            {
                bool8 bValidShot = false;
                if (pEntity->GetIsTypePed())
                {
                    CPed *pPed = (CPed *)pEntity;
                    CEntity *pTestEntityHealth = pHitEntity;
                    if (pPed->GetWeaponLockOnTarget())
                        pTestEntityHealth = pPed->GetWeaponLockOnTarget();

                    if (pTestEntityHealth->GetIsTypePed() && ((CPed *)pTestEntityHealth)->m_nHealth > 0.0f)
                        bValidShot = true;
                    else if (pTestEntityHealth->GetIsTypeVehicle() &&
                             ((CVehicle *)pTestEntityHealth)->m_nHealth > 0.0f &&
                             pTestEntityHealth->GetStatus() != STATUS_WRECKED)
                        bValidShot = true;
                    else if (pTestEntityHealth->GetIsTypeObject() && ((CObject *)pTestEntityHealth)->m_fHealth > 0.0f &&
                             ((CObject *)pTestEntityHealth)->m_nCollisionDamageEffect &&
                             ((CObject *)pTestEntityHealth)->m_pObjectInfo->m_fCollisionDamageMultiplier >= 0.5f)
                        bValidShot = true;

                    if (pTestEntityHealth->GetIsTypeVehicle() &&
                        (!((CVehicle *)pTestEntityHealth)->m_nVehicleFlags.bCanBeDamaged ||
                         ((CPhysical *)pTestEntityHealth)->m_nPhysicalFlags.bNotDamagedByBullets))
                        bValidShot = false;

                    if (pTestEntityHealth->GetIsTypeVehicle() &&
                        pColPoint->GetPieceTypeB() >= COLPOINT_PIECETYPE_FRONTLEFTWHEEL &&
                        pColPoint->GetPieceTypeB() <= COLPOINT_PIECETYPE_REARRIGHTWHEEL &&
                        ((CVehicle *)pTestEntityHealth)->BurstTyre(pColPoint->GetPieceTypeB(), true) == false)
                        bValidShot = false;

                    if (pTestEntityHealth->GetIsTypePed() &&
                        CPedGroups::AreInSameGroup((CPed *)pTestEntityHealth, pPed))
                        bValidShot = false;
                }

                if (bValidShot)
                    CStats::UpdateStatsWhenWeaponHit(m_eWeaponType);
            }
        }

        if (pHitEntity->GetIsTypePed())
        {
            CPed *pHitPed = (CPed *)pHitEntity;
            CPed *pThisPed = NULL;
            if (pEntity->GetIsTypePed())
                pThisPed = (CPed *)pEntity;

            if (pThisPed && pThisPed->GetPedType() == pHitPed->GetPedType() &&
                pThisPed->GetPedType() != PEDTYPE_CIVMALE && pThisPed->GetPedType() != PEDTYPE_CIVFEMALE &&
                !pThisPed->IsPlayer())
                return;

            if (pThisPed == pHitPed)
                return;

            bool8 damageEventAccepted = true;
            if (nIncrementalHit <= 0)
            {
                CVector vBulletPath = *pShotTarget - *pShotOrigin;
                vBulletPath.Normalise();
                float fDotP = DotProduct(vBulletPath, pColPoint->GetNormal());
                if (fDotP < 0.0f)
                {
                    float fAngleOfIncidence = CMaths::ASin(-fDotP) * 180.0f / PI;
                    AudioEngine.ReportBulletHit(pHitEntity, pColPoint->GetSurfaceTypeB(), pColPoint->GetPosition(),
                                                fAngleOfIncidence);
                }

                CVector vecTarget = pHitEntity->GetPosition();
                CVector2D vec2DPedDist(pShotOrigin->x - vecTarget.x, pShotOrigin->y - vecTarget.y);
                int32 dir = pHitPed->GetLocalDirection(vec2DPedDist);

                Int32 DamageDone = pWeaponInfo->m_nDamage;
                if (nIncrementalHit < 0)
                    DamageDone *= -nIncrementalHit;

                if (pEntity->GetIsTypePed() && ((CPed *)pEntity)->IsPlayer() == true &&
                    (pHitEntity->GetPosition() - *pShotOrigin).Magnitude() < 1.0f &&
                    !pHitPed->m_nPedFlags.bNoCriticalHits && m_eWeaponType != WEAPONTYPE_SHOTGUN &&
                    m_eWeaponType != WEAPONTYPE_SPAS12_SHOTGUN)
                    DamageDone = 150;

                damageEventAccepted = GenerateDamageEvent(pHitPed, pEntity, m_eWeaponType, DamageDone,
                                                          (ePedPieceTypes)pColPoint->GetPieceTypeB(), dir);
            }

            if (pEntity->GetIsTypePed() && ((CPed *)pEntity)->IsPlayer() == true)
            {
                CCrime::ReportCrime(CRIME_SHOOT_PED, pHitEntity, (CPed *)pEntity);
            }

            if (CLocalisation::Blood() && damageEventAccepted)
            {
                uint8 magBlood = 8;
                if (nIncrementalHit)
                    magBlood = 4;

                if (pColPoint->GetPieceTypeB() == PED_SPHERE_HEAD)
                {
                    magBlood = 16;
                    if (pHitPed->m_nHealth < 0.0f)
                        magBlood = 32;
                }

                g_fx.AddBlood(pColPoint->GetPosition(), pColPoint->GetNormal(), magBlood,
                              pHitPed->m_lightingFromCollision);
            }
        }
        else
        {
            CGlass::WasGlassHitByBullet(pHitEntity, pColPoint->GetPosition());
            uint8 nNumParticles = 8;
            if (nIncrementalHit)
                nNumParticles = 2;

            switch (pHitEntity->GetType())
            {
            case ENTITY_TYPE_VEHICLE:
                if (pColPoint->GetPieceTypeB() >= COLPOINT_PIECETYPE_FRONTLEFTWHEEL &&
                    pColPoint->GetPieceTypeB() <= COLPOINT_PIECETYPE_REARRIGHTWHEEL)
                {
                    ((CVehicle *)pHitEntity)->BurstTyre(pColPoint->GetPieceTypeB(), true);
                    g_fx.AddTyreBurst(pColPoint->GetPosition(), pColPoint->GetNormal());

                    if (pEntity && pEntity->GetType() == ENTITY_TYPE_PED)
                    {
                        CVehicle *pVeh = (CVehicle *)pHitEntity;
                        if (pVeh->pDriver)
                        {
                            CEventVehicleDamageWeapon event(pVeh, pEntity, m_eWeaponType);
                            pVeh->pDriver->GetPedIntelligence()->AddEvent(event, false);
                        }
                        for (int loop = 0; loop < pVeh->m_nMaxPassengers; loop++)
                        {
                            if (pVeh->pPassengers[loop])
                            {
                                CEventVehicleDamageWeapon event(pVeh, pEntity, m_eWeaponType);
                                pVeh->pPassengers[loop]->GetPedIntelligence()->AddEvent(event, false);
                            }
                        }
                    }
                }
                else
                {
                    float fDamage = pWeaponInfo->GetWeaponDamage();
                    if (pPlayerPed &&
                        TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TWOPLAYER_IN_CAR_AND_SHOOTING)
                        fDamage *= 2.0f;

                    ((CVehicle *)pHitEntity)->InflictDamage(pEntity, m_eWeaponType, fDamage, pColPoint->GetPosition());

                    if (TheCamera.IsSphereVisible(pColPoint->GetPosition(), 1.0f) == true)
                    {
                        float lightMult = CColTriangle::CalculateLighting(pColPoint->GetLightingB(), 0.5f);
                        g_fx.AddBulletImpact(pColPoint->GetPosition(), pColPoint->GetNormal(),
                                             pColPoint->GetSurfaceTypeB(), nNumParticles, lightMult);
                    }

                    float fShootForce = -10.0f;
                    switch (m_eWeaponType)
                    {
                    case WEAPONTYPE_DESERT_EAGLE:
                    case WEAPONTYPE_MINIGUN:
                        fShootForce = -20.0f;
                        break;
                    case WEAPONTYPE_SHOTGUN:
                    case WEAPONTYPE_SPAS12_SHOTGUN:
                        fShootForce = -4.0f;
                        break;
                    default:
                        break;
                    }

                    if (g_LoadMonitor.GetProcLevel() < 2)
                    {
                        fShootForce *= CMaths::Min(((CPhysical *)pHitEntity)->m_fMass / 1000.0f, 1.0f);
                        ((CPhysical *)pHitEntity)
                            ->ApplyForce(fShootForce * pColPoint->GetNormal(),
                                         pColPoint->GetPosition() - pHitEntity->GetPosition(), true);
                    }
                }
                break;
            case ENTITY_TYPE_BUILDING:
                if (TheCamera.IsSphereVisible(pColPoint->GetPosition(), 1.0f) == true)
                {
                    float lightMult = CColTriangle::CalculateLighting(pColPoint->GetLightingB(), 0.5f);
                    g_fx.AddBulletImpact(pColPoint->GetPosition(), pColPoint->GetNormal(), pColPoint->GetSurfaceTypeB(),
                                         nNumParticles, lightMult);
                }
                if (pPlayerPed)
                {
                    if (pPlayerPed->GetPlayerData())
                        pPlayerPed->GetPlayerData()->m_nModelIndexOfLastBuildingShot = pHitEntity->GetModelIndex();
                }
                break;
            case ENTITY_TYPE_OBJECT:
            {
                if (TheCamera.IsSphereVisible(pColPoint->GetPosition(), 1.0f) == true)
                {
                    float lightMult = CColTriangle::CalculateLighting(pColPoint->GetLightingB(), 0.5f);
                    g_fx.AddBulletImpact(pColPoint->GetPosition(), pColPoint->GetNormal(), pColPoint->GetSurfaceTypeB(),
                                         nNumParticles, lightMult);
                }

                CObject *pObj = (CObject *)pHitEntity;
                if (pObj->m_nCollisionDamageEffect >= 200)
                {
                    if (pObj->m_pObjectInfo->m_gunBreakMode == 1)
                        pObj->ObjectDamage(151.0f, &pColPoint->GetPosition(), &pColPoint->GetNormal(), pEntity,
                                           m_eWeaponType);
                    else if (pObj->m_pObjectInfo->m_gunBreakMode == 2)
                        pObj->ObjectDamage(151.0f * pObj->m_pObjectInfo->m_smashMult, &pColPoint->GetPosition(),
                                           &pColPoint->GetNormal(), pEntity, m_eWeaponType);
                    else
                        pObj->ObjectDamage(50.0f, &pColPoint->GetPosition(), &pColPoint->GetNormal(), pEntity,
                                           m_eWeaponType);
                }
                else if (!pObj->m_nPhysicalFlags.bInfiniteMass &&
                         pObj->m_pObjectInfo->m_fCollisionDamageMultiplier < 99.9f)
                {
                    if (pObj->GetIsStatic() && pObj->m_pObjectInfo->m_fUprootLimit <= 0.0f)
                    {
                        pObj->SetIsStatic(false);
                        pObj->AddToMovingList();
                    }
                    if (!pObj->GetIsStatic())
                    {
                        float fShootForce = -2.0f;
                        if (pObj->m_nPhysicalFlags.bPoolBallPhysics || pObj->m_nPhysicalFlags.bDoorPhysics)
                            fShootForce = -0.2f;
                        if (nIncrementalHit)
                            fShootForce *= 0.2f;
                        pObj->ApplyForce(fShootForce * pColPoint->GetNormal(),
                                         pColPoint->GetPosition() - pObj->GetPosition(), true);
                    }
                    pObj->ObjectDamage(50.0f, &pColPoint->GetPosition(), &pColPoint->GetNormal(), pEntity,
                                       m_eWeaponType);
                }
                else
                    pObj->ObjectDamage(50.0f, &pColPoint->GetPosition(), &pColPoint->GetNormal(), pEntity,
                                       m_eWeaponType);
                break;
            }
            default:
                break;
            }

            if (nIncrementalHit <= 0)
            {
                CVector vBulletPath = *pShotTarget - *pShotOrigin;
                vBulletPath.Normalise();
                float fDotP = DotProduct(vBulletPath, pColPoint->GetNormal());
                if (fDotP < 0.0f)
                {
                    float fAngleOfIncidence = CMaths::ASin(-fDotP) * 180.0f / PI;
                    AudioEngine.ReportBulletHit(pHitEntity, pColPoint->GetSurfaceTypeB(), pColPoint->GetPosition(),
                                                fAngleOfIncidence);
                }
            }
        }
    }
    else
    {
        CVector VecTarget;
        CBulletTraces::AddTrace(pShotOrigin, pShotTarget, m_eWeaponType, pEntity);
    }

    if (pEntity && pEntity->GetIsTypePed())
    {
        CPed *pPed = (CPed *)pEntity;
        if (pPed->GetPedType() == PEDTYPE_PLAYER1 || pPed->GetPedType() == PEDTYPE_PLAYER2)
        {
            CPad::GetPad(pPed->GetPedType())
                ->StartShake_Distance(240, 128, FindPlayerPed(-1)->GetPosition().x, FindPlayerPed(-1)->GetPosition().y,
                                      FindPlayerPed(-1)->GetPosition().z);
        }
    }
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
                               (ppResults[i]->GetMatrix().tz + ShotGoingUpPerMeter * HorizontalDist));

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

    float radius = (*pShotTarget - *pShotOrigin).Magnitude();

    if (pEntity == NULL)
        return;

    CWorld::FindObjectsInRange(*pShotOrigin, radius, true, &nNumPeds, 16, ppResults, false, false, true, false, false);

    if (bDoVehicles)
    {
        CWorld::FindObjectsInRange(*pShotOrigin, radius, true, &nNumVehicles, 16, &ppResults[nNumPeds], false, true,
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
            CAnimBlendAssociation *pReloadAnim = NULL;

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
            }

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
    AssocGroupId nAnimGroup = ANIM_STD_PED;

    bool bCanShootFwd = false;

    if (GetRideAnimData())
    {
        bCanShootFwd = true;
        nAnimGroup = GetRideAnimData()->m_animGroup;
        nAnimIds[0] = ANIM_BIKE_DRIVEBY_LHS;
        nAnimIds[1] = ANIM_BIKE_DRIVEBY_RHS;
        nAnimIds[2] = ANIM_BIKE_DRIVEBY_FORWARD;
    }
    else if (m_nVehicleFlags.bLowVehicle)
    {
        nAnimIds[0] = ANIM_STD_CAR_DRIVEBY_LEFT_LO;
        nAnimIds[1] = ANIM_STD_CAR_DRIVEBY_RIGHT_LO;
        nAnimIds[2] = ANIM_STD_NUM;
    }
    else
    {
        nAnimIds[0] = ANIM_STD_CAR_DRIVEBY_LEFT;
        nAnimIds[1] = ANIM_STD_CAR_DRIVEBY_RIGHT;
        nAnimIds[2] = ANIM_STD_NUM;
    }

    bool bFireWeapon = false;

    if (GetVehicleType() == VEHICLE_TYPE_BMX)
    {
        if (pPad->GetCarGunFired(bCanShootFwd, false) == 1)
            bFireWeapon = true;
    }
    else if (pPad->GetCarGunFired(bCanShootFwd, false))
        bFireWeapon = true;

    pWeapon->Update(NULL);

    bool bLookLeft = false;
    bool bLookRight = false;
    CAnimBlendAssociation *pAnim = NULL;

    if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN || TheCamera.m_bObbeCinematicCarCamOn ||
        TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TWOPLAYER_IN_CAR_AND_SHOOTING)
    {
        if (pPad->GetLookLeft(true))
            bLookLeft = true;
        if (pPad->GetLookRight(true))
            bLookRight = true;
    }
    else
    {
        if (TheCamera.Cams[TheCamera.ActiveCam].LookingLeft)
            bLookLeft = true;
        if (TheCamera.Cams[TheCamera.ActiveCam].LookingRight)
            bLookRight = true;
    }

    if (((bCanShootFwd && bFireWeapon) || (!bCanShootFwd && (bLookLeft || bLookRight))) && pWeapon->m_nAmmoTotal > 0)
    {
        if (bLookLeft)
        {
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->m_pRwObject, nAnimIds[0]);
            if (pAnim == NULL || pAnim->GetBlendDelta() < 0.0f)
                pAnim =
                    CAnimManager::BlendAnimation((RpClump *)pPlayerPed->m_pRwObject, nAnimGroup, nAnimIds[0], 16.0f);
        }
        else if (bLookRight)
        {
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->m_pRwObject, nAnimIds[1]);
            if (pAnim == NULL || pAnim->GetBlendDelta() < 0.0f)
                pAnim =
                    CAnimManager::BlendAnimation((RpClump *)pPlayerPed->m_pRwObject, nAnimGroup, nAnimIds[1], 16.0f);
        }
        else if (bCanShootFwd)
        {
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->m_pRwObject, nAnimIds[2]);
            if (pAnim == NULL || pAnim->GetBlendDelta() < 0.0f)
                pAnim =
                    CAnimManager::BlendAnimation((RpClump *)pPlayerPed->m_pRwObject, nAnimGroup, nAnimIds[2], 16.0f);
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

        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->m_pRwObject, nAnimIds[0]);
        if (pAnim)
            pAnim->SetBlendDelta(-8.0f);

        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->m_pRwObject, nAnimIds[1]);
        if (pAnim)
            pAnim->SetBlendDelta(-8.0f);

        if (bCanShootFwd)
            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPlayerPed->m_pRwObject, nAnimIds[2]);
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
                        TestDist = Distance;
                        pResult = pPed;

                        if (pTargetScreenX)
                        {
                            *pTargetScreenX = ScreenCoords.x / (RsGlobal.screenWidth * 0.5f) - 1.0f;
                            *pTargetScreenY = ScreenCoords.y / (RsGlobal.screenHeight * 0.5f) - 1.0f;
                        }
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
                        TestDist = Distance;
                        pResult = pVehicle;

                        if (pTargetScreenX)
                        {
                            *pTargetScreenX = ScreenCoords.x / (RsGlobal.screenWidth * 0.5f) - 1.0f;
                            *pTargetScreenY = ScreenCoords.y / (RsGlobal.screenHeight * 0.5f) - 1.0f;
                        }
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
            m_pWeaponFxSys->SetConstTime(true, 1.0f);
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
            if (pPed->m_pMyVehicle)
            {
                if (pPed->m_pMyVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BIKE)
                    return 3.0f;
            }
            if (pPed->m_pAttachToEntity && pPed->m_pAttachToEntity->GetIsTypeVehicle())
            {
                CVehicle *pVeh = (CVehicle *)pPed->m_pAttachToEntity;
                if (pVeh->GetBaseVehicleType() != VEHICLE_TYPE_BIKE)
                    return 3.0f;
            }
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
