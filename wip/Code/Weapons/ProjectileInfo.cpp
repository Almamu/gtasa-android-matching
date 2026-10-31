// Doesn't match yet (11 of 13 functions match):
// - AddProjectile is 2388 bytes against the original's 2384 (the DWARF's `physical` local, line 554, took 4). The two switches, the rocket aiming and the collision
//   sphere setup are decoded; what's left is register allocation (the original keeps the owner in r10 and spills
//   TimeExpires to the stack; ours keeps TimeExpires in a register) and the original tail-merging the identical
//   FREEFALL_BOMB and FLARE cases (only the TimeExpires constant differs). Statement orders in those two cases didn't
//   help. In the original both cases load the constant into r1 and jump into one shared tail (`ldr r0, [r0]` of
//   the timer onwards, the TimeExpires add at the GetIsPhysical join); ours keeps FREEFALL's constant in r3 and adds
//   it before the branch. Also tried (no change at all): `GetIsPhysical() == true`, `2000000 + time`, zeroing
//   vecMoveSpeed before an `if` without `else`, `GetMoveSpeed()`, `CVector(0, 0, 0)`. Round-tripping the IR through
//   `-S -emit-llvm` changes this function (2372 bytes), so IR experiments here need care.
// - Update is 3664 bytes against the original's 3600. `CVector vel;` and `vel = CrossProduct(...)` are on separate
//   lines as the DWARF says (vel declared on line 878, the call on 879); that gives the original's frame (0x110) and
//   its copy of CrossProduct's result into vel, but is 64 bytes longer than `CVector vel = CrossProduct(...)` (3596
//   bytes, frame 0x18 smaller). What's left: the original hoists more float constants and GOT pointers into
//   registers at the top, and tail-merges the ROCKET case's line-of-sight test into ROCKET_HS's (ROCKET jumps to
//   the shared call after setting up its arguments); ours keeps both copies.
#include "ProjectileInfo.h"
#include "explosion.h"
#include "../Audio/AudioEngine.h"
#include "../Collision/ColModel.h"
#include "../Collision/ColSphere.h"
#include "../Core/Camera.h"
#include "../Core/General.h"
#include "../Core/ModelIndices.h"
#include "../Core/Placeable.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Effects/fx.h"
#include "../Effects/fxManager.h"
#include "../Effects/fxUtils.h"
#include "../Effects/fxSystem.h"
#include "../FrontEnd/Radar.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/ObjectData.h"
#include "../Objects/Projectile.h"
#include "../Peds/Ped.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/specialfx.h"
#include "../RwStuff/MemoryMgr.h"
#include "../Vehicles/Vehicle.h"
#include "Weapon.h"

CProjectileInfo gaProjectileInfo[32];
CProjectile *CProjectileInfo::ms_apProjectile[32];

void CProjectileInfo::Initialise()
{
    for (int32 i = 0; i < 32; i++)
    {
        ms_apProjectile[i] = NULL;

        gaProjectileInfo[i].m_eProjectileType = WEAPONTYPE_GRENADE;
        gaProjectileInfo[i].m_pEntProjectileOwner = NULL;
        gaProjectileInfo[i].m_fTimeExpires = 0;
        gaProjectileInfo[i].m_bProjectileActive = false;

        gaProjectileInfo[i].m_fxSystem = NULL;
    }
}

void CProjectileInfo::RemoveFXSystem(bool8 instantly)
{
    if (m_fxSystem)
    {
        if (instantly)
            g_fxMan.DestroyFxSystem(m_fxSystem);
        else
            m_fxSystem->Kill();

        m_fxSystem = NULL;
    }
}

void CProjectileInfo::Shutdown()
{
    for (int32 i = 0; i < 32; i++)
    {
        if (gaProjectileInfo[i].m_fxSystem)
        {
            g_fxMan.DestroyFxSystem(gaProjectileInfo[i].m_fxSystem);
            gaProjectileInfo[i].m_fxSystem = NULL;
        }
    }
}

CProjectileInfo *CProjectileInfo::GetProjectileInfo(int32 i)
{
    return &gaProjectileInfo[i];
}

bool CProjectileInfo::AddProjectile(CEntity *pEntProjOwner, eWeaponType ProjType, CVector vecInitialPosition,
                                    float ThrowForce, CVector *pFireDirn, CEntity *pTargetEntity)
{
    float fHeading;
    float fTransY, fTransZ, fSpeed;
    CMatrix mat;
    CVector vecMoveSpeed;
    UInt32 TimeExpires;
    float Elasticity = 0.75f;
    bool bDoGravity = true;
    UInt8 CollisionSpecial = 0;

    switch (ProjType)
    {
    case WEAPONTYPE_TEARGAS:
        TimeExpires = CTimer::GetTimeInMilliseconds() + 20000;

        if (ThrowForce == 0.0f)
            fSpeed = 0.0f;
        else
            fSpeed = ThrowForce * 0.22f + 0.15f;

        fHeading = pEntProjOwner->GetHeading();
        mat.SetTranslate(0.0f, 0.0f, 0.0f);
        mat.RotateZ(fHeading);
        mat.Translate(vecInitialPosition);

        fTransZ = ThrowForce * 0.4f + 0.4f;
        vecMoveSpeed = CVector(-fSpeed * CMaths::Sin(fHeading), fSpeed * CMaths::Cos(fHeading), fTransZ * fSpeed);
        Elasticity = 0.5f;
        CollisionSpecial = 5;
        break;
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
        TimeExpires = CTimer::GetTimeInMilliseconds() + 2000;

        if (ThrowForce == 0.0f)
            fSpeed = 0.0f;
        else
            fSpeed = ThrowForce * 0.22f + 0.15f;

        if (ProjType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
            fSpeed *= 0.5f;
        Elasticity = 0.5f;

        fHeading = pEntProjOwner->GetHeading();
        if (pEntProjOwner->GetIsTypeVehicle())
            fHeading = CGeneral::LimitRadianAngle(fHeading + PI);

        mat.SetTranslate(0.0f, 0.0f, 0.0f);
        mat.RotateZ(fHeading);
        mat.Translate(vecInitialPosition);

        fTransZ = ThrowForce * 0.4f + 0.4f;
        vecMoveSpeed = CVector(-fSpeed * CMaths::Sin(fHeading), fSpeed * CMaths::Cos(fHeading), fTransZ * fSpeed);
        if (pEntProjOwner->GetModelIndex() == 405)
            vecMoveSpeed += ((CPhysical *)pEntProjOwner)->m_vecMoveSpeed;

        if (ProjType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
            Elasticity = 0.03f;
        CollisionSpecial = 5;
        break;
    case WEAPONTYPE_MOLOTOV:
        TimeExpires = CTimer::GetTimeInMilliseconds() + 2000;

        fSpeed = CMaths::Max(ThrowForce * 0.22f + 0.15f, 0.2f);
        fHeading = pEntProjOwner->GetHeading();

        mat.SetTranslate(0.0f, 0.0f, 0.0f);
        mat.RotateZ(fHeading);
        mat.Translate(vecInitialPosition);

        fTransZ = ThrowForce * 0.2f + 0.4f;
        vecMoveSpeed = CVector(-fSpeed * CMaths::Sin(fHeading), fSpeed * CMaths::Cos(fHeading), fTransZ * fSpeed);
        break;
    case WEAPONTYPE_ROCKET:
    case WEAPONTYPE_ROCKET_HS:
        if (ProjType == WEAPONTYPE_ROCKET)
        {
            TimeExpires = CTimer::GetTimeInMilliseconds() + 3000;
            fSpeed = 0.4f;
        }
        else
        {
            TimeExpires = CTimer::GetTimeInMilliseconds() + 10000;
            fSpeed = 0.2f;
        }

        if (pEntProjOwner->GetIsTypeVehicle())
        {
            mat = pEntProjOwner->GetMatrix();
            mat.GetTranslate() = vecInitialPosition;
            fSpeed += ((CPhysical *)pEntProjOwner)->m_vecMoveSpeed.Magnitude();
        }
        else if (pEntProjOwner->GetIsTypePed() && ((CPed *)pEntProjOwner)->IsPlayer() == true)
        {
            int TempActiveCam = TheCamera.ActiveCam;
            CVector Right;
            mat.xy = TheCamera.Cams[TempActiveCam].Front.x;
            mat.yy = TheCamera.Cams[TempActiveCam].Front.y;
            mat.zy = TheCamera.Cams[TempActiveCam].Front.z;
            mat.xz = TheCamera.Cams[TempActiveCam].Up.x;
            mat.yz = TheCamera.Cams[TempActiveCam].Up.y;
            mat.zz = TheCamera.Cams[TempActiveCam].Up.z;
            Right = CrossProduct(TheCamera.Cams[TempActiveCam].Up, TheCamera.Cams[TempActiveCam].Front);
            mat.xx = Right.x;
            mat.yx = Right.y;
            mat.zx = Right.z;
            mat.GetTranslate() = vecInitialPosition;
        }
        else if (pFireDirn)
        {
            mat.GetForward() = *pFireDirn;
            mat.GetRight() = pEntProjOwner->GetMatrix().GetRight();
            mat.GetUp() = CrossProduct(mat.GetRight(), mat.GetForward());
            mat.GetTranslate() = vecInitialPosition;
        }
        else
            mat = pEntProjOwner->GetMatrix();

        vecMoveSpeed = Multiply3x3(mat, CVector(0.0f, fSpeed, 0.0f));
        bDoGravity = false;
        break;
    case WEAPONTYPE_FREEFALL_BOMB:
        TimeExpires = CTimer::GetTimeInMilliseconds() + 2000000;
        if (pEntProjOwner->GetIsPhysical())
            vecMoveSpeed = ((CPhysical *)pEntProjOwner)->m_vecMoveSpeed;
        else
            vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        mat = pEntProjOwner->GetMatrix();
        mat.GetTranslate() = vecInitialPosition;
        break;
    case WEAPONTYPE_FLARE:
        CStreaming::RequestModel(MI_FLARE, 0);
        TimeExpires = CTimer::GetTimeInMilliseconds() + 10000;
        if (pEntProjOwner->GetIsPhysical())
            vecMoveSpeed = ((CPhysical *)pEntProjOwner)->m_vecMoveSpeed;
        else
            vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        mat = pEntProjOwner->GetMatrix();
        mat.GetTranslate() = vecInitialPosition;
        break;
    default:
        break;
    }

    int32 i = 0;
    while (gaProjectileInfo[i].m_bProjectileActive && i < 32)
    {
        i++;
    }

    if (i == 32)
        return false;

    switch (ProjType)
    {
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_TEARGAS:
    case WEAPONTYPE_MOLOTOV:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
        ms_apProjectile[i] = new CProjectile(CWeaponInfo::GetWeaponInfo(ProjType, 1)->GetModelId());
        if (ms_apProjectile[i])
        {
            CColModel &colModel = CModelInfo::GetColModel(ms_apProjectile[i]->GetModelIndex());
            CCollisionData *pColData = colModel.GetCollisionData();
            if (!pColData)
            {
                colModel.AllocateData(1, 0, 0, 0, 0, false);
                colModel.GetCollisionData()->m_pSphereArray[0].Set(colModel.GetBoundRadius() * 0.75f,
                                                                   colModel.GetBoundSphere().m_vecCentre, 56, 0, 255);
            }
            else if (pColData->m_nNoOfSpheres == 0 && pColData->m_pSphereArray == NULL)
            {
                pColData->m_nNoOfSpheres = 1;
                pColData->m_pSphereArray = (CColSphere *)CMemoryMgr::Malloc(sizeof(CColSphere));
                pColData->m_pSphereArray[0].Set(colModel.GetBoundRadius() * 0.75f,
                                                colModel.GetBoundSphere().m_vecCentre, 56, 0, 255);
            }
        }
        break;
    case WEAPONTYPE_ROCKET:
    case WEAPONTYPE_ROCKET_HS:
        ms_apProjectile[i] = new CProjectile(CWeaponInfo::GetWeaponInfo(ProjType, 1)->GetModelId());
        break;
    case WEAPONTYPE_FREEFALL_BOMB:
        ms_apProjectile[i] = new CProjectile(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_FREEFALL_BOMB, 1)->GetModelId());
        break;
    case WEAPONTYPE_FLARE:
        ms_apProjectile[i] = new CProjectile(MI_FLARE);
        if (ms_apProjectile[i])
            ms_apProjectile[i]->SetAirResistance(0.9f);
        break;
    default:
        break;
    }

    if (!ms_apProjectile[i])
        return false;

    gaProjectileInfo[i].m_eProjectileType = ProjType;
    gaProjectileInfo[i].m_pEntProjectileOwner = pEntProjOwner;
    pEntProjOwner->RegisterReference(&gaProjectileInfo[i].m_pEntProjectileOwner);
    ms_apProjectile[i]->SetMatrix(mat);
    ms_apProjectile[i]->SetMoveSpeed(vecMoveSpeed);
    ms_apProjectile[i]->m_nPhysicalFlags.bDoGravity = bDoGravity;
    gaProjectileInfo[i].m_fTimeExpires = TimeExpires;
    ms_apProjectile[i]->m_fElasticity = Elasticity;

    if (CollisionSpecial == 5)
        ms_apProjectile[i]->m_pObjectInfo = &CObjectData::ms_aObjectInfo[4];

    gaProjectileInfo[i].m_pTargetEntity = pTargetEntity;
    if (pTargetEntity)
        pTargetEntity->RegisterReference(&gaProjectileInfo[i].m_pTargetEntity);

    gaProjectileInfo[i].m_bProjectileActive = true;
    CWorld::Add(ms_apProjectile[i]);
    ms_apProjectile[i]->RegisterReference((CEntity **)&ms_apProjectile[i]);
    gaProjectileInfo[i].OldCoors = ms_apProjectile[i]->GetPosition();

    if (ProjType == WEAPONTYPE_TEARGAS)
    {
        RwV3d offset = {0.0f, 0.0f, 0.0f};
        RwMatrix *pParentMat = ms_apProjectile[i]->GetRwMatrix();
        if (pParentMat)
        {
            gaProjectileInfo[i].m_fxSystem = g_fxMan.CreateFxSystem("teargasAD", &offset, pParentMat, false);
            if (gaProjectileInfo[i].m_fxSystem)
                gaProjectileInfo[i].m_fxSystem->Play();
        }
    }

    CPhysical *physical = ms_apProjectile[i];
    physical->m_pNOCollisionVehicle = pEntProjOwner;
    physical->SetUsesCollisionRecords(true);

    if (pEntProjOwner &&
        (pEntProjOwner->GetType() == ENTITY_TYPE_VEHICLE || pEntProjOwner->GetType() == ENTITY_TYPE_PED ||
         pEntProjOwner->GetType() == ENTITY_TYPE_OBJECT))
    {
        if (!((CPhysical *)pEntProjOwner)->m_pNOCollisionVehicle)
            ((CPhysical *)pEntProjOwner)->m_pNOCollisionVehicle = pEntProjOwner;
    }

    if (ProjType == WEAPONTYPE_ROCKET_HS)
    {
        Int32 Blip = CRadar::SetEntityBlip(BLIPTYPE_OBJECT, CPools::GetObjectPool().GetIndex(ms_apProjectile[i]),
                                           0xff0000ff, BLIPDISPLAY_BLIPONLY, "CODEPRJ");
        CRadar::ChangeBlipScale(Blip, 1);
        if (pEntProjOwner == FindPlayerPed(-1) || pEntProjOwner == FindPlayerVehicle(-1, false))
            CRadar::ChangeBlipColour(Blip, 0xffffffff);
        else
            CRadar::ChangeBlipColour(Blip, 0xff0000ff);
    }

    AudioEngine.ReportWeaponEvent(148, ProjType, ms_apProjectile[i]);

    return true;
}

void CProjectileInfo::RemoveDetonatorProjectiles()
{
    int32 i;

    for (i = 0; i < 32; i++)
    {
        if (gaProjectileInfo[i].m_bProjectileActive)
        {
            CProjectile *pProj = ms_apProjectile[i];
            CProjectileInfo *pProjInfo = &gaProjectileInfo[i];

            if (pProjInfo->m_eProjectileType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
            {
                CExplosion::AddExplosion(NULL, pProjInfo->m_pEntProjectileOwner, EXP_TYPE_GRENADE, pProj->GetPosition(),
                                         0, true, -1.0f, false);

                pProjInfo->m_bProjectileActive = false;
                pProjInfo->RemoveFXSystem(false);

                pProj->m_nFlags.bRemoveFromWorld = true;
            }
        }
    }
}

void CProjectileInfo::RemoveProjectile(CProjectileInfo *pProjInfo, CProjectile *pProj)
{
    switch (pProjInfo->m_eProjectileType)
    {
    case WEAPONTYPE_GRENADE:
        CExplosion::AddExplosion(NULL, pProjInfo->m_pEntProjectileOwner, EXP_TYPE_GRENADE, pProj->GetPosition(), 0,
                                 true, -1.0f, false);
        break;
    case WEAPONTYPE_MOLOTOV:
        CExplosion::AddExplosion(NULL, pProjInfo->m_pEntProjectileOwner, EXP_TYPE_MOLOTOV, pProj->GetPosition(), 0,
                                 true, -1.0f, false);
        if (pProj)
            AudioEngine.ReportObjectDestruction(pProj);
        break;
    case WEAPONTYPE_ROCKET:
        if (pProjInfo->m_pEntProjectileOwner && pProjInfo->m_pEntProjectileOwner->GetType() == ENTITY_TYPE_VEHICLE)
            CExplosion::AddExplosion(NULL, ((CVehicle *)pProjInfo->m_pEntProjectileOwner)->pDriver, EXP_TYPE_ROCKET,
                                     pProj->GetPosition(), 0, true, -1.0f, false);
        else
            CExplosion::AddExplosion(NULL, pProjInfo->m_pEntProjectileOwner, EXP_TYPE_ROCKET, pProj->GetPosition(), 0,
                                     true, -1.0f, false);
        break;
    case WEAPONTYPE_ROCKET_HS:
        if (pProjInfo->m_pEntProjectileOwner == FindPlayerPed(-1))
            CExplosion::AddExplosion(NULL, pProjInfo->m_pEntProjectileOwner, EXP_TYPE_ROCKET, pProj->GetPosition(), 0,
                                     true, -1.0f, false);
        else
            CExplosion::AddExplosion(NULL, pProjInfo->m_pEntProjectileOwner, EXP_TYPE_ROCKET_WEAK, pProj->GetPosition(),
                                     0, true, -1.0f, false);
        break;
    case WEAPONTYPE_FREEFALL_BOMB:
        CExplosion::AddExplosion(NULL, pProjInfo->m_pEntProjectileOwner, EXP_TYPE_GRENADE, pProj->GetPosition(), 0,
                                 true, -1.0f, false);
        break;
    default:
        break;
    }

    pProjInfo->m_bProjectileActive = false;
    pProjInfo->RemoveFXSystem(false);

    CRadar::ClearBlipForEntity(BLIPTYPE_OBJECT, CPools::GetObjectPool().GetIndex(pProj));

    CWorld::Remove(pProj);

    delete pProj;
}

void CProjectileInfo::RemoveNotAdd(CEntity *pProjOwner, eWeaponType ProjType, CVector vecPosn)
{
    if (ProjType == WEAPONTYPE_GRENADE || ProjType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
        CExplosion::AddExplosion(NULL, pProjOwner, EXP_TYPE_GRENADE, vecPosn, 0, true, -1.0f, false);
    else if (ProjType == WEAPONTYPE_MOLOTOV)
        CExplosion::AddExplosion(NULL, pProjOwner, EXP_TYPE_MOLOTOV, vecPosn, 0, true, -1.0f, false);
    else if (ProjType == WEAPONTYPE_ROCKET || ProjType == WEAPONTYPE_ROCKET_HS)
        CExplosion::AddExplosion(NULL, pProjOwner, EXP_TYPE_ROCKET, vecPosn, 0, true, -1.0f, false);
}

void CProjectileInfo::Update()
{
    float A;
    float D;

    for (int32 i = 0; i < 32; i++)
    {
        CProjectile *pProj = ms_apProjectile[i];
        CProjectileInfo *pProjInfo = &gaProjectileInfo[i];

        if (!pProjInfo->m_bProjectileActive)
            continue;

        if (pProj->m_nPhysicalFlags.bIsInWater)
            gaProjectileInfo[i].RemoveFXSystem(false);

        if (pProjInfo->m_pEntProjectileOwner && pProjInfo->m_pEntProjectileOwner->GetType() == ENTITY_TYPE_PED &&
            !((CPed *)pProjInfo->m_pEntProjectileOwner)->IsPointerValid())
            pProjInfo->m_pEntProjectileOwner = NULL;

        if ((pProjInfo->m_eProjectileType == WEAPONTYPE_GRENADE || pProjInfo->m_eProjectileType == WEAPONTYPE_TEARGAS ||
             pProjInfo->m_eProjectileType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE) &&
            pProj->m_fElasticity > 0.1f && CMaths::Abs(pProj->m_vecMoveSpeed.x) < 0.05f &&
            CMaths::Abs(pProj->m_vecMoveSpeed.y) < 0.05f && CMaths::Abs(pProj->m_vecMoveSpeed.z) < 0.05f)
            pProj->m_fElasticity = 0.03f;

        {
            CVector vecTestPos;

            if (pProjInfo->m_eProjectileType == WEAPONTYPE_TEARGAS)
            {
                float fx, fy, fz;

                if (CTimer::GetTimeInMilliseconds() > pProjInfo->m_fTimeExpires - 17500)
                {
                    if (CGeneral::GetRandomNumberInRange(0, 100) < 10)
                        CWorld::SetPedsChoking(pProj->GetPosition().x, pProj->GetPosition().y, pProj->GetPosition().z,
                                               6.0f, pProjInfo->m_pEntProjectileOwner);
                }
            }

            if (pProjInfo->m_eProjectileType == WEAPONTYPE_ROCKET ||
                pProjInfo->m_eProjectileType == WEAPONTYPE_ROCKET_HS)
            {
                FxPrtMult_c fxMults(0.3f, 0.3f, 0.3f, 0.3f, 0.5f, 1.0f, 0.08f);
                CVector moveVec = pProj->m_vecMoveSpeed * CTimer::GetTimeStep();
                float rocketSpeed = moveVec.Magnitude();
                int32 numParticles = rocketSpeed;
                if (numParticles < 1)
                    numParticles = 1;

                for (int32 i = 0; i < numParticles; i++)
                {
                    fxMults.m_red = fxMults.m_green = fxMults.m_blue = CGeneral::GetRandomNumberInRange(0.25f, 0.5f);
                    fxMults.m_size = CGeneral::GetRandomNumberInRange(0.08f, 0.12f);

                    CVector pos = pProj->GetPosition() - moveVec * (1.0f - (float)i / numParticles);

                    CVector vecRand;
                    vecRand.x = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
                    vecRand.y = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
                    vecRand.z = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
                    vecRand.Normalise();
                    CVector projVel = pProj->m_vecMoveSpeed;
                    projVel.Normalise();

                    CVector vel;
                    vel = CrossProduct(projVel, vecRand);
                    vel *= 1.5f;

                    g_fx.m_fxSysSmokeHuge->AddParticle(&pos, &vel, 0.0f, &fxMults, -1.0f, 1.2f, 0.6f, 0);
                }
            }

            if (CTimer::GetTimeInMilliseconds() > pProjInfo->m_fTimeExpires && pProjInfo->m_fTimeExpires)
            {
                if (pProjInfo->m_eProjectileType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
                {
                    if (pProjInfo->m_pEntProjectileOwner->GetIsTypePed() &&
                        ((CPed *)pProjInfo->m_pEntProjectileOwner)->IsPlayer() == true)
                    {
                        CPed *pDetonatorPed = (CPed *)pProjInfo->m_pEntProjectileOwner;

                        if (pDetonatorPed->m_WeaponSlots[pDetonatorPed->GetWeaponSlot(WEAPONTYPE_DETONATOR)]
                                    .m_eWeaponType != WEAPONTYPE_DETONATOR ||
                            pDetonatorPed->m_WeaponSlots[pDetonatorPed->GetWeaponSlot(WEAPONTYPE_DETONATOR)]
                                    .m_nAmmoTotal == 0)
                            pProjInfo->m_fTimeExpires = 0;
                    }
                }
                else
                    RemoveProjectile(pProjInfo, pProj);
            }
            else
            {
                switch (pProjInfo->m_eProjectileType)
                {
                case WEAPONTYPE_ROCKET:
                {
                    pProj->m_vecMoveSpeed += pProj->GetMatrix().GetForward() * (CTimer::GetTimeStep() * 0.008f);

                    float Speed = pProj->m_vecMoveSpeed.Magnitude();
                    if (Speed > 9.9f)
                        pProj->m_vecMoveSpeed *= 9.9f / Speed;

                    bool bCollided;
                    if (!pProj->m_nPhysicalFlags.bCollidedThisFrame)
                    {
                        CWorld::pIgnoreEntity = pProjInfo->m_pEntProjectileOwner;
                        pProj->SetUsesCollision(false);

                        bCollided = !CWorld::GetIsLineOfSightClear(pProjInfo->OldCoors, pProj->GetPosition(), true,
                                                                   true, true, true, false, false, false);

                        CWorld::pIgnoreEntity = NULL;
                        pProj->SetUsesCollision(true);
                        pProj->m_pNOCollisionVehicle = pProjInfo->m_pEntProjectileOwner;
                    }
                    else
                        bCollided = true;

                    if (bCollided)
                    {
                        if (!pProj->m_nNoOfCollisionRecords || !pProj->m_aCollisionRecordPtrs[0] ||
                            (pProj->m_aCollisionRecordPtrs[0] != pProjInfo->m_pEntProjectileOwner &&
                             pProj->m_aCollisionRecordPtrs[0]->GetModelIndex() != 345))
                            RemoveProjectile(pProjInfo, pProj);
                    }
                    break;
                }
                case WEAPONTYPE_FLARE:
                {
                    pProj->SetUsesCollision(false);
                    CWorld::pIgnoreEntity = pProjInfo->m_pEntProjectileOwner;

                    bool bCollided = !CWorld::GetIsLineOfSightClear(pProjInfo->OldCoors, pProj->GetPosition(), true,
                                                                    true, true, true, false, false, false);

                    pProj->SetUsesCollision(true);
                    CWorld::pIgnoreEntity = NULL;

                    if (bCollided)
                    {
                        pProj->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
                        pProj->SetPosition(pProjInfo->OldCoors);
                    }
                    break;
                }
                case WEAPONTYPE_MOLOTOV:
                case WEAPONTYPE_FREEFALL_BOMB:
                {
                    CVector Temp = pProj->GetPosition();

                    CWorld::pIgnoreEntity = pProjInfo->m_pEntProjectileOwner;
                    pProj->SetUsesCollision(false);

                    if (!pProjInfo->m_pEntProjectileOwner ||
                        (pProjInfo->OldCoors - pProjInfo->m_pEntProjectileOwner->GetPosition()).MagnitudeSqr() >= 2.0f)
                    {
                        if (pProj->m_nPhysicalFlags.bCollidedThisFrame ||
                            !CWorld::GetIsLineOfSightClear(pProjInfo->OldCoors, Temp, true, true, true, true, false,
                                                           false, false))
                            RemoveProjectile(pProjInfo, pProj);
                    }

                    CWorld::pIgnoreEntity = NULL;
                    pProj->SetUsesCollision(true);
                    break;
                }
                case WEAPONTYPE_ROCKET_HS:
                {
                    if (pProjInfo->m_pTargetEntity)
                    {
                        if (pProjInfo->m_pTargetEntity == FindPlayerVehicle(-1, false))
                            AudioEngine.ReportFrontendAudioEvent(101, 0.0f, 1.0f);

                        CVector vAimingVector = pProj->GetMatrix().GetForward();
                        CVector vOrigin = pProj->GetPosition();
                        vOrigin += vAimingVector * 1.0f;

                        float fTargetValue = CWeapon::EvaluateTargetForHeatSeekingMissile(
                            pProjInfo->m_pTargetEntity, vOrigin, vAimingVector, 1.2f, true, NULL);
                        float fBestFlareValue = 0.0f;
                        CEntity *pBestFlare = NULL;

                        for (int32 f = 0; f < 32; f++)
                        {
                            CProjectile *pFlare = ms_apProjectile[f];
                            CProjectileInfo *pFlareInfo = &gaProjectileInfo[f];

                            if (pFlareInfo->m_eProjectileType == WEAPONTYPE_FLARE && pFlareInfo->m_bProjectileActive)
                            {
                                float fFlareValue = CWeapon::EvaluateTargetForHeatSeekingMissile(
                                    pFlare, vOrigin, vAimingVector, 1.2f, true, NULL);
                                if (fFlareValue >= fBestFlareValue)
                                {
                                    fBestFlareValue = fFlareValue;
                                    pBestFlare = pFlare;
                                }
                            }
                        }

                        CEntity *pMissileTarget;
                        if (pBestFlare && fBestFlareValue > fTargetValue)
                            pMissileTarget = pBestFlare;
                        else
                            pMissileTarget = pProjInfo->m_pTargetEntity;

                        bool bSuperMissiles = false;
                        if (pMissileTarget->GetIsTypeVehicle())
                        {
                            CVehicle *pVeh = (CVehicle *)pMissileTarget;

                            if (pVeh == FindPlayerVehicle(-1, false))
                            {
                                float Dist = (pProj->GetPosition() - pVeh->GetPosition()).Magnitude();
                                if (Dist < 42.0f)
                                    pVeh->m_bFireAutoFlare = true;
                            }

                            if (pProjInfo->m_pEntProjectileOwner == FindPlayerPed(-1) ||
                                pProjInfo->m_pEntProjectileOwner == FindPlayerVehicle(-1, false))
                                bSuperMissiles = pVeh->GetVehicleType() == VEHICLE_TYPE_PLANE;
                        }

                        CVector OurPosInFuture;
                        if (bSuperMissiles)
                            OurPosInFuture = pProj->GetPosition();
                        else
                            OurPosInFuture = pProj->GetPosition() + 100.0f * pProj->m_vecMoveSpeed;

                        float Dist = (pProj->GetPosition() - pMissileTarget->GetPosition()).Magnitude();
                        float PredictTarget;
                        if (bSuperMissiles)
                            PredictTarget = CMaths::Min(Dist, 1.5f);
                        else
                            PredictTarget = CMaths::Min(Dist, 50.0f);

                        CVector PredictedTargetPos = pMissileTarget->GetPosition() +
                                                     PredictTarget * ((CPhysical *)pMissileTarget)->m_vecMoveSpeed;
                        CVector Forward = PredictedTargetPos - OurPosInFuture;

                        CVector VisualForward = pProj->m_vecMoveSpeed;
                        VisualForward.Normalise();
                        float DotPr = DotProduct(VisualForward, Forward);
                        if (DotPr < 0.0f)
                            Forward -= VisualForward * DotPr;
                        Forward.Normalise();

                        float Accel;
                        float Friction;
                        if (pProjInfo->m_pEntProjectileOwner == FindPlayerPed(-1) ||
                            pProjInfo->m_pEntProjectileOwner == FindPlayerVehicle(-1, false))
                            Accel = 0.0117f;
                        else
                            Accel = 0.009f;

                        if (bSuperMissiles)
                        {
                            Friction = CMaths::Pow(0.95f, CTimer::GetTimeStep());
                            Accel = 0.15f;
                        }
                        else
                        {
                            if (((CPhysical *)pMissileTarget)->m_vecMoveSpeed.Magnitude() > 0.8f)
                                Accel *= 1.2f;
                            Friction = 1.0f;
                        }

                        pProj->m_vecMoveSpeed *= Friction;
                        pProj->m_vecMoveSpeed += Forward * (Accel * CTimer::GetTimeStep());

                        float Speed = pProj->m_vecMoveSpeed.Magnitude();
                        if (Speed > 9.9f)
                            pProj->m_vecMoveSpeed *= 9.9f / Speed;

                        pProj->GetMatrix().xy = VisualForward.x;
                        pProj->GetMatrix().yy = VisualForward.y;
                        pProj->GetMatrix().zy = VisualForward.z;
                    }

                    bool bCollided;
                    if (!pProj->m_nPhysicalFlags.bCollidedThisFrame)
                    {
                        CWorld::pIgnoreEntity = pProjInfo->m_pEntProjectileOwner;
                        pProj->SetUsesCollision(false);

                        bCollided = !CWorld::GetIsLineOfSightClear(pProjInfo->OldCoors, pProj->GetPosition(), true,
                                                                   true, true, true, false, false, false);

                        CWorld::pIgnoreEntity = NULL;
                        pProj->SetUsesCollision(true);
                        pProj->m_pNOCollisionVehicle = pProjInfo->m_pEntProjectileOwner;
                    }
                    else
                        bCollided = true;

                    if (bCollided)
                    {
                        if (!pProj->m_nNoOfCollisionRecords || !pProj->m_aCollisionRecordPtrs[0] ||
                            (pProj->m_aCollisionRecordPtrs[0] != pProjInfo->m_pEntProjectileOwner &&
                             pProj->m_aCollisionRecordPtrs[0]->GetModelIndex() != 345))
                            RemoveProjectile(pProjInfo, pProj);
                    }
                    break;
                }
                case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
                    if (pProj->GetDamageImpulseMagnitude() > 0.0f && pProj->GetDamageEntity() &&
                        !pProj->m_pAttachToEntity)
                    {
                        pProj->AttachEntityToEntity(pProj->GetDamageEntity(), NULL, NULL);
                        pProj->SetUsesCollision(false);
                    }
                    break;
                default:
                    break;
                }
            }
        }

        pProjInfo->OldCoors = pProj->GetPosition();
    }
}

bool CProjectileInfo::IsProjectileInRange(float MinX, float MaxX, float MinY, float MaxY, float MinZ, float MaxZ,
                                          bool bRemoveThem)
{
    bool bReturnVal = false;

    for (int32 i = 0; i < 32; i++)
    {
        CProjectile *pProj = ms_apProjectile[i];
        CProjectileInfo *pProjInfo = &gaProjectileInfo[i];

        if (pProjInfo->m_bProjectileActive)
        {
            if (pProjInfo->m_eProjectileType >= WEAPONTYPE_GRENADE &&
                pProjInfo->m_eProjectileType <= WEAPONTYPE_ROCKET_HS)
            {
                if (pProj->GetPosition().x >= MinX && pProj->GetPosition().x <= MaxX &&
                    pProj->GetPosition().y >= MinY && pProj->GetPosition().y <= MaxY &&
                    pProj->GetPosition().z >= MinZ && pProj->GetPosition().z <= MaxZ)
                {
                    bReturnVal = true;

                    if (bRemoveThem)
                    {
                        pProjInfo->m_bProjectileActive = false;
                        pProjInfo->RemoveFXSystem(false);

                        CRadar::ClearBlipForEntity(BLIPTYPE_OBJECT, CPools::GetObjectPool().GetIndex(pProj));

                        CWorld::Remove(pProj);

                        delete pProj;
                    }
                }
            }
        }
    }

    return bReturnVal;
}

void CProjectileInfo::RemoveAllProjectiles()
{
    int32 i;

    for (i = 0; i < 32; i++)
    {
        CProjectile *pProj = ms_apProjectile[i];
        CProjectileInfo *pProjInfo = &gaProjectileInfo[i];

        if (pProjInfo->m_bProjectileActive)
        {
            pProjInfo->m_bProjectileActive = false;
            pProjInfo->RemoveFXSystem(true);

            CRadar::ClearBlipForEntity(BLIPTYPE_OBJECT, CPools::GetObjectPool().GetIndex(pProj));

            CWorld::Remove(pProj);

            delete pProj;
        }
    }
}

bool CProjectileInfo::RemoveIfThisIsAProjectile(CObject *pObject)
{
    for (Int32 C = 0; C < 32; C++)
    {
        if (ms_apProjectile[C] == pObject && gaProjectileInfo[C].m_bProjectileActive)
        {
            gaProjectileInfo[C].m_bProjectileActive = false;
            gaProjectileInfo[C].RemoveFXSystem(false);

            CRadar::ClearBlipForEntity(BLIPTYPE_OBJECT, CPools::GetObjectPool().GetIndex(ms_apProjectile[C]));

            CWorld::Remove(ms_apProjectile[C]);
            delete ms_apProjectile[C];
            ms_apProjectile[C] = NULL;

            return true;
        }
    }

    return false;
}
