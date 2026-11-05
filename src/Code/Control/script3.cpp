#include "script.h"
#include "darkel.h"
#include "garages.h"
#include "pathfind.h"
#include "pickups.h"
#include "restart.h"
#include "../Core/ModelIndices.h"
#include "../Core/Stats.h"
#include "../Core/SurfaceTable.h"
#include "../Core/Timer.h"
#include "../Core/zones.h"
#include "../Core/Fire.h"
#include "../Peds/PedGroup.h"
#include "../Peds/population.h"
#include "../Vehicles/WaterLevel.h"
#include "../Weapons/ProjectileInfo.h"
#include "../Weapons/Weapon.h"
#include "carctrl.h"
#include "../Animation/AnimManager.h"
#include "../Animation/CutsceneMgr.h"
#include "../Core/Camera.h"
#include "../Core/Clock.h"
#include "../Core/General.h"
#include "../Core/Pad.h"
#include "../Core/Pools.h"
#include "../Core/World.h"
#include "../Core/Wanted.h"
#include "../Core/player.h"
#include "../Event/Events.h"
#include "../FrontEnd/Radar.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Objects/Object.h"
#include "../Maths/Maths.h"
#include "../Peds/Gangs.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/copped.h"
#include "../Objects/CutsceneObject.h"
#include "../Renderer/Coronas.h"
#include "../Renderer/Streaming.h"
#include "../Task/TaskBasic.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/explosion.h"
#include <string.h>

// HEADER-TEMP: declared in MobileMenuImpl.cpp (MobileMenuImpl.cpp.h in the DWARF)
void Menu_ShowNag();
// END HEADER-TEMP

Int8 CRunningScript::ProcessCommands500To599(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CVehicle *pVehicle;
    CPlayerInfo *pPlayer;
    CPed *pPed;
    CObject *pObj;
    Int32 PlayerSlot;
    GxtChar *pString;
    Char TextLabel[10];
    Char ModelFilename[15];
    CVector vCarUp;
    Int32 ActualIndex, PickupIndex;
    Int16 GarageIndex;
    Char GarageName[10];
    float NumberToSquareRoot, FloatResult;
    float NewX, NewY, NewZ;
    float MinX, MinY, MinZ;
    float MaxX, MaxY, MaxZ;
    float temp_float;
    float RandomFloat;
    Int32 RandomInt;
    UInt8 CharLoop;
    UInt16 loop;
    Int32 ModelIndex, ArrayIndex;
    Bool8 bFound;
    UInt32 UniqueID;

    switch (CurrCommand)
    {
    case 500:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        vCarUp = pVehicle->GetMatrix().GetUp();
        if (vCarUp.z <= 0.3f)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 501:
        CollectParameters(1);
        ScriptParams[0] = CPools::GetPedPool().GetIndex(CWorld::Players[ScriptParams[0]].pPed);
        StoreParameters(1);
        return 0;
    case 502:
        CRestart::CancelOverrideRestart();
        return 0;
    case 503:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        if (ScriptParams[1])
        {
            pPlayer->pPed->GetPlayerWanted()->m_PoliceBackOff = true;
            CWorld::StopAllLawEnforcersInTheirTracks();
        }
        else
        {
            pPlayer->pPed->GetPlayerWanted()->m_PoliceBackOff = false;
        }
        return 0;
    case 505:
        ReadTextLabelFromScript(TextLabel, 8);
        if (!strcasecmp(TextLabel, "DUMMY"))
            pString = NULL;
        else
            pString = TheText.Get(TextLabel);
        CollectParameters(8);
        CDarkel::StartFrenzy((eWeaponType)ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], pString,
                             ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7] != 0, false);
        return 0;
    case 506:
        ScriptParams[0] = CDarkel::ReadStatus();
        StoreParameters(1);
        return 0;
    case 507:
        CollectParameters(1);
        NumberToSquareRoot = *(float *)&ScriptParams[0];
        FloatResult = CMaths::Sqrt(NumberToSquareRoot);
        *(float *)&ScriptParams[0] = FloatResult;
        StoreParameters(1);
        return 0;
    case 514:
    case 515:
    case 516:
    case 517:
    case 518:
    case 519:
        LocateCharCarCommand(CurrCommand);
        return 0;
    case 520:
        CollectParameters(2);
        RandomFloat = CGeneral::GetRandomNumberInRange(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1]);
        *(float *)&ScriptParams[0] = RandomFloat;
        StoreParameters(1);
        return 0;
    case 521:
        CollectParameters(2);
        RandomInt = CGeneral::GetRandomNumberInRange(ScriptParams[0], ScriptParams[1]);
        ScriptParams[0] = RandomInt;
        StoreParameters(1);
        return 0;
    case 522:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle)
            pVehicle->SetCarDoorLocks((eCarLockState)ScriptParams[1]);
        return 0;
    case 523:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->BlowUpCar(NULL, false);
        return 0;
    case 524:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        CExplosion::AddExplosion(NULL, NULL, (eExplosionType)ScriptParams[3], CVector(NewX, NewY, NewZ), 0, true, -1.0f,
                                 false);
        return 0;
    case 525:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        vCarUp = pVehicle->GetMatrix().GetUp();
        if (vCarUp.z >= 0.0f)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 531:
        CollectParameters(5);
        ModelIndex = ScriptParams[0];
        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }
        NewX = *(float *)&ScriptParams[2];
        NewY = *(float *)&ScriptParams[3];
        NewZ = *(float *)&ScriptParams[4];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY) + 0.5f;
        PickupIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CPickups::GetActualPickupIndex(PickupIndex);
        ScriptParams[0] =
            CPickups::GenerateNewOne(CVector(NewX, NewY, NewZ), ModelIndex, ScriptParams[1], 0, 0, false, NULL);
        StoreParameters(1);
        return 0;
    case 532:
        CollectParameters(1);
        UpdateCompareFlag(CPickups::IsPickUpPickedUp(ScriptParams[0]));
        return 0;
    case 533:
        CollectParameters(1);
        CPickups::RemovePickUp(ScriptParams[0]);
        return 0;
    case 534:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            ((CAutomobile *)pVehicle)->SetTaxiLight(true);
        else
            ((CAutomobile *)pVehicle)->SetTaxiLight(false);
        return 0;
    case 535:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(2);
        CMessages::AddBigMessageQ(pString, ScriptParams[0], ScriptParams[1] - 1);
        return 0;
    case 539:
        ReadTextLabelFromScript(GarageName, 8);
        GarageIndex = CGarages::FindGarageIndex(GarageName);
        CollectParameters(1);
        if (GarageIndex >= 0)
        {
            if (ScriptParams[0] < 0)
            {
                CGarages::SetTargetCarForMissionGarage(GarageIndex, NULL);
            }
            else
            {
                pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
                CGarages::SetTargetCarForMissionGarage(GarageIndex, (CAutomobile *)pVehicle);
            }
        }
        return 0;
    case 540:
        return 0;
    case 545:
        CollectParameters(2);
        CPad::GetPad(ScriptParams[0])->bApplyBrakes = ScriptParams[1] != 0;
        return 0;
    case 547:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1] == 0)
        {
            CTask *pTask = new CTaskComplexDie(WEAPONTYPE_UNARMED, ANIM_STD_PED, ANIM_STD_KO_FRONT, 4.0f, 0.0f, false,
                                               false, 0, false);
            CEventScriptCommand Event(TASK_PRIORITY_PRIMARY, pTask, false);
            pPed->GetPedIntelligence()->AddEvent(Event, false);
        }
        else if (pPed->IsPlayer() == true)
        {
            PlayerSlot = CWorld::FindPlayerSlotWithPedPointer(pPed);
            pPed->m_nHealth = MIN(CWorld::Players[PlayerSlot].MaxHealth, ScriptParams[1]);
        }
        else
        {
            pPed->m_nHealth = ScriptParams[1];
            if (pPed->m_nMaxHealth == 100.0f)
                pPed->m_nMaxHealth = pPed->m_nHealth;
        }
        return 0;
    case 548:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->m_nHealth = ScriptParams[1];
        return 0;
    case 550:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pPed->m_nHealth;
        StoreParameters(1);
        return 0;
    case 551:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pVehicle->m_nHealth;
        StoreParameters(1);
        return 0;
    case 553:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->m_colour1 = ScriptParams[1];
        pVehicle->m_colour2 = ScriptParams[2];
        return 0;
    case 554:
        CollectParameters(6);
        MinX = *(float *)&ScriptParams[0];
        MinY = *(float *)&ScriptParams[1];
        MinZ = *(float *)&ScriptParams[2];
        MaxX = *(float *)&ScriptParams[3];
        MaxY = *(float *)&ScriptParams[4];
        MaxZ = *(float *)&ScriptParams[5];
        if (MinX > MaxX)
        {
            temp_float = MinX;
            MinX = MaxX;
            MaxX = temp_float;
        }
        if (MinY > MaxY)
        {
            temp_float = MinY;
            MinY = MaxY;
            MaxY = temp_float;
        }
        if (MinZ > MaxZ)
        {
            temp_float = MinZ;
            MinZ = MaxZ;
            MaxZ = temp_float;
        }
        ThePaths.SwitchPedRoadsOffInArea(MinX, MaxX, MinY, MaxY, MinZ, MaxZ, false, false);
        return 0;
    case 555:
        CollectParameters(6);
        MinX = *(float *)&ScriptParams[0];
        MinY = *(float *)&ScriptParams[1];
        MinZ = *(float *)&ScriptParams[2];
        MaxX = *(float *)&ScriptParams[3];
        MaxY = *(float *)&ScriptParams[4];
        MaxZ = *(float *)&ScriptParams[5];
        if (MinX > MaxX)
        {
            temp_float = MinX;
            MinX = MaxX;
            MaxX = temp_float;
        }
        if (MinY > MaxY)
        {
            temp_float = MinY;
            MinY = MaxY;
            MaxY = temp_float;
        }
        if (MinZ > MaxZ)
        {
            temp_float = MinZ;
            MinZ = MaxZ;
            MaxZ = temp_float;
        }
        ThePaths.SwitchPedRoadsOffInArea(MinX, MaxX, MinY, MaxY, MinZ, MaxZ, true, false);
        return 0;
    case 561:
        return 0;
    case 565:
        CollectParameters(3);
        return 0;
    case 566:
        CollectParameters(2);
        return 0;
    case 567:
        CollectParameters(4);
        CGangs::SetGangWeapons(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
        return 0;
    case 571:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
            LatestCmpFlagResult = false;
        else
            LatestCmpFlagResult = pPed->GetHasCollidedWith(pObj);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 572:
        CollectParameters(1);
        ScriptParams[0]--;
        ReadTextLabelFromScript(ModelFilename, 8);
        for (CharLoop = 0; CharLoop < 8; CharLoop++)
        {
            if (ModelFilename[CharLoop] >= 'A' && ModelFilename[CharLoop] <= 'Z')
                ModelFilename[CharLoop] += 'a' - 'A';
        }
        CStreaming::RequestSpecialChar(ScriptParams[0], ModelFilename, 12);
        CTheScripts::ScriptResourceManager.AddToResourceManager(ScriptParams[0] + 290, 2, this);
        return 0;
    case 573:
        CollectParameters(1);
        ScriptParams[0]--;
        UpdateCompareFlag(CStreaming::HasSpecialCharLoaded(ScriptParams[0]));
        return 0;
    case 577:
        CollectParameters(1);
        UpdateCompareFlag(CWorld::Players[ScriptParams[0]].IsPlayerInRemoteMode());
        return 0;
    case 578:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->BombOnBoard = ScriptParams[1];
        pVehicle->pBombOwner = FindPlayerPed(-1);
        return 0;
    case 580:
        CollectParameters(3);
        CCutsceneMgr::SetCutsceneOffset(
            CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]));
        return 0;
    case 581:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ReadTextLabelFromScript(ModelFilename, 16);
        loop = 0;
        bFound = false;
        while (loop < CAnimManager::GetNumAnimAssocDefinitions() && !bFound)
        {
            if (!strcasecmp(ModelFilename, CAnimManager::GetAnimGroupName((AssocGroupId)loop)))
                bFound = true;
            else
                loop++;
        }
        pPed->m_motionAnimGroup = (AssocGroupId)loop;
        return 0;
    case 583:
        CollectParameters(1);
        ModelIndex = ScriptParams[0];
        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }
        CStreaming::RequestModel(ModelIndex, 12);
        CTheScripts::ScriptResourceManager.AddToResourceManager(ModelIndex, 2, this);
        return 0;
    case 584:
        CollectParameters(1);
        ModelIndex = ScriptParams[0];
        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }
        UpdateCompareFlag(CStreaming::HasModelLoaded(ModelIndex));
        return 0;
    case 585:
        CollectParameters(1);
        ModelIndex = ScriptParams[0];
        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }
        if (CTheScripts::ScriptResourceManager.RemoveFromResourceManager(ModelIndex, 2, this))
            CStreaming::SetMissionDoesntRequireModel(ModelIndex);
        return 0;
    case 591:
        CollectParameters(9);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        UniqueID = (UInt32)((NewY + 3000.0f) * 12001.0f);
        UniqueID += NewX + 3000.0f;
        UniqueID += (u_native)this + (u_native)PCPointer;
        CCoronas::RegisterCorona(UniqueID, NULL, ScriptParams[6], ScriptParams[7], ScriptParams[8], 255,
                                 CVector(NewX, NewY, NewZ), *(float *)&ScriptParams[3], 450.0f, ScriptParams[4],
                                 ScriptParams[5], 1, 0, 0, 0.0f, false, 1.5f, false, 15.0f, false, false);
        return 0;
    case 592:
        return 0;
    case 595:
        CClock::StoreClock();
        return 0;
    case 596:
        CClock::RestoreClock();
        return 0;
    case 598:
        CollectParameters(1);
        UpdateCompareFlag(CWorld::Players[ScriptParams[0]].PlayerState == 0);
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands600To699(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CVehicle *pVehicle;
    CPed *pPed;
    Int32 GarageIndex;
    float NewX, NewY, NewZ;
    Int32 BlipIndex, ActualIndex;
    Int16 TotalKills;
    Char GarageName[10];
    Int32 ArrayIndex;

    switch (CurrCommand)
    {
    case 659:
        ScriptParams[0] = 0;
        StoreParameters(1);
        return 0;
    case 660:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            ((CAutomobile *)pVehicle)->m_nAutomobileFlags.bShouldNotChangeColour = false;
        else
            ((CAutomobile *)pVehicle)->m_nAutomobileFlags.bShouldNotChangeColour = true;
        return 0;
    case 662:
        CollectParameters(1);
        ScriptParams[0]--;
        if (CTheScripts::ScriptResourceManager.RemoveFromResourceManager(ScriptParams[0] + 290, 2, this))
            CStreaming::SetMissionDoesntRequireSpecialChar(ScriptParams[0]);
        return 0;
    case 663:
        CollectParameters(1);
        CDarkel::ResetModelsKilledByPlayer(ScriptParams[0]);
        return 0;
    case 664:
        CollectParameters(2);
        TotalKills = CDarkel::QueryModelsKilledByPlayer(ScriptParams[1], ScriptParams[0]);
        ScriptParams[0] = TotalKills;
        StoreParameters(1);
        return 0;
    case 665:
        ReadTextLabelFromScript(GarageName, 8);
        GarageIndex = CGarages::FindGarageIndex(GarageName);
        if (GarageIndex >= 0)
            CGarages::ActivateGarage(GarageIndex);
        return 0;
    case 667:
    {
        CollectParameters(4);
        Int32 ModelIndex = ScriptParams[0];
        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }
        CBaseModelInfo *pModel = CModelInfo::GetModelInfo(ModelIndex);
        pModel->SetAlpha(255);
        CObject *pObject = CObject::Create(ModelIndex, false);
        if (bIsThisAStreamedScript || ScriptBrainType != -1)
            pObject->ObjectCreatedBy = MISSION_BRAIN_OBJECT;
        else
            pObject->ObjectCreatedBy = MISSION_OBJECT;
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        pObject->SetPosition(NewX, NewY, NewZ);
        pObject->SetOrientation(0.0f, 0.0f, 0.0f);
        pObject->UpdateRwMatrix();
        pObject->UpdateRwFrame();
        if (pModel->AsLodAtomicModelInfoPtr())
            pObject->SetupBigBuilding();
        CTheScripts::ClearSpaceForMissionEntity(CVector(NewX, NewY, NewZ), pObject);
        CWorld::Add(pObject);
        ScriptParams[0] = CPools::GetObjectPool().GetIndex(pObject);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 3);
        return 0;
    }
    case 672:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (CTheScripts::IsPedStopped(pPed))
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 675:
        CollectParameters(1);
        if (ScriptParams[0])
            TheCamera.SetWideScreenOn();
        else
            TheCamera.SetWideScreenOff();
        return 0;
    case 676:
    case 677:
        return 0;
    case 679:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        BlipIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CRadar::GetActualBlipArrayIndex(BlipIndex);
        BlipIndex = CRadar::SetCoordBlip(BLIPTYPE_CONTACT, CVector(NewX, NewY, NewZ), 2, BLIPDISPLAY_BOTH, ScriptName);
        CRadar::SetBlipSprite(BlipIndex, ScriptParams[3]);
        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    case 680:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        BlipIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CRadar::GetActualBlipArrayIndex(BlipIndex);
        BlipIndex = CRadar::SetCoordBlip(BLIPTYPE_COORDS, CVector(NewX, NewY, NewZ), 5, BLIPDISPLAY_BOTH, ScriptName);
        CRadar::SetBlipSprite(BlipIndex, ScriptParams[3]);
        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    case 681:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPhysicalFlags.bOnlyDamagedByPlayer = true;
        else
            pPed->m_nPhysicalFlags.bOnlyDamagedByPlayer = false;
        return 0;
    case 682:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nPhysicalFlags.bOnlyDamagedByPlayer = true;
        else
            pVehicle->m_nPhysicalFlags.bOnlyDamagedByPlayer = false;
        return 0;
    case 683:
        CollectParameters(6);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPhysicalFlags.bNotDamagedByBullets = true;
        else
            pPed->m_nPhysicalFlags.bNotDamagedByBullets = false;
        if (ScriptParams[2])
            pPed->m_nPhysicalFlags.bNotDamagedByFlames = true;
        else
            pPed->m_nPhysicalFlags.bNotDamagedByFlames = false;
        if (ScriptParams[3])
            pPed->m_nPhysicalFlags.bIgnoresExplosions = true;
        else
            pPed->m_nPhysicalFlags.bIgnoresExplosions = false;
        if (ScriptParams[4])
            pPed->m_nPhysicalFlags.bNotDamagedByCollisions = true;
        else
            pPed->m_nPhysicalFlags.bNotDamagedByCollisions = false;
        if (ScriptParams[5])
            pPed->m_nPhysicalFlags.bNotDamagedByMelee = true;
        else
            pPed->m_nPhysicalFlags.bNotDamagedByMelee = false;
        return 0;
    case 684:
        CollectParameters(6);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nPhysicalFlags.bNotDamagedByBullets = true;
        else
            pVehicle->m_nPhysicalFlags.bNotDamagedByBullets = false;
        if (ScriptParams[2])
            pVehicle->m_nPhysicalFlags.bNotDamagedByFlames = true;
        else
            pVehicle->m_nPhysicalFlags.bNotDamagedByFlames = false;
        if (ScriptParams[3])
            pVehicle->m_nPhysicalFlags.bIgnoresExplosions = true;
        else
            pVehicle->m_nPhysicalFlags.bIgnoresExplosions = false;
        if (ScriptParams[4])
            pVehicle->m_nPhysicalFlags.bNotDamagedByCollisions = true;
        else
            pVehicle->m_nPhysicalFlags.bNotDamagedByCollisions = false;
        if (ScriptParams[5])
            pVehicle->m_nPhysicalFlags.bNotDamagedByMelee = true;
        else
            pVehicle->m_nPhysicalFlags.bNotDamagedByMelee = false;
        return 0;
    case 697:
        ReadTextLabelFromScript(GarageName, 8);
        GarageIndex = CGarages::FindGarageIndex(GarageName);
        if (GarageIndex >= 0)
            CGarages::DeActivateGarage(GarageIndex);
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands700To799(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CVehicle *pVehicle;
    CPed *pPed;
    CObject *pObj;
    float NewX, NewY, NewZ;
    float MinX, MinY, MinZ;
    float MaxX, MaxY, MaxZ;
    float temp_float;
    Int32 ActualIndex, PickupIndex;
    Int16 GarageIndex;
    Char GarageName[10];
    Char ZoneLabel[10];
    UInt64 FindZoneInt;
    GxtChar *pString;
    Char TextLabel[10];
    CVector TempCoors;
    CNodeAddress ResultNode;
    float GroundZ;
    bool FoundGround;
    float WaterHeight = 0.0f;
    Int32 PedPoolIndex, RandomPedIndex;
    float CarSpeed;
    Char FileName[15];
    Char MissionName[10];
    float XComp, YComp;
    float Length;
    float fResult;
    float PlayerZ, PedZ;

    switch (CurrCommand)
    {
    case 703:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = false;
        if (pVehicle)
        {
            if (pVehicle->m_nPhysicalFlags.bIsInWater)
                LatestCmpFlagResult = true;
            else if (pVehicle->GetModelIndex() == 539)
            {
                if (((CAutomobile *)pVehicle)->m_aWheelRatios[0] < 1.0f)
                {
                    if (g_surfaceInfos.IsShallowWater(
                            ((CAutomobile *)pVehicle)->m_aWheelColPoints[0].GetSurfaceTypeB()))
                        LatestCmpFlagResult = true;
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 704:
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        ResultNode =
            ThePaths.FindNodeClosestToCoors(CVector(NewX, NewY, NewZ), 1, 999999.9f, true, false, false, false, false);
        if (ResultNode.IsEmpty())
        {
            ScriptParams[0] = 0;
            ScriptParams[1] = 0;
            ScriptParams[2] = 0;
            LatestCmpFlagResult = false;
        }
        else
        {
            CVector Te = ThePaths.FindNodePointer(ResultNode)->GetCoors();
            *(float *)&ScriptParams[0] = Te.x;
            *(float *)&ScriptParams[1] = Te.y;
            *(float *)&ScriptParams[2] = Te.z;
            LatestCmpFlagResult = true;
        }
        StoreParameters(3);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 705:
    {
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        ResultNode =
            ThePaths.FindNodeClosestToCoors(CVector(NewX, NewY, NewZ), 0, 999999.9f, false, true, false, false, false);
        bool bSuccess;
        CVector Temp = ThePaths.FindNodeCoorsForScript(ResultNode, &bSuccess);
        if (bSuccess)
        {
            ScriptParams[0] = *(Int32 *)&Temp.x;
            ScriptParams[1] = *(Int32 *)&Temp.y;
            ScriptParams[2] = *(Int32 *)&Temp.z;
            LatestCmpFlagResult = true;
        }
        else
        {
            ScriptParams[0] = 0;
            ScriptParams[1] = 0;
            ScriptParams[2] = 0;
            LatestCmpFlagResult = false;
        }
        StoreParameters(3);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    }
    case 706:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        NewZ += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
        if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, CVector(NewX, NewY, NewZ), false, false))
            pVehicle->AutoPilot.SetMission(13);
        else
            pVehicle->AutoPilot.SetMission(12);
        pVehicle->SetStatus(STATUS_PHYSICS);
        pVehicle->SetEngineOn(true);
        pVehicle->AutoPilot.CruiseSpeed = MAX(pVehicle->AutoPilot.CruiseSpeed, 1);
        pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
        return 0;
    case 714:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(TheCamera.IsSphereVisible(pVehicle->GetBoundCentre(), pVehicle->GetBoundRadius()));
        return 0;
    case 715:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(TheCamera.IsSphereVisible(pPed->GetBoundCentre(), pPed->GetBoundRadius()));
        return 0;
    case 716:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(TheCamera.IsSphereVisible(pObj->GetBoundCentre(), pObj->GetBoundRadius()));
        return 0;
    case 718:
        CollectParameters(3);
        GroundZ = CWorld::FindGroundZFor3DCoord(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1],
                                                *(float *)&ScriptParams[2], &FoundGround, NULL);
        *(float *)&ScriptParams[0] = GroundZ;
        StoreParameters(1);
        return 0;
    case 719:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        ScriptParams[0] =
            gFireManager.StartScriptFire(CVector(NewX, NewY, NewZ), NULL, 0.8f, true, ScriptParams[3], ScriptParams[4]);
        StoreParameters(1);
        return 0;
    case 720:
        CollectParameters(1);
        ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 5);
        LatestCmpFlagResult = false;
        if (ActualIndex >= 0 && ActualIndex < 60)
        {
            if (gFireManager.IsScriptFireExtinguished(ActualIndex))
                LatestCmpFlagResult = true;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 721:
        CollectParameters(1);
        ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 5);
        if (ActualIndex >= 0 && ActualIndex < 60)
            gFireManager.RemoveScriptFire(ActualIndex);
        return 0;
    case 723:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        if (NewZ <= -100.0f)
            CWaterLevel::GetWaterLevel(NewX, NewY, NewZ, &WaterHeight, true, NULL);
        NewZ = WaterHeight;
        pVehicle->AutoPilot.SetMission(14);
        pVehicle->AutoPilot.TargetCoors.x = NewX;
        pVehicle->AutoPilot.TargetCoors.y = NewY;
        pVehicle->AutoPilot.TargetCoors.z = NewZ;
        pVehicle->SetStatus(STATUS_PHYSICS);
        pVehicle->SetEngineOn(true);
        pVehicle->AutoPilot.CruiseSpeed = MAX(pVehicle->AutoPilot.CruiseSpeed, 1);
        pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
        return 0;
    case 724:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->AutoPilot.SetMission(0);
        pVehicle->SetStatus(STATUS_PHYSICS);
        pVehicle->m_nVehicleFlags.bEngineOn = false;
        pVehicle->AutoPilot.CruiseSpeed = 0;
        return 0;
    case 726:
        CollectParameters(6);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bFiringWeapon)
        {
            if (pPed->IsWithinArea(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3],
                                   *(float *)&ScriptParams[4]))
                LatestCmpFlagResult = true;
            else
                LatestCmpFlagResult = false;
        }
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        if (ScriptParams[5])
            CTheScripts::HighlightImportantArea((UInt32)(u_native)this + (u_native)PCPointer,
                                                *(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                                *(float *)&ScriptParams[3], *(float *)&ScriptParams[4], -100.0f);
        if (CTheScripts::DbgFlag)
            CTheScripts::DrawDebugSquare(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                         *(float *)&ScriptParams[3], *(float *)&ScriptParams[4]);
        return 0;
    case 728:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1] == WEAPONTYPE_ANYMELEE && pPed->GetWeapon()->IsTypeMelee())
            LatestCmpFlagResult = true;
        else if (pPed->GetWeapon()->m_eWeaponType == ScriptParams[1])
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 731:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CarSpeed = *(float *)&ScriptParams[1];
        pVehicle->AutoPilot.CruiseSpeed = CarSpeed;
        return 0;
    case 733:
        ReadTextLabelFromScript(ZoneLabel, 8);
        FindZoneInt = 0;
        strcpy((char *)&FindZoneInt, ZoneLabel);
        CollectParameters(3);
        RandomPedIndex = -1;
        PedPoolIndex = CPools::GetPedPool().GetSize();
        PlayerZ = FindPlayerCoors(-1).z;
        while (PedPoolIndex-- && RandomPedIndex == -1)
        {
            pPed = CPools::GetPedPool().GetSlot(PedPoolIndex);
            if (pPed)
            {
                if (CPools::GetPedPool().GetIndex(pPed) != CTheScripts::LastRandomPedId)
                {
                    if (pPed->GetCharCreatedBy() == RANDOM_CHAR && !pPed->m_nFlags.bRemoveFromWorld &&
                        !pPed->m_nPedFlags.bFadeOut && !IsPedDead(pPed) && pPed->m_pMyVehicle == NULL &&
                        !pPed->m_nPedFlags.bInVehicle)
                    {
                        if (ThisIsAValidRandomPed(pPed->GetPedType(), ScriptParams[0], ScriptParams[1],
                                                  ScriptParams[2]))
                        {
                            if (CPedGroups::GetPedsGroup(pPed) == NULL)
                            {
                                TempCoors = pPed->GetPosition();
                                PedZ = TempCoors.z;
                                if (CTheZones::DoesPointLieWithinZoneWithGivenName(&TempCoors, FindZoneInt,
                                                                                   ZONE_NAVIGATION) &&
                                    PedZ >= PlayerZ - 5.0f && PedZ <= PlayerZ + 5.0f)
                                {
                                    bool RoofFound = false;
                                    float RoofPosZ =
                                        CWorld::FindRoofZFor3DCoord(TempCoors.x, TempCoors.y, TempCoors.z, &RoofFound);
                                    if (!RoofFound)
                                    {
                                        RandomPedIndex = CPools::GetPedPool().GetIndex(pPed);
                                        CTheScripts::LastRandomPedId = RandomPedIndex;
                                        pPed->SetCharCreatedBy(MISSION_CHAR);
                                        CPopulation::ms_nTotalMissionPeds++;
                                        if (IsThisAMissionScript)
                                            CTheScripts::MissionCleanUp.AddEntityToList(RandomPedIndex, CLEANUP_CHAR);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        ScriptParams[0] = RandomPedIndex;
        StoreParameters(1);
        return 0;
    case 736:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bFiringWeapon)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 737:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY) + 0.5f;
        PickupIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CPickups::GetActualPickupIndex(PickupIndex);
        if (ScriptParams[4])
            ScriptParams[0] =
                CPickups::GenerateNewOne(CVector(NewX, NewY, NewZ), MI_MONEY, 19, ScriptParams[3], 0, false, NULL);
        else
            ScriptParams[0] =
                CPickups::GenerateNewOne(CVector(NewX, NewY, NewZ), MI_MONEY, 8, ScriptParams[3], 0, false, NULL);
        StoreParameters(1);
        return 0;
    case 738:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->SetShootingAccuracy(ScriptParams[1]);
        return 0;
    case 739:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        *(float *)&ScriptParams[0] = pVehicle->GetMoveSpeed().Magnitude() * 50.0f;
        StoreParameters(1);
        return 0;
    case 740:
        ReadTextLabelFromScript(FileName, 8);
        CCutsceneMgr::LoadCutsceneData(FileName);
        return 0;
    case 741:
    case 742:
        return 0;
    case 743:
        CCutsceneMgr::StartCutscene();
        return 0;
    case 744:
        ScriptParams[0] = CCutsceneMgr::GetCutsceneTimeInMilleseconds();
        StoreParameters(1);
        return 0;
    case 745:
        UpdateCompareFlag(CCutsceneMgr::HasCutsceneFinished());
        return 0;
    case 746:
        CCutsceneMgr::DeleteCutsceneData();
        return 0;
    case 747:
        TheCamera.RestoreWithJumpCut();
        return 0;
    case 748:
        CollectParameters(3);
        return 0;
    case 749:
        CollectParameters(1);
        CWorld::Players[CWorld::PlayerInFocus].TotalNumCollectables = ScriptParams[0];
        return 0;
    case 750:
        CollectParameters(6);
        MinX = *(float *)&ScriptParams[0];
        MinY = *(float *)&ScriptParams[1];
        MinZ = *(float *)&ScriptParams[2];
        MaxX = *(float *)&ScriptParams[3];
        MaxY = *(float *)&ScriptParams[4];
        MaxZ = *(float *)&ScriptParams[5];
        if (MinX > MaxX)
        {
            temp_float = MinX;
            MinX = MaxX;
            MaxX = temp_float;
        }
        if (MinY > MaxY)
        {
            temp_float = MinY;
            MinY = MaxY;
            MaxY = temp_float;
        }
        if (MinZ > MaxZ)
        {
            temp_float = MinZ;
            MinZ = MaxZ;
            MaxZ = temp_float;
        }
        UpdateCompareFlag(CProjectileInfo::IsProjectileInRange(MinX, MaxX, MinY, MaxY, MinZ, MaxZ, false));
        if (CTheScripts::DbgFlag)
            CTheScripts::DrawDebugCube(MinX, MinY, MinZ, MaxX, MaxY, MaxZ);
        return 0;
    case 754:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->GetModelIndex() == ScriptParams[1])
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 755:
        return 0;
    case 758:
        CollectParameters(1);
        *(float *)&ScriptParams[0] = CMaths::Sin(*(float *)&ScriptParams[0] * PI / 180.0f);
        StoreParameters(1);
        return 0;
    case 759:
        CollectParameters(1);
        *(float *)&ScriptParams[0] = CMaths::Cos(*(float *)&ScriptParams[0] * PI / 180.0f);
        StoreParameters(1);
        return 0;
    case 760:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        XComp = pVehicle->GetMatrix().GetForward().x;
        YComp = pVehicle->GetMatrix().GetForward().y;
        Length = CMaths::Sqrt(XComp * XComp + YComp * YComp);
        fResult = XComp / Length;
        *(float *)&ScriptParams[0] = fResult;
        StoreParameters(1);
        return 0;
    case 761:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        XComp = pVehicle->GetMatrix().GetForward().x;
        YComp = pVehicle->GetMatrix().GetForward().y;
        Length = CMaths::Sqrt(XComp * XComp + YComp * YComp);
        fResult = YComp / Length;
        *(float *)&ScriptParams[0] = fResult;
        StoreParameters(1);
        return 0;
    case 762:
        ReadTextLabelFromScript(GarageName, 8);
        GarageIndex = CGarages::FindGarageIndex(GarageName);
        CollectParameters(1);
        if (GarageIndex >= 0)
            CGarages::ChangeGarageType(GarageIndex, ScriptParams[0], 0);
        return 0;
    case 765:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(4);
        CMessages::AddMessageJumpQWithNumber(pString, ScriptParams[2], ScriptParams[3], ScriptParams[0],
                                             ScriptParams[1], -1, -1, -1, -1,
                                             CTheScripts::bAddNextMessageToPreviousBriefs);
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 767:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(5);
        CMessages::AddMessageWithNumber(TextLabel, pString, ScriptParams[3], ScriptParams[4], ScriptParams[0],
                                        ScriptParams[1], ScriptParams[2], -1, -1, -1,
                                        CTheScripts::bAddNextMessageToPreviousBriefs);
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 770:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(6);
        CMessages::AddMessageWithNumber(TextLabel, pString, ScriptParams[4], ScriptParams[5], ScriptParams[0],
                                        ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1,
                                        CTheScripts::bAddNextMessageToPreviousBriefs);
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 771:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(6);
        CMessages::AddMessageJumpQWithNumber(pString, ScriptParams[4], ScriptParams[5], ScriptParams[0],
                                             ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1,
                                             CTheScripts::bAddNextMessageToPreviousBriefs);
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 776:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(8);
        CMessages::AddMessageWithNumber(TextLabel, pString, ScriptParams[6], ScriptParams[7], ScriptParams[0],
                                        ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4],
                                        ScriptParams[5], CTheScripts::bAddNextMessageToPreviousBriefs);
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 780:
        CollectParameters(1);
        CStats::IncrementStat(0, ScriptParams[0]);
        return 0;
    case 781:
        CollectParameters(1);
        CStats::SetStatValue(1, ScriptParams[0]);
        return 0;
    case 791:
        CStats::IncrementStat(MISSIONS_ATTEMPTED, 1.0f);
        return 0;
    case 792:
        ReadTextLabelFromScript(MissionName, 8);
        TheText.Get(MissionName);
        strncpy(CStats::LastMissionPassedName, MissionName, 8);
        CStats::IncrementStat(MISSIONS_PASSED, 1.0f);
        CStats::IncrementStat(TOTAL_LEGITIMATE_KILLS, CStats::GetStatValue(KILLS_SINCE_LAST_CHECKPOINT));
        CStats::SetStatValue(KILLS_SINCE_LAST_CHECKPOINT, 0.0f);
        CTheScripts::LastMissionPassedTime = CTimer::GetTimeInMilliseconds();
        if (!strcmp(MissionName, "SWEET_1"))
            Menu_ShowNag();
        if (!strcmp(MissionName, "BCESAR4"))
        {
            CStreaming::RequestModel(477, 8);
            CStreaming::RequestVehicleUpgrade(1025, 8);
            CStreaming::LoadAllRequestedModels(false);
            CVehicle *pVehicle = CCarCtrl::CreateCarForScript(477, CVector(-538.0f, -178.0f, 78.2f), false);
            pVehicle->m_colour1 = 0;
            pVehicle->m_colour2 = 0;
            pVehicle->m_colour3 = 0;
            pVehicle->m_colour4 = 0;
        }
        return 0;
    case 793:
        return 0;
    case 794:
        gFireManager.RemoveAllScriptFires();
        return 0;
    case 797:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = false;
        if (pPed)
        {
            if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON)
                LatestCmpFlagResult = CDarkel::CheckDamagedWeaponType(pPed->LastDamagedWeaponType, ScriptParams[1]);
            else if (pPed->LastDamagedWeaponType == ScriptParams[1])
                LatestCmpFlagResult = true;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 798:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = false;
        if (pVehicle)
        {
            if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON)
                LatestCmpFlagResult = CDarkel::CheckDamagedWeaponType(pVehicle->LastDamagedWeaponType, ScriptParams[1]);
            else if (pVehicle->LastDamagedWeaponType == ScriptParams[1])
                LatestCmpFlagResult = true;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    }
    return -1;
}
