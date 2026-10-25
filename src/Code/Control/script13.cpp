#include "script.h"
#include "cheat.h"
#include "conversations.h"
#include "entryexits.h"
#include "gamelogic.h"
#include "gangwars.h"
#include "garages.h"
#include "pickups.h"
#include "restart.h"
#include "../Audio/AEPedSpeechAudioEntity.h"
#include "../Audio/AudioEngine.h"
#include "../Core/Camera.h"
#include "../Core/LoadMonitor.h"
#include "../Core/Pad.h"
#include "../Core/Pools.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/Wanted.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../FrontEnd/Frontend.h"
#include "../FrontEnd/HID.h"
#include "../FrontEnd/MobileSettings.h"
#include "../FrontEnd/TouchInterface.h"
#include "../FrontEnd/Widget.h"
#include "../FrontEnd/WidgetHelpText.h"
#include "../FrontEnd/WidgetListShop.h"
#include "../FrontEnd/hud.h"
#include "../FrontEnd/menusystem.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Peds/PedAttractor.h"
#include "../Peds/copped.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/population.h"
#include "../Renderer/PostEffects.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/font.h"
#include "../Renderer/pointlights.h"
#include "../Renderer/zonecull.h"
#include "../Core/Renderer.h"
#include "../Renderer/specialfx.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskCarAccessories.h"
#include "../Task/TaskCarUtils.h"
#include "../Task/TaskGangs.h"
#include "../Task/TaskGoTo.h"
#include "../Task/TaskPlayer.h"
#include "../Task/TaskSecondary.h"
#include "../Task/TaskTypes.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Vehicle.h"
#include "../Vehicles/cargen.h"
#include "../Vehicles/handlingMgr.h"
#include "../Vehicles/train.h"
#include "../Weapons/Weapon.h"
#include "../Weapons/WeaponEffects.h"
#include "../skeleton/skeleton.h"
#include <stdio.h>
#include <string.h>

// Camera.cpp
extern "C" bool gAllowScriptedFixedCameraCollision;
// GameState.cpp
bool SaveGameForPause(eSaveTypes state, char *Scriptname);
extern "C" bool SkipIntroCutscene;
extern "C" int missionReplaySetting;
extern "C" int IsOddJob;
// GenericGameStorage_overlap.cpp
bool IsGameResuming(bool reset);
// cheat.cpp
extern "C" int currentMissionPage;
extern "C" int currentSkipToMissionNumber;
extern "C" int numMissions[6];
extern "C" char missionLabel[6][256][16];

int SkipToMissionNumber = -1;
int SkipToMissionPage;
bool DoMissionSkip;

Int8 CRunningScript::ProcessCommands2500To2599(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CVehicle *pVehicle;
    CPed *pPed;
    CObject *pObject;
    CVector vec;

    UInt8 new_car_colour;

    Int32 iDecisionMakerIndex;

    switch (CurrCommand)
    {
    case 2500:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        pVehicle->m_nVehicleFlags.bPetrolTankIsWeakPoint = ScriptParams[1];
        return 0;
    case 2501:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        UpdateCompareFlag(GetPedAttractorManager()->IsPedRegisteredWithEffect(pPed));
        return 0;
    case 2502:
        return 0;
    case 2503:
        CollectParameters(2);
        pPed = CWorld::Players[ScriptParams[0]].pPed;
        {
            int32 modelID = ScriptParams[1];

            int32 animGrp = pPed->m_motionAnimGroup;

            pPed->DeleteRwObject();
            pPed->m_nModelIndex = -1;
            pPed->SetModelIndex(modelID);
            pPed->m_motionAnimGroup = (AssocGroupId)animGrp;
        }
        return 0;
    case 2504:
        UpdateCompareFlag(MobileSettings::Get(MS_Subtitles));
        return 0;
    case 2505:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        {
            const CVector vStartPos = pPed->GetPosition();
            const int iTargetDoor = CCarEnterExit::ComputeTargetDoorToExit(*pVehicle, *pPed);

            CTaskSimpleCarSetPedOut task(pVehicle, iTargetDoor, false);
            task.ProcessPed(pPed);

            pPed->SetPosition(vStartPos);
        }
        return 0;
    case 2506:
        CollectParameters(6);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);

        pObject->m_nPhysicalFlags.bNotDamagedByBullets = ScriptParams[1];
        pObject->m_nPhysicalFlags.bNotDamagedByFlames = ScriptParams[2];
        pObject->m_nPhysicalFlags.bIgnoresExplosions = ScriptParams[3];

        pObject->m_nPhysicalFlags.bNotDamagedByCollisions = ScriptParams[4];
        pObject->m_nPhysicalFlags.bNotDamagedByMelee = ScriptParams[5];
        return 0;
    case 2507:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            CVehicle *pVehicle2 = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
            UpdateCompareFlag(pVehicle->GetHasCollidedWith(pVehicle2));
        }
        return 0;
    case 2508:
        CollectParameters(2);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        {
            int32 ModelIndex = ScriptParams[1];
            if (ModelIndex < 0)
            {
                int32 ArrayIndex = -ModelIndex;

                ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
            }

            if (pObject->GetModelIndex() == ModelIndex)
                LatestCmpFlagResult = TRUE;
            else
                LatestCmpFlagResult = FALSE;
            UpdateCompareFlag(LatestCmpFlagResult);
        }
        return 0;
    case 2511:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        ((CTrain *)pVehicle)->m_nTrainFlags.bIsForcedToSlowDown = (ScriptParams[1] != 0);
        return 0;
    case 2512:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
        {
            LatestCmpFlagResult = ((CBike *)pVehicle)->nNoOfContactWheels == 4;
        }
        else if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
        {
            LatestCmpFlagResult = ((CAutomobile *)pVehicle)->nNoOfContactWheels == 4;
        }
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2513:
        CollectParameters(1);
        if (CPickups::GetActualPickupIndex(ScriptParams[0]) == -1)
            LatestCmpFlagResult = FALSE;
        else
            LatestCmpFlagResult = TRUE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2514:
        CollectParameters(1);
        if (ScriptParams[0])
            g_LoadMonitor.EnableAmbientCrime();
        else
            g_LoadMonitor.DisableAmbientCrime();
        return 0;
    case 2515:
        return 0;
    case 2516:
        FindPlayerWanted(-1)->ClearWantedLevelAndGoOnParole();
        return 0;
    case 2517:
        CollectParameters(5);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        ScriptParams[0] = pPed->Say(ScriptParams[1], 0, 1.0f, ScriptParams[2], ScriptParams[3], ScriptParams[4]);
        StoreParameters(1);
        return 0;
    case 2518:
        CollectParameters(5);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        pPed->SayScript(ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4]);
        return 0;
    case 2519:
        CollectParameters(2);
        pPed = CWorld::Players[ScriptParams[0]].pPed;

        if (ScriptParams[1])
            pPed->GetPlayerData()->m_bForceInteriorLighting = true;
        else
            pPed->GetPlayerData()->m_bForceInteriorLighting = false;
        return 0;
    case 2520:
        CollectParameters(1);
        return 0;
    case 2521:
        CWorld::UseDetonator(FindPlayerPed(-1));
        return 0;
    case 2522:
        CollectParameters(3);
        {
            CVector vecDiff;
            vec = CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);

            Bool8 bPickupFound = FALSE;
            UInt32 PickupIndex = 0;

            while (!bPickupFound && PickupIndex < 620)
            {
                if (CPickups::aPickUps[PickupIndex].Type == 8)
                {
                    vecDiff = CPickups::aPickUps[PickupIndex].GetCoors() - vec;

                    if (vecDiff.Magnitude() < 0.5f)
                    {
                        bPickupFound = TRUE;
                    }
                }

                PickupIndex++;
            }
            UpdateCompareFlag(bPickupFound);
        }
        return 0;
    case 2523:
        CollectParameters(3);
        {
            uint16 width = ScriptParams[2];

            width *= RsGlobal.screenWidth / 640.0f;

            CMenuSystem::SetColumnWidth(ScriptParams[0], ScriptParams[1], width);
        }
        return 0;
    case 2524:
        return 0;
    case 2525:
        CollectParameters(1);
        {
            Int32 PlayerGroup = FindPlayerPed(-1)->GetPlayerData()->m_PlayerGroup;
            Int32 ToBeRemoved = CPedGroups::ms_groups[PlayerGroup].GetGroupMembership()->CountMembersExcludingLeader() -
                                FindPlayerPed(-1)->GetPlayerData()->m_nScriptLimitToGangSize - ScriptParams[0];
            if (ToBeRemoved > 0)
            {
                CPedGroups::ms_groups[PlayerGroup].GetGroupMembership()->RemoveNFollowers(ToBeRemoved);
            }
        }
        return 0;
    case 2526:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        if (pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) ||
            pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER))
        {
            if (pPed->GetPedIntelligence()->FindTaskActiveByType(
                    CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL) == NULL)
                LatestCmpFlagResult = TRUE;
            else
                LatestCmpFlagResult = FALSE;
        }
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2528:
        CollectParameters(5);
        vec = CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);
        {
            float fTemp = *(float *)&ScriptParams[3];

            pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[4]);

            CGameLogic::SetUpSkip(vec, fTemp, false, pVehicle, false);
        }
        return 0;
    case 2529:
        CollectParameters(1);
        {
            CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(ScriptParams[0]);
            int32 nHandlingIndex = pModelInfo->GetHandlingId();
            tHandlingData *pHandling = mod_HandlingManager.GetPointer(nHandlingIndex);

            ScriptParams[0] = pHandling->nMonetaryValue;
        }
        StoreParameters(1);
        return 0;
    case 2530:
        CollectParameters(12);
        {
            Int32 CarGeneratorIndex;

            float NewX = *(float *)&ScriptParams[0];
            float NewY = *(float *)&ScriptParams[1];
            float NewZ = *(float *)&ScriptParams[2];

            if (NewZ > -100.0f)
            {
                NewZ += 0.015f;
            }

            CarGeneratorIndex = CTheCarGenerators::CreateCarGenerator(
                NewX, NewY, NewZ, *(float *)&ScriptParams[3], ScriptParams[4], ScriptParams[5], ScriptParams[6],
                ScriptParams[7], ScriptParams[8], ScriptParams[9], ScriptParams[10], ScriptParams[11], 0, 1);

            Char CustomPlateString[9];

            ReadTextLabelFromScript(CustomPlateString, 9);

            for (int32 loop = 0; loop < 8; loop++)
            {
                if (CustomPlateString[loop] == '_' || CustomPlateString[loop] == 0)
                {
                    CustomPlateString[loop] = ' ';
                }
            }
            CustomPlateString[8] = 0;

            CTheCarGenerators::AddSpecialPlate(CarGeneratorIndex, CustomPlateString);

            ScriptParams[0] = CarGeneratorIndex;
        }
        StoreParameters(1);
        return 0;
    case 2531:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        UpdateCompareFlag(((CTrain *)pVehicle)->m_nTrainFlags.bDirection);
        return 0;
    case 2532:
        CollectParameters(1);
        if (ScriptParams[0])
            CObject::bAircraftCarrierSamSiteDisabled = false;
        else
            CObject::bAircraftCarrierSamSiteDisabled = true;
        return 0;
    case 2533:
        CollectParameters(7);
        vec = CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);
        {
            float RedFloat = ScriptParams[3] / 255.0f;
            float GreenFloat = ScriptParams[4] / 255.0f;
            float BlueFloat = ScriptParams[5] / 255.0f;

            float fRange = *(float *)&ScriptParams[6];

            CPointLights::AddLight(0, vec, CVector(0.0f, 0.0f, 0.0f), fRange, RedFloat, GreenFloat, BlueFloat, 0, true,
                                   NULL);
        }
        return 0;
    case 2534:
        CollectParameters(1);
        CEntryExitManager::EnableBurglaryHouses(ScriptParams[0]);
        return 0;
    case 2535:
        CollectParameters(1);
        {
            CPlayerInfo *pPlayer = &CWorld::Players[ScriptParams[0]];

            CPad *pPad = CPad::GetPad(ScriptParams[0]);

            UpdateCompareFlag(!(pPad->DisablePlayerControls & 0x20));
        }
        return 0;
    case 2536:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        ScriptParams[0] = pPed->GetAreaCode();
        StoreParameters(1);
        return 0;
    case 2537:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        ((CAutomobile *)pVehicle)->NitrousControl(1);
        return 0;
    case 2538:
        return 0;
    case 2539:
        CollectParameters(2);
        pPed = CWorld::Players[ScriptParams[0]].pPed;

        if (ScriptParams[1])
        {
            if (pPed->IsWearingGoggles())
            {
                if (pPed->GetPedIntelligence()->GetTaskPrimary() == NULL)
                {
                    pPed->GetPedIntelligence()->AddTaskPrimary(new CTaskComplexUseGoggles(), false);
                    if (pPed->GetPlayerData())
                    {
                        pPed->GetPlayerData()->m_bDontAllowWeaponChange = true;
                    }
                }
            }
        }
        else
        {
            pPed->TakeOffGoggles();
        }
        return 0;
    case 2540:
        CollectParameters(1);
        gAllowScriptedFixedCameraCollision = ScriptParams[0];
        return 0;
    case 2541:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        {
            CPed *pSecondPed = CPools::GetPedPool().GetAt(ScriptParams[1]);

            UpdateCompareFlag(pPed->OurPedCanSeeThisEntity(pSecondPed, false));
        }
        return 0;
    case 2542:
        CollectParameters(1);
        CHud::bScriptForceDisplayWithCounters = ScriptParams[0];
        return 0;
    case 2543:
        CollectParameters(4);
        {
            int32 nModelId = ScriptParams[0];

            float fLen = *(float *)&ScriptParams[1];

            float fHeight = *(float *)&ScriptParams[2];

            float fPitch = *(float *)&ScriptParams[3];

            TheCamera.m_VehicleTweaks[4].Set(nModelId, fLen, fHeight, fPitch);
        }
        return 0;
    case 2544:
        TheCamera.m_VehicleTweaks[4].Reset();
        return 0;
    case 2545:
        CollectParameters(2);
        {
            CPed *pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

            AudioEngine.ReportMissionAudioEvent(ScriptParams[1], pPed);
        }
        return 0;
    case 2546:
        CollectParameters(1);
        iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 7);
        if (iDecisionMakerIndex >= 0 && iDecisionMakerIndex < 20)
            LatestCmpFlagResult = CDecisionMakerTypes::GetDecisionMakerTypes()->m_bIsActive[iDecisionMakerIndex];
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2547:
        return 0;
    case 2548:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        pPed->m_nPedFlags.bIgnoreHeightDifferenceFollowingNodes = (ScriptParams[1] != 0);
        return 0;
    case 2549:
        CollectParameters(1);
        if (ScriptParams[0])
            CAEPedSpeechAudioEntity::DisableAllPedSpeech();
        else
            CAEPedSpeechAudioEntity::EnableAllPedSpeech();
        return 0;
    case 2550:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        pPed->m_nPedFlags.bGetOutUpsideDownCar = (ScriptParams[1] != 0);
        return 0;
    case 2551:
        CollectParameters(2);
        {
            CVehicle *pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

            AudioEngine.ReportMissionAudioEvent(ScriptParams[1], pVehicle);
        }
        return 0;
    case 2552:
        CGameLogic::DoWeaponStuffAtStartOf2PlayerGame(true);
        return 0;
    case 2553:
        return 0;
    case 2554:
        if (CPad::GetPad(0)->JustOutOfFrontEnd == true)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2555:
        ScriptParams[0] = FrontEndMenuManager.m_PrefsLanguage;
        if (ScriptParams[0] > 4)
            ScriptParams[0] = 0;
        StoreParameters(1);
        return 0;
    case 2556:
        CollectParameters(1);
        {
            CObject *pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);

            UpdateCompareFlag(pObject->TestCollision(false));
        }
        return 0;
    case 2557:
    {
        char TextLabel[10];
        ReadTextLabelFromScript(TextLabel, 8);

        GxtChar *pString = TheText.Get(TextLabel);

        ScriptParams[0] = CFont::GetStringWidth(pString, true, true);
    }
        StoreParameters(1);
        return 0;
    case 2558:
        CollectParameters(1);
        {
            CVehicle *pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

            if ((pVehicle->hFlagsLocal & HF_HYDRAULICS_INSTALLED) && pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
            {
                ((CAutomobile *)pVehicle)->m_nSuspensionHydraulics = 0;
            }
        }
        return 0;
    case 2559:
        CollectParameters(3);
        {
            CVector vecDiff;
            vec = CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);

            CRestart::SetRespawnPointForDurationOfMission(vec);
        }
        return 0;
    case 2560:
        return 0;
    case 2561:
        CollectParameters(1);
        if (CModelInfo::IsCarModel(ScriptParams[0]))
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2562:
        CollectParameters(2);
        {
            int32 ActualSearchlightIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 2);

            if (ActualSearchlightIndex >= 0)
            {
                CTheScripts::ScriptSearchLightArray[ActualSearchlightIndex].bRenderGroundLight = ScriptParams[1];
            }
        }
        return 0;
    case 2563:
        UpdateCompareFlag(CGangWars::GangWarFightingGoingOn());
        return 0;
    case 2564:
        return 0;
    case 2565:
        return 0;
    case 2566:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        UpdateCompareFlag(CTrain::IsNextStationAllowed((CTrain *)pVehicle));
        return 0;
    case 2567:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        CTrain::SkipToNextAllowedStation((CTrain *)pVehicle);
        return 0;
    case 2568:
    {
        char TextLabel[10];
        ReadTextLabelFromScript(TextLabel, 8);

        GxtChar *pString = TheText.Get(TextLabel);

        CollectParameters(1);
        int32 nNum = ScriptParams[0];

        GxtChar GxtString[256];
        CMessages::InsertNumberInString(pString, nNum, -1, -1, -1, -1, -1, GxtString);

        CFont::SetFontStyle(
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextFontStyle);
        CFont::SetScale(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale *
                        (RsGlobal.screenHeight / 448.0f) * 0.5f);
        ScriptParams[0] = CFont::GetStringWidth(GxtString, true, true);
    }
        StoreParameters(1);
        return 0;
    case 2569:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        if (ScriptParams[1])
        {
            if (pPed)
            {
                pPed->DisablePedSpeechForScriptSpeech(false);
            }
        }
        else
        {
            if (pPed)
            {
                pPed->EnablePedSpeechForScriptSpeech();
            }
        }
        return 0;
    case 2570:
        CollectParameters(2);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);

        pObject->m_nObjectFlags.bEnableDisabledAttractors = ScriptParams[1];
        return 0;
    case 2571:
        CollectParameters(4);
        {
            CVector vecDiff;
            vec = CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);

            float fHeading = *(float *)&ScriptParams[3];

            CTimer::Stop();
            CRenderer::RequestObjectsInDirection(vec, fHeading * PI / 180.0f, 0x20);
            CStreaming::LoadScene(vec);
            CTimer::Update();
        }
        return 0;
    case 2572:
        CollectParameters(1);
        pPed = CWorld::Players[ScriptParams[0]].pPed;

        UpdateCompareFlag(pPed->GetPedIntelligence()->GetTaskJetPack() != NULL);
        return 0;
    case 2573:
        return 0;
    case 2574:
        CollectParameters(1);
        {
            uint32 nBigMessageRow = ScriptParams[0];

            CMessages::ClearThisBigPrintNow(nBigMessageRow - 1);
        }
        return 0;
    case 2575:
        UpdateCompareFlag(FrontEndMenuManager.HasLanguageChanged());
        return 0;
    case 2576:
        CollectParameters(2);
        CStats::IncrementStat(ScriptParams[0], ScriptParams[1]);
        return 0;
    case 2577:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        pVehicle->m_colour3 = ScriptParams[1];
        pVehicle->m_colour4 = ScriptParams[2];
        return 0;
    case 2578:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        ScriptParams[0] = pVehicle->m_colour3;
        ScriptParams[1] = pVehicle->m_colour4;
        StoreParameters(2);
        return 0;
    case 2579:
        CPopulation::ManageAllPopulation();
        return 0;
    case 2580:
        CollectParameters(1);
        CGarages::NoResprays = ScriptParams[0];
        CGarages::AllRespraysCloseOrOpen(!CGarages::NoResprays);
        return 0;
    case 2581:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        if (pVehicle->m_nVehicleFlags.bHasBeenResprayed)
        {
            pVehicle->m_nVehicleFlags.bHasBeenResprayed = false;
            LatestCmpFlagResult = TRUE;
        }
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2582:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);

        AudioEngine.AttachMissionAudioToPhysical(ScriptParams[0] - 1, pVehicle);
        return 0;
    case 2583:
        CollectParameters(2);
        {
            CCarGenerator *CurrCarGen = CTheCarGenerators::GetCarGenerator(ScriptParams[0]);

            CurrCarGen->SetPlayerHasAlreadyOwnedCar(ScriptParams[1]);
        }
        return 0;
    case 2584:
    {
        char ThisNode[8], YesNode[8], NoNode[8];

        ReadTextLabelFromScript(ThisNode, 8);
        ReadTextLabelFromScript(YesNode, 8);
        ReadTextLabelFromScript(NoNode, 8);

        CollectParameters(3);

        CConversations::SetUpConversationNode(ThisNode, YesNode, NoNode, -ScriptParams[0], -ScriptParams[1],
                                              -ScriptParams[2]);
    }
        return 0;
    case 2585:
    {
        char ZoneLabel[8];
        ReadTextLabelFromScript(ZoneLabel, 8);

        GxtChar *pZoneName = TheText.Get(ZoneLabel);

        CHud::SetZoneName(pZoneName, true);
    }
        return 0;
    case 2586:
        PlayAnimScriptCommand(2586);
        return 0;
    case 2587:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        {
            CPed *pPed2 = CPools::GetPedPool().GetAt(ScriptParams[1]);

            if (pPed->m_nPedFlags.bInVehicle)
                pVehicle = pPed->m_pMyVehicle;
            else
                pVehicle = NULL;

            CVehicle *pVehicle2 = NULL;
            if (pPed2->m_nPedFlags.bInVehicle)
                pVehicle2 = pPed2->m_pMyVehicle;

            if (pVehicle && pVehicle2)
            {
                if (pVehicle->GetHasCollidedWith(pVehicle2))
                    LatestCmpFlagResult = TRUE;
                else
                    LatestCmpFlagResult = pVehicle2->GetHasCollidedWith(pVehicle);
            }
            else if (pVehicle)
                LatestCmpFlagResult = pPed2->GetHasCollidedWith(pVehicle);
            else if (pVehicle2)
                LatestCmpFlagResult = pPed->GetHasCollidedWith(pVehicle2);
            else
                LatestCmpFlagResult = pPed->GetHasCollidedWith(pPed2);
            UpdateCompareFlag(LatestCmpFlagResult);
        }
        return 0;
    case 2588:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        if (ScriptParams[1])
        {
            pVehicle->m_VehicleAudioEntity.EnableHelicoptor();
        }
        else
        {
            pVehicle->m_VehicleAudioEntity.DisableHelicoptor();
        }
        return 0;
    case 2589:
        CollectParameters(2);
        {
            const int nPedID = ScriptParams[0];
            pPed = CPools::GetPedPool().GetAt(ScriptParams[1]);

            CTask *pTask = new CTaskComplexSignalAtPed(pPed, -1, false);
            GivePedScriptedTask(nPedID, pTask, 2589);
        }
        return 0;
    case 2590:
        CollectParameters(1);
        CWeapon::ms_bTakePhoto = true;
        CWeapon::m_nTakePhotoFrames = 2;

        CPostEffects::m_bSavePhotoFromScript = ScriptParams[0];
        return 0;
    case 2591:
        CollectParameters(2);
        {
            const float fInc = *(float *)&ScriptParams[1];

            CStats::IncrementStat(ScriptParams[0], fInc);
        }
        return 0;
    case 2592:
        CollectParameters(2);

        FindPlayerPed(ScriptParams[0])->ForceGroupToAlwaysFollow(ScriptParams[1]);
        return 0;
    case 2593:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        pVehicle->m_nVehicleFlags.bUseCarCheats = ScriptParams[1];
        return 0;
    case 2594:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);

        new_car_colour = CMenuSystem::GetCarColourFromGrid(ScriptParams[0], ScriptParams[3]);
        if (ScriptParams[2] == 1)
        {
            pVehicle->m_colour1 = new_car_colour;
        }
        else
        {
            pVehicle->m_colour2 = new_car_colour;
        }
        return 0;
    case 2595:
        CollectParameters(3);
        {
            int32 nMenuID = ScriptParams[0];
            int32 nItemNum = ScriptParams[1];
            bool8 bHighlight = ScriptParams[2];

            CMenuSystem::HighlightOneItem(nMenuID, nItemNum, bHighlight);
        }
        return 0;
    case 2596:
        CollectParameters(1);
        CCullZones::bMilitaryZonesDisabled = ScriptParams[0];
        return 0;
    case 2597:
        CollectParameters(2);
        {
            float fAlpha = *(float *)&ScriptParams[0];
            float fBeta = *(float *)&ScriptParams[1];

            TheCamera.Cams[TheCamera.ActiveCam].Alpha = fAlpha;
            TheCamera.Cams[TheCamera.ActiveCam].Beta = fBeta;

            if (TheCamera.Cams[TheCamera.ActiveCam].Mode == 4)
            {
                TheCamera.Cams[TheCamera.ActiveCam].Process_FollowPed_SA(FindPlayerPed(-1)->GetPosition(), 0.0f, 0.0f,
                                                                         0.0f, true);
            }
            else if (FindPlayerVehicle(-1, false) &&
                     (TheCamera.Cams[TheCamera.ActiveCam].Mode == 18 || TheCamera.Cams[TheCamera.ActiveCam].Mode == 3 ||
                      TheCamera.Cams[TheCamera.ActiveCam].Mode == 22))
            {
                TheCamera.Cams[TheCamera.ActiveCam].Process_FollowCar_SA(FindPlayerVehicle(-1, false)->GetPosition(),
                                                                         0.0f, 0.0f, 0.0f, true);
            }
        }
        return 0;
    case 2598:
        AudioEngine.RetuneRadio(CStats::FindMostFavoriteRadioStation());
        return 0;
    case 2599:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        pPed->m_nPedFlags.bDeathPickupsPersist = (ScriptParams[1] != 0);
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands2600To2699(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CPed *pPed;
    CVehicle *pVehicle;
    CVector vec;
    CPlayerInfo *pPlayer;
    GxtChar *pString;

    Char TextLabel[10];
    Char TextLabel1[10];
    Char TextLabel2[10];

    Int32 ModelIndex, ArrayIndex;

    float temp_float;

    Char ScriptDebugLog[256];

    switch (CurrCommand)
    {
    case 2600:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        {
            float fSpeed = *(float *)&ScriptParams[1];

            if (pPed && pPed->GetPedIntelligence()->GetTaskSwim())
            {
                pPed->GetPedIntelligence()->GetTaskSwim()->SetSwimSpeed(fSpeed);
            }
        }
        return 0;
    case 2601:
        CollectParameters(1);
        pPed = CWorld::Players[ScriptParams[0]].pPed;

        UpdateCompareFlag(pPed->GetPedIntelligence()->GetTaskClimb() != NULL);
        return 0;
    case 2602:
    {
        GxtChar TestMessage[400];

        ReadTextLabelFromScript(TextLabel, 8);
        GxtChar *pString = TheText.Get(TextLabel);

        CWidgetHelpText *pWidgetHelpText =
            (CWidgetHelpText *)CTouchInterface::GetWidget(CTouchInterface::WIDGET_HELP_TEXT);
        if (pWidgetHelpText)
        {
            CMessages::GxtStringCopy(TestMessage, pString, 400);

            LatestCmpFlagResult = pWidgetHelpText->IsStringQueued(TestMessage);
        }
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
    }
        return 0;
    case 2603:
        UpdateCompareFlag(FrontEndMenuManager.m_PrefsUseWideScreen);
        return 0;
    case 2604:
        CollectParameters(1);
        CTheScripts::bDrawSubtitlesBeforeFade = ScriptParams[0];
        return 0;
    case 2605:
        CollectParameters(1);
        CTheScripts::bDrawOddJobTitleBeforeFade = ScriptParams[0];
        return 0;
    case 2606:
        CollectParameters(7);
        {
            const int iPedID = ScriptParams[0];
            const float x = *(float *)&ScriptParams[1];
            const float y = *(float *)&ScriptParams[2];
            const float z = *(float *)&ScriptParams[3];
            CVector vTarget(x, y, z);
            const int iMoveState = ScriptParams[4];
            int iTime = ScriptParams[5];
            const float fRadius = *(float *)&ScriptParams[6];
            if (iTime == -2)
                iTime = -1;
            else if (iTime == -1)
                iTime = CTaskComplexFollowNodeRoute::ms_iDefaultTime;

            CTask *pTask = new CTaskComplexFollowNodeRoute(
                iMoveState, vTarget, fRadius, CTaskComplexFollowNodeRoute::ms_fSlowDownDistance,
                CTaskComplexFollowNodeRoute::ms_fFollowNodeThresholdHeightChange, true, iTime, true);

            GivePedScriptedTask(iPedID, pTask, 2606);
        }
        return 0;
    case 2607:
        CollectParameters(1);
        if (ScriptParams[0])
            CTheScripts::bDrawCrossHair = SCRIPT_CROSSHAIR_CAMERA;
        else
            CTheScripts::bDrawCrossHair = SCRIPT_CROSSHAIR_OFF;
        return 0;
    case 2608:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        pVehicle->Fix();
        pVehicle->m_nHealth = 1000.0f;
        return 0;
    case 2609:
        CollectParameters(2);
        FindPlayerPed(ScriptParams[0])->ForceGroupToNeverFollow(ScriptParams[1]);
        return 0;
    case 2610:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        UpdateCompareFlag(pPed->m_pAttachToEntity && pPed->m_pAttachToEntity->GetType() == ENTITY_TYPE_VEHICLE);
        return 0;
    case 2611:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        {
            int32 nIndex = -1;
            if (pPed->m_pAttachToEntity && pPed->m_pAttachToEntity->GetType() == ENTITY_TYPE_VEHICLE)
            {
                nIndex = CPools::GetVehiclePool().GetIndex((CVehicle *)pPed->m_pAttachToEntity);
            }

            ScriptParams[0] = nIndex;
        }
        StoreParameters(1);
        return 0;
    case 2612:
        return 0;
    case 2613:
        CollectParameters(5);
        vec = CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);
        {
            float fTemp = *(float *)&ScriptParams[3];

            pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[4]);

            CGameLogic::SetUpSkip(vec, fTemp, false, pVehicle, true);
        }
        return 0;
    case 2614:
        UpdateCompareFlag(CGameLogic::IsSkipWaitingForScriptToFadeIn());
        return 0;
    case 2615:
        CollectParameters(1);
        CVehicle::ms_forceVehicleLightsOff = ScriptParams[0];
        return 0;
    case 2616:
        return 0;
    case 2617:
        ScriptParams[0] = TheCamera.m_nCarZoom;
        StoreParameters(1);
        return 0;
    case 2618:
        CollectParameters(2);

        pPlayer = &CWorld::Players[ScriptParams[0]];
        ModelIndex = ScriptParams[1];

        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;

            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }

        if (pPlayer->PlayerPedData.m_nModelIndexOfLastBuildingShot == ModelIndex)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2619:
        CollectParameters(1);
        pPlayer = &CWorld::Players[ScriptParams[0]];

        pPlayer->PlayerPedData.m_nModelIndexOfLastBuildingShot = -1;
        return 0;
    case 2620:
    {
        char ThisNode[8];
        ReadTextLabelFromScript(ThisNode, 8);

        CollectParameters(1);
        CConversations::SetUpConversationNode(ThisNode, NULL, NULL, -ScriptParams[0], 0, 0);
    }
        return 0;
    case 2621:
        CollectParameters(1);
        if (ScriptParams[0])
            CCheat::ActivateCheat(CCheat::PIMP_CHEAT);
        else
            CCheat::ClearCheat(CCheat::PIMP_CHEAT);
        return 0;
    case 2622:
        CollectParameters(6);
        vec.x = *(float *)&ScriptParams[0];
        vec.y = *(float *)&ScriptParams[1];
        vec.z = *(float *)&ScriptParams[2];
        {
            CVector vec2;
            vec2.x = *(float *)&ScriptParams[3];
            vec2.y = *(float *)&ScriptParams[4];
            vec2.z = *(float *)&ScriptParams[5];

            CVector vecTemp = vec;
            vecTemp -= vec2;
            vec += vec2;

            int32 PedPoolIndex;

            int32 RandomPedIndex = -1;
            CVector CharPos;

            PedPoolIndex = CPools::GetPedPool().GetSize();
            while (PedPoolIndex--)
            {
                pPed = CPools::GetPedPool().GetSlot(PedPoolIndex);
                if (pPed)
                {
                    if (pPed->GetCharCreatedBy() == RANDOM_CHAR && !pPed->m_nFlags.bRemoveFromWorld &&
                        !pPed->m_nPedFlags.bFadeOut && !IsPedDead(pPed) && !pPed->m_nPedFlags.bInVehicle)
                    {
                        if (CPedGroups::GetPedsGroup(pPed) == NULL)
                        {
                            CharPos = pPed->GetPosition();

                            if (CharPos.x >= vecTemp.x && CharPos.x <= vec.x && CharPos.y >= vecTemp.y &&
                                CharPos.y <= vec.y && CharPos.z >= vecTemp.z && CharPos.z <= vec.z)
                            {
                                RandomPedIndex = CPools::GetPedPool().GetIndex(pPed);
                                break;
                            }
                        }
                    }
                }
            }

            ScriptParams[0] = RandomPedIndex;
        }
        StoreParameters(1);
        return 0;
    case 2623:
        CollectParameters(1);
        CGameLogic::bScriptCoopGameGoingOn = ScriptParams[0];
        return 0;
    case 2624:
        CollectParameters(4);
        {
            int32 nColID = ScriptParams[3];

            int32 nMarkerIndex = C3dMarkers::User3dMarkerSet(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1],
                                                             *(float *)&ScriptParams[2], nColID);

            ScriptParams[0] = nMarkerIndex;
        }
        StoreParameters(1);
        return 0;
    case 2625:
        CollectParameters(1);
        C3dMarkers::User3dMarkerDelete(ScriptParams[0]);
        return 0;
    case 2626:
        return 0;
    case 2627:
        CTaskComplexProstituteSolicit::GetRidOfPlayerProstitute();
        return 0;
    case 2628:
        CollectParameters(1);
        CTheScripts::bDisplayNonMiniGameHelpMessages = (ScriptParams[0] != 0);
        return 0;
    case 2629:
        CollectParameters(1);
        {
            float fMult = *(float *)&ScriptParams[0];

            if (fMult > 0.0f)
            {
                CVehicle::ms_fRailTrackResistance = fMult * CVehicle::ms_fRailTrackResistanceDefault;
            }
            else
            {
                CVehicle::ms_fRailTrackResistance = CVehicle::ms_fRailTrackResistanceDefault;
            }
        }
        return 0;
    case 2630:
        CollectParameters(2);

        if (ScriptParams[1])
        {
            CTheScripts::ScriptsForBrains.SwitchAllObjectBrainsWithThisID(ScriptParams[0], true);
        }
        else
        {
            CTheScripts::ScriptsForBrains.SwitchAllObjectBrainsWithThisID(ScriptParams[0], false);
        }
        return 0;
    case 2631:
        CConversations::DoneSettingUpConversation(true);
        return 0;
    case 2632:
        CollectParameters(1);
        FrontEndMenuManager.bPauseWhenInWidescreen = (ScriptParams[0] != 0);
        return 0;
    case 2633:
        UpdateCompareFlag(FALSE);
        return 0;
    case 2634:
        *(float *)&ScriptParams[0] = CPad::GetPad(0)->GetAmountMouseMoved().x;

        *(float *)&ScriptParams[1] = CPad::GetPad(0)->GetAmountMouseMoved().y;
        StoreParameters(2);
        return 0;
    case 2635:
        UpdateCompareFlag(CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD);
        return 0;
    case 2636:
        UpdateCompareFlag(MousePointerStateHelper.m_bUpAndDownInverted);
        return 0;
    case 2637:
        UpdateCompareFlag(FALSE);
        return 0;
    case 2638:
        UpdateCompareFlag(FALSE);
        return 0;
    case 2639:
        UpdateCompareFlag(FALSE);
        return 0;
    case 2640:
        static int32 nDebugInt32;
        nDebugInt32++;
        return 0;
    case 2641:
        CollectParameters(1);

        UpdateCompareFlag(CTouchInterface::IsTouched((CTouchInterface::WidgetIDs)ScriptParams[0], NULL, 2));
        return 0;
    case 2642:
        CollectParameters(1);

        LatestCmpFlagResult = FALSE;
        if (CTouchInterface::IsReleased((CTouchInterface::WidgetIDs)ScriptParams[0], NULL, 2) == true)
        {
            LatestCmpFlagResult = TRUE;
            if (ScriptParams[0] == CTouchInterface::WIDGET_RHYTHM_EXIT)
            {
                CPad::GetPad(0)->bStopRhythmSprites = TRUE;
            }
        }

        if (ScriptParams[0] == CTouchInterface::WIDGET_GANG_REGION)
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2643:
        CollectParameters(1);

        UpdateCompareFlag(CTouchInterface::IsDoubleTapped((CTouchInterface::WidgetIDs)ScriptParams[0], false, 1));
        return 0;
    case 2644:
        CollectParameters(1);

        if (CTouchInterface::IsSwiped((CTouchInterface::WidgetIDs)ScriptParams[0], 1))
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2645:
        CollectParameters(1);

        UpdateCompareFlag(CTouchInterface::IsSwipedLeft((CTouchInterface::WidgetIDs)ScriptParams[0], 1));
        return 0;
    case 2646:
        CollectParameters(1);

        UpdateCompareFlag(CTouchInterface::IsSwipedRight((CTouchInterface::WidgetIDs)ScriptParams[0], 1));
        return 0;
    case 2647:
        if (DoMissionSkip)
        {
            DoMissionSkip = false;
            LatestCmpFlagResult = TRUE;

            ScriptParams[0] = currentMissionPage;
            ScriptParams[1] = currentSkipToMissionNumber;
        }
        else
        {
            LatestCmpFlagResult = FALSE;
            ScriptParams[0] = 0;
            ScriptParams[1] = 0;
        }
        StoreParameters(2);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2648:
        // FAKEMATCH: ModelIndex as the temporary for the mission number: storing ScriptParams[0] once after the if, with
        // -1 from an else branch, is what gives the original's single store; the DWARF has no local for it; #470
        if (SkipToMissionNumber != -1)
        {
            ModelIndex = SkipToMissionNumber;
            SkipToMissionNumber = -1;
            DoMissionSkip = true;
            LatestCmpFlagResult = TRUE;
        }
        else
        {
            ModelIndex = -1;
            LatestCmpFlagResult = FALSE;
        }
        ScriptParams[0] = ModelIndex;
        StoreParameters(1);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2649:
        if (SkipToMissionPage != 0)
        {
            LatestCmpFlagResult = TRUE;
            ScriptParams[0] = SkipToMissionPage;
            if (SkipToMissionPage != -2)
                SkipToMissionPage = 0;
        }
        else
        {
            LatestCmpFlagResult = FALSE;
            ScriptParams[0] = 0;
        }
        StoreParameters(1);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2650:
        CollectParameters(1);
        {
            float fReturn = CTouchInterface::GetWidgetValue((CTouchInterface::WidgetIDs)ScriptParams[0]);

            LatestCmpFlagResult = fReturn > 0.0f;
            UpdateCompareFlag(LatestCmpFlagResult);

            *(float *)&ScriptParams[0] = fReturn;
        }
        StoreParameters(1);
        return 0;
    case 2651:
        CollectParameters(1);
        {
            float val0 = 0.0f;
            float val1 = 0.0f;

            CTouchInterface::GetWidgetValue2((CTouchInterface::WidgetIDs)ScriptParams[0], &val0, &val1);

            UpdateCompareFlag(FALSE);

            *(float *)&ScriptParams[0] = val0;
            *(float *)&ScriptParams[1] = val1;
        }
        StoreParameters(2);
        return 0;
    case 2652:
        CollectParameters(2);

        ReadTextLabelFromScript(TextLabel, 8);

        static int currentMissionSlot;
        if (*(float *)&ScriptParams[0] == 0.0f)
        {
            currentMissionSlot = *(float *)&ScriptParams[1];
            currentMissionSlot--;
            numMissions[currentMissionSlot] = 0;
        }
        else
        {
            strncpy(missionLabel[currentMissionSlot][numMissions[currentMissionSlot]], TextLabel, 8);
            numMissions[currentMissionSlot]++;
        }
        return 0;
    case 2653:
        CollectParameters(1);
        {
            float x, y, xscale, yscale;

            bool fReturn =
                CTouchInterface::GetWidgetPosition((CTouchInterface::WidgetIDs)ScriptParams[0], x, y, xscale, yscale);

            if (fReturn == true)
            {
                *(float *)&ScriptParams[0] = x;
                *(float *)&ScriptParams[1] = y;
                *(float *)&ScriptParams[2] = xscale;
                *(float *)&ScriptParams[3] = yscale;
                StoreParameters(4);
            }
            UpdateCompareFlag(fReturn);
        }
        return 0;
    case 2654:
    case 2668:
        CollectParameters(2);

        if (CurrCommand == 2654)
        {
            float val = *(float *)&ScriptParams[1];
            CTouchInterface::SetWidgetValue((CTouchInterface::WidgetIDs)ScriptParams[0], val);
        }
        else
        {
            int val = ScriptParams[1];
            CTouchInterface::SetEquippedItem((CTouchInterface::WidgetIDs)ScriptParams[0], val);
        }
        return 0;
    case 2655:
        CollectParameters(3);
        {
            float val0 = *(float *)&ScriptParams[1];
            float val1 = *(float *)&ScriptParams[2];

            CTouchInterface::SetSliderRange((CTouchInterface::WidgetIDs)ScriptParams[0], val0, val1);
        }
        return 0;
    case 2656:
        CollectParameters(2);
        {
            int flag = ScriptParams[1];
            CTouchInterface::AddWidgetFlag((CTouchInterface::WidgetIDs)ScriptParams[0], flag);
        }
        return 0;
    case 2657:
        CollectParameters(2);
        {
            int flag = ScriptParams[1];
            CTouchInterface::RemoveWidgetFlag((CTouchInterface::WidgetIDs)ScriptParams[0], flag);
        }
        return 0;
    case 2658:
        CollectParameters(2);
        {
            int flag = ScriptParams[1];
            CTouchInterface::AddButtonFlag((CTouchInterface::WidgetIDs)ScriptParams[0], flag);
        }
        return 0;
    case 2659:
        CollectParameters(2);
        {
            int flag = ScriptParams[1];
            CTouchInterface::RemoveButtonFlag((CTouchInterface::WidgetIDs)ScriptParams[0], flag);
        }
        return 0;
    case 2660:
        UpdateCompareFlag(CHID::GetInputType() == HID_INPUT_TYPE_TOUCH);
        return 0;
    case 2662:
        for (UInt16 CharLoop = 0; CharLoop < 128; CharLoop++)
        {
            ScriptDebugLog[CharLoop] = CTheScripts::ReadInt8FromScript(PCPointer);
        }
        return 0;
    case 2661:
        UpdateCompareFlag(!SkipIntroCutscene);
        return 0;
    case 2663:
        CollectParameters(3);
        for (UInt16 CharLoop = 0; CharLoop < 128; CharLoop++)
        {
            ScriptDebugLog[CharLoop] = CTheScripts::ReadInt8FromScript(PCPointer);
        }
        return 0;
    case 2664:
        CollectParameters(3);
        {
            for (UInt16 CharLoop = 0; CharLoop < 128; CharLoop++)
            {
                ScriptDebugLog[CharLoop] = CTheScripts::ReadInt8FromScript(PCPointer);
            }

            float f1 = *(float *)&ScriptParams[0];
            float f2 = *(float *)&ScriptParams[1];
            float f3 = *(float *)&ScriptParams[2];
        }
        return 0;
    case 2665:
    {
        ReadTextLabelFromScript(TextLabel, 8);

        float offsetX;
        WidgetPosition WidgetPos(100.0f, 250.0f, 100.0f, 150.0f);

        if (strcasecmp(TextLabel, "IE09") == 0)
        {
            WidgetPos.m_fOriginY = 244.0f;
            WidgetPos.m_fScaleY = 150.0f;
            CTouchInterface::CreateShopWidget(TextLabel, NULL, 0, WidgetPos, false);
        }
        else
            CTouchInterface::CreateShopWidget(TextLabel, NULL, 0, WidgetPos, true);
    }
        return 0;
    case 2666:
    {
        ReadTextLabelFromScript(TextLabel, 8);
        CollectParameters(1);

        CWidgetListShop *pWidgetListShip = (CWidgetListShop *)CTouchInterface::GetWidget(CTouchInterface::WIDGET_SHOP);
        if (pWidgetListShip)
        {
            char szPrice[256];
            sprintf(szPrice, "%d", ScriptParams[0]);
            pWidgetListShip->AddItem(TextLabel, szPrice);
        }
    }
        return 0;
    case 2667:
        CollectParameters(1);
        CTouchInterface::DeleteWidget((CTouchInterface::WidgetIDs)ScriptParams[0]);
        return 0;
    case 2669:
    case 2680:
    case 2681:
    case 2682:
    case 2683:
    case 2684:
    case 2685:
    case 2686:
    case 2687:
    case 2688:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);

        CollectParameters(1);

        switch (CurrCommand)
        {
        case 2680:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH)
                return 0;
            break;
        case 2681:
            if (CHID::GetInputType() != HID_INPUT_TYPE_JOYPAD && CHID::GetInputType() != HID_INPUT_TYPE_KEYBOARD)
                return 0;
            break;
        case 2682:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH ||
                MobileSettings::Get(MS_TouchLayout) != MobileSettings::TL_CLASSIC)
                return 0;
            break;
        case 2683:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH ||
                MobileSettings::Get(MS_TouchLayout) != MobileSettings::TL_ADAPTED)
                return 0;
            break;
        case 2684:
            if (CHID::GetInputType() != HID_INPUT_TYPE_JOYPAD)
                return 0;
            break;
        case 2685:
            if (CHID::GetInputType() != HID_INPUT_TYPE_KEYBOARD)
                return 0;
            break;
        case 2686:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH || MobileSettings::Get(MS_SteerType) != 0)
                return 0;
            break;
        case 2687:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH || MobileSettings::Get(MS_SteerType) != 1)
                return 0;
            break;
        case 2688:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH || MobileSettings::Get(MS_SteerType) != 2)
                return 0;
            break;
        }

        if (CTheScripts::bDisplayNonMiniGameHelpMessages || bIsThisAMiniGameScript || !CTheScripts::bMiniGameInProgress)
        {
            CHud::SetHelpMessage(TextLabel, pString, false, true, false, ScriptParams[0]);

            if (CTheScripts::bAddNextMessageToPreviousBriefs)
            {
                CMessages::AddToPreviousBriefArray(TextLabel, pString, -1, -1, -1, -1, -1, -1, NULL);
            }
        }
        CTheScripts::bAddNextMessageToPreviousBriefs = TRUE;
        return 0;
    case 2689:
    case 2690:
    case 2691:
    case 2692:
    case 2693:
    case 2694:
    case 2695:
    case 2696:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);

        CollectParameters(1);

        switch (CurrCommand)
        {
        case 2690:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH)
                return 0;
            break;
        case 2691:
            if (CHID::GetInputType() != HID_INPUT_TYPE_JOYPAD && CHID::GetInputType() != HID_INPUT_TYPE_KEYBOARD)
                return 0;
            break;
        case 2692:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH ||
                MobileSettings::Get(MS_TouchLayout) != MobileSettings::TL_CLASSIC)
                return 0;
            break;
        case 2693:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH ||
                MobileSettings::Get(MS_TouchLayout) != MobileSettings::TL_ADAPTED)
                return 0;
            break;
        case 2694:
            if (CHID::GetInputType() != HID_INPUT_TYPE_JOYPAD)
                return 0;
            break;
        case 2695:
            if (CHID::GetInputType() != HID_INPUT_TYPE_KEYBOARD)
                return 0;
            break;
        case 2696:
            if (CHID::GetInputType() != HID_INPUT_TYPE_TOUCH || MobileSettings::Get(MS_SteerType) != 0)
                return 0;
            break;
        }

        if (CTheScripts::bDisplayNonMiniGameHelpMessages || bIsThisAMiniGameScript || !CTheScripts::bMiniGameInProgress)
        {
            CHud::SetHelpMessage(TextLabel, pString, false, false, false, 0);

            if (CTheScripts::bAddNextMessageToPreviousBriefs)
            {
                CMessages::AddToPreviousBriefArray(TextLabel, pString, -1, -1, -1, -1, -1, -1, NULL);
            }
        }
        CTheScripts::bAddNextMessageToPreviousBriefs = TRUE;
        return 0;
    case 2670:
        CollectParameters(1);
        for (UInt16 CharLoop = 0; CharLoop < 128; CharLoop++)
        {
            ScriptDebugLog[CharLoop] = CTheScripts::ReadInt8FromScript(PCPointer);
        }

        CTouchInterface::SetWidgetTexture((CTouchInterface::WidgetIDs)ScriptParams[0], ScriptDebugLog);
        return 0;
    case 2671:
        CollectParameters(1);

        if (ScriptParams[0] != 99)
        {
            missionReplaySetting = 1;
            SaveGameForPause(eCheckpointSave, ScriptName);
        }
        return 0;
    case 2672:
        if (CTheScripts::NumberOfIntroTextLinesThisFrame < 96)
        {
            CollectParameters(2);

            ReadTextLabelFromScript(TextLabel, 8);
            pString = TheText.Get(TextLabel);

            float x = *(float *)&ScriptParams[0];
            float y = *(float *)&ScriptParams[1];
            CollectParameters(1);
            float width = *(float *)&ScriptParams[0];
            float height = 1.0f;

            CorrectAspect(x, y, width, height);

            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtX =
                x / (RsGlobal.screenWidth / 640.0f);
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtY =
                y / (RsGlobal.screenHeight / 448.0f);

            CFont::SetFontStyle(
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextFontStyle);
            CFont::SetScale(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale *
                            (RsGlobal.screenHeight / 448.0f) * 0.5f);
            float fInitialHeight = CFont::GetHeight(false);

            float fLength = CFont::GetStringWidth(TheText.Get(TextLabel), true, false);

            float fAvailableWidth = width;

            if (fLength > fAvailableWidth)
            {
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextXScale =
                    fAvailableWidth / fLength *
                    CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextXScale;
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale =
                    fAvailableWidth / fLength *
                    CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale;
            }

            CFont::SetScale(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale *
                            (RsGlobal.screenHeight / 448.0f) * 0.5f);
            float fHeightDifference = (fInitialHeight - CFont::GetHeight(false)) * 0.5f;
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtY +=
                fHeightDifference;

            strncpy(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextLabel,
                    TextLabel, 8);
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert1 = -1;
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert2 = -1;

            CTheScripts::NumberOfIntroTextLinesThisFrame++;
        }
        return 0;
    case 2673:
        if (CTheScripts::NumberOfIntroTextLinesThisFrame < 96)
        {
            CollectParameters(2);

            ReadTextLabelFromScript(TextLabel, 8);
            pString = TheText.Get(TextLabel);

            float x = *(float *)&ScriptParams[0];
            float y = *(float *)&ScriptParams[1];
            CollectParameters(2);
            float width = *(float *)&ScriptParams[1], height = 1.0f;

            CorrectAspect(x, y, width, height);

            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtX =
                x / (RsGlobal.screenWidth / 640.0f);
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtY =
                y / (RsGlobal.screenHeight / 448.0f);

            strncpy(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextLabel,
                    TextLabel, 8);
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert1 = ScriptParams[0];
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert2 = -1;

            CFont::SetFontStyle(
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextFontStyle);
            CFont::SetScale(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale *
                            (RsGlobal.screenHeight / 448.0f) * 0.5f);
            float fInitialHeight = CFont::GetHeight(false);

            GxtChar TempString[400];
            CMessages::InsertNumberInString(TheText.Get(TextLabel), ScriptParams[0], -1, -1, -1, -1, -1, TempString);
            float fLength = CFont::GetStringWidth(TempString, true, false);

            float fAvailableWidth = width;

            if (fLength > fAvailableWidth)
            {
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextXScale =
                    fAvailableWidth / fLength *
                    CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextXScale;
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale =
                    fAvailableWidth / fLength *
                    CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale;
            }

            CFont::SetScale(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextYScale *
                            (RsGlobal.screenHeight / 448.0f) * 0.5f);
            float fHeightDifference = (fInitialHeight - CFont::GetHeight(false)) * 0.5f;
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtY +=
                fHeightDifference;

            CTheScripts::NumberOfIntroTextLinesThisFrame++;
        }
        return 0;
    case 2674:
        SaveGameForPause(eAutoSave, NULL);
        return 0;
    case 2675:
        CollectParameters(4);
        {
            float val0 = *(float *)&ScriptParams[1];
            float val1 = *(float *)&ScriptParams[2];
            float val2 = *(float *)&ScriptParams[3];

            CTouchInterface::SetWidgetValue3((CTouchInterface::WidgetIDs)ScriptParams[0], val0, val1, val2);
        }
        return 0;
    case 2676:
        CollectParameters(1);
        UpdateCompareFlag(IsGameResuming(ScriptParams[0]));
        return 0;
    case 2677:
        CollectParameters(2);
        {
            int8 MenuIndex = ScriptParams[0];
            int8 ItemIndex = ScriptParams[1];

            LatestCmpFlagResult = CMenuSystem::IsCarColourInGrid(MenuIndex, ItemIndex);
            UpdateCompareFlag(LatestCmpFlagResult);

            ItemIndex = CMenuSystem::FindCarColourFromGrid(MenuIndex, ItemIndex);

            CMenuSystem::SetActiveMenuItem(MenuIndex, ItemIndex);
        }
        return 0;
    case 2678:
        CollectParameters(1);
        UpdateCompareFlag(CHID::Implements((HIDMapping)ScriptParams[0]));
        return 0;
    case 2679:
        CollectParameters(1);

        if (strcmp(ScriptName, "crane2") || !CTheScripts::IsPlayerOnAMission())
        {
            missionReplaySetting = 0;
            IsOddJob = ScriptParams[0];
            SaveGameForPause(eOddjobSave, ScriptName);
        }
        return 0;
    case 2697:
        CollectParameters(3);
        {
            float val0 = *(float *)&ScriptParams[1];
            float val1 = *(float *)&ScriptParams[2];

            CTouchInterface::SetWidgetValue2((CTouchInterface::WidgetIDs)ScriptParams[0], val0, val1);
        }
        return 0;
    case 2698:
        CollectParameters(7);
        {
            float fValue = *(float *)&ScriptParams[6];
            ReadTextLabelFromScript(TextLabel, 8);

            CTouchInterface::SetWidgetInfo((CTouchInterface::WidgetIDs)ScriptParams[0], TextLabel, fValue,
                                           ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4],
                                           ScriptParams[5]);
        }
        return 0;
    case 2699:
        CollectParameters(5);
        ReadTextLabelFromScript(TextLabel, 8);
        ReadTextLabelFromScript(TextLabel1, 8);

        CTouchInterface::SetWidgetInfo2((CTouchInterface::WidgetIDs)ScriptParams[0], ScriptParams[1], ScriptParams[2],
                                        ScriptParams[3], ScriptParams[4], TextLabel, TextLabel1);
        return 0;
    case 2700:
        CStreaming::LoadAllRequestedModels(false);
        return 0;
    case 2701:
        CollectParameters(1);
        UpdateCompareFlag(CHID::IsReleased((HIDMapping)ScriptParams[0]));
        return 0;
    case 2702:
        CollectParameters(1);
        return 0;
    case 2703:
        CWeaponEffects::ClearAllCrosshairs();
        {
            CPlayerPed *pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].pPed;
            pPlayerPed->SetWeaponLockOnTarget(NULL);
        }
        return 0;
    case 2704:
        CollectParameters(1);
        UpdateCompareFlag(CHID::IsPressed((HIDMapping)ScriptParams[0], NULL));
        return 0;
    }
    return -1;
}
