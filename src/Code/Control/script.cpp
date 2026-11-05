#include "script.h"

int DoPrintCmd;

#include "carctrl.h"
#include "cheat.h"
#include "commands.h"
#include "conversations.h"
#include "entryexits.h"
#include "gamelogic.h"
#include "gangwars.h"
#include "garages.h"
#include "pathfind.h"
#include "pickups.h"
#include "record.h"
#include "restart.h"
#include "roadblocks.h"
#include "../Animation/CutsceneMgr.h"
#include "../Audio/AEPedSpeechAudioEntity.h"
#include "../Audio/AudioEngine.h"
#include "../Buildings/IplStore.h"
#include "../Collision/ColStore.h"
#include "../Core/Camera.h"
#include "../Core/Clock.h"
#include "../Core/Entity.h"
#include "../Core/fileMgr.h"
#include "../Core/Fire.h"
#include "../Core/Game.h"
#include "../Core/General.h"
#include "../Core/LoadMonitor.h"
#include "../Core/Pad.h"
#include "../Core/player.h"
#include "../Core/Pools.h"
#include "../Core/Renderer.h"
#include "../Core/Stats.h"
#include "../Core/TimeCycle.h"
#include "../Core/Timer.h"
#include "../Core/user.h"
#include "../Core/Wanted.h"
#include "../Core/World.h"
#include "../Core/zones.h"
#include "../Effects/fxSystem.h"
#include "../Event/Events.h"
#include "../FrontEnd/Frontend.h"
#include "../FrontEnd/HID.h"
#include "../FrontEnd/hud.h"
#include "../FrontEnd/loadingscreen.h"
#include "../FrontEnd/menusystem.h"
#include "../FrontEnd/MobileSettings.h"
#include "../FrontEnd/TouchInterface.h"
#include "../FrontEnd/Widget.h"
#include "../FrontEnd/WidgetHelpText.h"
#include "../FrontEnd/WidgetListShop.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/CivilianPed.h"
#include "../Peds/copped.h"
#include "../Peds/EmergencyPed.h"
#include "../Peds/Ped.h"
#include "../Peds/PedAttractor.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedTaskRecord.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/population.h"
#include "../Renderer/2DEffect.h"
#include "../Renderer/font.h"
#include "../Renderer/pointlights.h"
#include "../Renderer/PostEffects.h"
#include "../Renderer/specialfx.h"
#include "../Renderer/sprite2d.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/weather.h"
#include "../Renderer/zonecull.h"
#include "../RwStuff/TxdStore.h"
#include "../skeleton/skeleton.h"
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
#include "../Vehicles/cargen.h"
#include "../Vehicles/handlingMgr.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/train.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/Weapon.h"
#include "../Weapons/WeaponEffects.h"
#include <stdio.h>
#include <string.h>

// Camera.cpp
extern "C" float gCurDistForCam;
extern "C" bool gAllowScriptedFixedCameraCollision;
// GameState.cpp
extern "C" int AllowMissionReplay;
extern "C" int missionReplaySetting;
extern "C" int IsOddJob;
extern eSaveTypes SaveGameStateType;
bool SaveGameForPause(eSaveTypes state, char *Scriptname);

extern int skipMissionStartCount;
extern bool DoingCheckpointLoad;
extern bool DoMissionCleanup;
void Menu_ShowMissionRetry();

bool UseBigEndianScript;
bool SwapScriptEndian;

int missionRetryScriptIndex;

CRunningScript CTheScripts::ScriptsArray[96];
CRunningScript *CTheScripts::pActiveScripts;
CRunningScript *CTheScripts::pIdleScripts;
UInt8 CTheScripts::ScriptSpace[339000];
Int32 CTheScripts::LocalVariablesForCurrentMission[1024];
CMissionCleanup CTheScripts::MissionCleanUp;
CUpsideDownCarCheck CTheScripts::UpsideDownCars;
CStuckCarCheck CTheScripts::StuckCars;
CScriptsForBrains CTheScripts::ScriptsForBrains;
CScriptResourceManager CTheScripts::ScriptResourceManager;
CStreamedScripts CTheScripts::StreamedScripts;
entity_waiting_for_script_brain CTheScripts::EntitiesWaitingForScriptBrain[150];
UInt32 CTheScripts::OnAMissionFlag;
UInt32 CTheScripts::LastMissionPassedTime;
Int32 CTheScripts::LastRandomPedId;
UsedObjects CTheScripts::UsedObjectArray[395];
UInt16 CTheScripts::NumberOfUsedObjects;
script_sphere_struct CTheScripts::ScriptSphereArray[16];
intro_text_line CTheScripts::IntroTextLines[96];
UInt16 CTheScripts::NumberOfIntroTextLinesThisFrame;
UInt8 CTheScripts::UseTextCommands;
Bool8 CTheScripts::bUseMessageFormatting;
UInt16 CTheScripts::MessageCentre;
UInt16 CTheScripts::MessageWidth;
intro_script_rectangle CTheScripts::IntroRectangles[128];
UInt16 CTheScripts::NumberOfIntroRectanglesThisFrame;
CSprite2d CTheScripts::ScriptSprites[128];
building_swap_struct CTheScripts::BuildingSwapArray[25];
invisibility_setting_struct CTheScripts::InvisibilitySettingArray[20];
Int32 CTheScripts::SuppressedVehicleModels[40];
Int32 CTheScripts::VehicleModelsBlockedByScript[20];
anim_group_attached_to_char CTheScripts::ScriptAttachedAnimGroups[8];
connect_lods_objects CTheScripts::ScriptConnectLodsObjects[10];
Int16 CTheScripts::ScriptsUpdated;
Int16 CTheScripts::CommandsExecuted;
const Bool8 CTheScripts::DbgFlag = false;
Bool8 CTheScripts::StoreVehicleWasRandom;
Int32 CTheScripts::StoreVehicleIndex;
Bool8 CTheScripts::bUsingAMultiScriptFile;
multi_script_struct CTheScripts::MultiScriptArray[200];
UInt32 CTheScripts::MainScriptSize;
UInt32 CTheScripts::LargestMissionScriptSize;
Int16 CTheScripts::NumberOfMissionScripts;
Int16 CTheScripts::NumberOfExclusiveMissionScripts;
UInt32 CTheScripts::LargestNumberOfMissionScriptLocalVariables;
Bool8 CTheScripts::bAlreadyRunningAMissionScript;
UInt8 CTheScripts::FailCurrentMission;
UInt32 CTheScripts::ScriptPickupCycleIndex;
Bool8 CTheScripts::bMiniGameInProgress;
Bool8 CTheScripts::bDisplayNonMiniGameHelpMessages;
Bool8 CTheScripts::bPlayerHasMetDebbieHarry;
UInt8 CTheScripts::RiotIntensity;
Bool8 CTheScripts::bPlayerIsOffTheMap;
UInt8 CTheScripts::RadarZoomValue;
bool8 CTheScripts::RadarShowBlipOnAllLevels;
bool8 CTheScripts::HideAllFrontEndMapBlips;
Bool8 CTheScripts::bDisplayHud;
float CTheScripts::fCameraHeadingWhenPlayerIsAttached;
float CTheScripts::fCameraHeadingStepWhenPlayerIsAttached;
Bool8 CTheScripts::bEnableCraneRaise;
Bool8 CTheScripts::bEnableCraneLower;
Bool8 CTheScripts::bEnableCraneRelease;
EScriptCrossHair CTheScripts::bDrawCrossHair;
Int32 CTheScripts::ForceRandomCarModel;
Bool8 CTheScripts::bAddNextMessageToPreviousBriefs;
Bool8 CTheScripts::bScriptHasFadedOut;
Bool8 CTheScripts::bDrawOddJobTitleBeforeFade;
Bool8 CTheScripts::bDrawSubtitlesBeforeFade;
Int16 CTheScripts::CardStack[312];
Int16 CTheScripts::CardStackPosition;
script_effect_struct CTheScripts::ScriptEffectSystemArray[32];
script_searchlight_struct CTheScripts::ScriptSearchLightArray[8];
UInt16 CTheScripts::NumberOfScriptSearchLights;
script_checkpoint_struct CTheScripts::ScriptCheckpointArray[20];
UInt16 CTheScripts::NumberOfScriptCheckpoints;
script_unique_thing_struct CTheScripts::ScriptSequenceTaskArray[64];
UInt16 CTheScripts::NumberOfEntriesStillToReadForSwitch;
Int32 CTheScripts::ValueToCheckInSwitchStatement;
Bool8 CTheScripts::SwitchDefaultExists;
Int32 CTheScripts::SwitchDefaultAddress;
UInt16 CTheScripts::NumberOfEntriesInSwitchTable;
jump_table_entry CTheScripts::SwitchJumpTable[75];
uint8 CTheScripts::m_nMenuIndex = 0xff;

Int32 ScriptParams[32];

CMissionCleanup::CMissionCleanup()
{
    Init();
}

void CMissionCleanup::Init()
{
    UInt16 loop;

    Count = 0;

    for (loop = 0; loop < 75; loop++)
    {
        cleanup_entities[loop].Type = 0;
        cleanup_entities[loop].Id = 0;
    }
}

cleanup_entity_struct *CMissionCleanup::FindFree()
{
    UInt16 Index = 0;
    cleanup_entity_struct *Curr = cleanup_entities;

    while (Index < 75)
    {
        if (Curr->Type == 0)
        {
            return Curr;
        }
        Curr++;
        Index++;
    }

    return NULL;
}

void CMissionCleanup::CheckIfCollisionHasLoadedForMissionObjects()
{
    UInt16 loop;
    cleanup_entity_struct *Curr;
    CVehicle *pVehicle;
    CPed *pPed;
    CObject *pObject;
    CVector2D EntityPosition2d;

    Curr = cleanup_entities;
    for (loop = 0; loop < 75; loop++, Curr++)
    {
        switch (Curr->Type)
        {
        case CLEANUP_UNUSED:
            break;
        case CLEANUP_CAR:
            pVehicle = CPools::GetVehiclePool().GetAt(Curr->Id);
            if (pVehicle)
            {
                if (pVehicle->m_nFlags.bIsStaticWaitingForCollision)
                {
                    if (CColStore::HasCollisionLoaded(pVehicle->GetPosition(), pVehicle->GetAreaCode()) &&
                        CIplStore::HaveIplsLoaded(pVehicle->GetPosition(), pVehicle->GetAreaCode()))
                    {
                        pVehicle->m_nFlags.bIsStaticWaitingForCollision = false;
                        if (!pVehicle->m_nFlags.bIsStatic)
                        {
                            pVehicle->AddToMovingList();
                        }
                        switch (pVehicle->GetBaseVehicleType())
                        {
                        case VEHICLE_TYPE_CAR:
                        case VEHICLE_TYPE_TRAILER:
                            ((CAutomobile *)pVehicle)->PlaceOnRoadProperly();
                            break;
                        case VEHICLE_TYPE_BIKE:
                            ((CBike *)pVehicle)->PlaceOnRoadProperly();
                            break;
                        }
                    }
                }
            }
            break;
        case CLEANUP_CHAR:
            pPed = CPools::GetPedPool().GetAt(Curr->Id);
            if (pPed)
            {
                if (pPed->m_nFlags.bIsStaticWaitingForCollision)
                {
                    if (CColStore::HasCollisionLoaded(pPed->GetPosition(), pPed->GetAreaCode()) &&
                        CIplStore::HaveIplsLoaded(pPed->GetPosition(), pPed->GetAreaCode()))
                    {
                        pPed->m_nFlags.bIsStaticWaitingForCollision = false;
                        if (!pPed->m_nFlags.bIsStatic)
                        {
                            pPed->AddToMovingList();
                        }
                    }
                }
            }
            break;
        case CLEANUP_OBJECT:
            pObject = CPools::GetObjectPool().GetAt(Curr->Id);
            if (pObject)
            {
                if (pObject->m_nFlags.bIsStaticWaitingForCollision)
                {
                    if (CColStore::HasCollisionLoaded(pObject->GetPosition(), pObject->GetAreaCode()) &&
                        CIplStore::HaveIplsLoaded(pObject->GetPosition(), pObject->GetAreaCode()))
                    {
                        pObject->m_nFlags.bIsStaticWaitingForCollision = false;
                        if (!pObject->m_nFlags.bIsStatic)
                        {
                            pObject->AddToMovingList();
                        }
                    }
                }
            }
            break;
        }
    }
}

void CMissionCleanup::AddEntityToList(Int32 Id, UInt8 Type)
{
    cleanup_entity_struct *Curr = FindFree();

    if (Curr)
    {
        Curr->Id = Id;
        Curr->Type = Type;
        Count++;
    }
}

void CMissionCleanup::RemoveEntityFromList(Int32 Id, UInt8 Type)
{
    UInt16 loop;
    cleanup_entity_struct *Curr;
    CVehicle *pVehicle;
    CPed *pPed;
    CObject *pObject;

    Curr = cleanup_entities;
    for (loop = 0; loop < 75; loop++, Curr++)
    {
        if (Curr->Type == Type && Curr->Id == Id)
        {
            switch (Type)
            {
            case CLEANUP_UNUSED:
                break;
            case CLEANUP_CAR:
                pVehicle = CPools::GetVehiclePool().GetAt(Id);
                if (pVehicle)
                {
                    if (pVehicle->m_nFlags.bIsStaticWaitingForCollision)
                    {
                        pVehicle->m_nFlags.bIsStaticWaitingForCollision = false;
                        if (!pVehicle->m_nFlags.bIsStatic)
                        {
                            pVehicle->AddToMovingList();
                        }
                    }
                }
                break;
            case CLEANUP_CHAR:
                pPed = CPools::GetPedPool().GetAt(Id);
                if (pPed)
                {
                    if (pPed->m_nFlags.bIsStaticWaitingForCollision)
                    {
                        pPed->m_nFlags.bIsStaticWaitingForCollision = false;
                        if (!pPed->m_nFlags.bIsStatic)
                        {
                            pPed->AddToMovingList();
                        }
                    }
                }
                break;
            case CLEANUP_OBJECT:
                pObject = CPools::GetObjectPool().GetAt(Id);
                if (pObject)
                {
                    if (pObject->m_nFlags.bIsStaticWaitingForCollision)
                    {
                        pObject->m_nFlags.bIsStaticWaitingForCollision = false;
                        if (!pObject->m_nFlags.bIsStatic)
                        {
                            pObject->AddToMovingList();
                        }
                    }
                }
                break;
            }
            Curr->Id = 0;
            Curr->Type = 0;
            Count--;
        }
    }
}

void CMissionCleanup::Process()
{
    UInt16 loop;
    cleanup_entity_struct *Curr;
    CVehicle *pVehicle;
    CPed *pPed;
    CObject *pObject;
    CPlayerInfo *pPlayer;
    Int32 PlayersGroup;
    Int32 ActualIndex;
    CTask *pTaskPrimary;
    const char *pShopName;
    int pedtype;

    DoFadeScrewUpCheck();

    CTrain::DisableRandomTrains(false);
    CTrain::ReleaseMissionTrains();

    CPlane::SwitchAmbientPlanes(true);

    CPopulation::PedDensityMultiplier = 1.0f;
    CCarCtrl::CarDensityMultiplier = 1.0f;
    if (CGangWars::bTrainingMission)
    {
        CGangWars::bTrainingMission = false;
        CTheZones::FillZonesWithGangColours(!CGangWars::bGangWarsActive);
    }

    CPopulation::m_AllRandomPedsThisType = -1;

    CGangWars::bCanTriggerGangWarWhenOnAMission = false;
    CGangWars::ClearSpecificZonesToTriggerGangWar();
    CPopulation::m_bDontCreateRandomGangMembers = false;
    CPopulation::m_bOnlyCreateRandomGangMembers = false;
    CPopulation::m_bDontCreateRandomCops = false;
    CGarages::NoResprays = false;
    CGarages::AllRespraysCloseOrOpen(true);
    CCullZones::bMilitaryZonesDisabled = false;

    FindPlayerWanted(-1)->m_fMultiplier = 1.0f;
    CPickups::RemoveMissionPickUps();

    CRoadBlocks::ClearScriptRoadBlocks();

    CStreaming::DisableCopBikes(false);

    g_LoadMonitor.EnableAmbientCrime();
    CObject::bArea51SamSiteDisabled = false;
    CObject::bAircraftCarrierSamSiteDisabled = true;

    ThePaths.ReleaseRequestedNodes();
    ThePaths.UnMarkAllRoadNodesAsDontWander();
    ThePaths.TidyUpNodeSwitchesAfterMission();

    CVehicleRecording::RemoveAllRecordingsThatArentUsed();

    TheCamera.SetWideScreenOff();
    TheCamera.m_ModeForTwoPlayersSeparateCars = CCam::MODE_TWOPLAYER_SEPARATE_CARS;
    TheCamera.m_ModeForTwoPlayersSameCarShootingAllowed = CCam::MODE_TWOPLAYER_IN_CAR_AND_SHOOTING;
    TheCamera.m_ModeForTwoPlayersSameCarShootingNotAllowed = CCam::MODE_BEHINDCAR;
    TheCamera.m_ModeForTwoPlayersNotBothInCar = CCam::MODE_TWOPLAYER;
    TheCamera.m_bDisableFirstPersonInCar = false;
    TheCamera.ForceCinemaCam(false);
    TheCamera.InitialiseScriptableComponents();
    TheCamera.ResetDuckingSystem(NULL);
    gCurDistForCam = 1.0f;
    gAllowScriptedFixedCameraCollision = false;
    CGameLogic::bScriptCoopGameGoingOn = false;

    CTheScripts::bDrawCrossHair = SCRIPT_CROSSHAIR_OFF;
    CSpecialFX::bVideoCam = false;
    CSpecialFX::bLiftCam = false;

    CPostEffects::ScriptResetForEffects();

    CEntryExitManager::DisableAllEntryExits(false);

    if (CGame::currArea == AREA_MAIN_MAP)
    {
        CTimeCycle::StopExtraColour(false);
    }

    for (loop = 0; loop < 4; loop++)
        AudioEngine.ClearMissionAudio(loop);
    AudioEngine.Service();

    CWeather::ReleaseWeather();

    gFireManager.m_nMaxGenerationsAllowed = 99999;

    for (loop = 0; loop < 10; loop++)
        CStreaming::SetMissionDoesntRequireSpecialChar(loop);

    CTheScripts::ClearAllSuppressedCarModels();

    CTheScripts::ForceRandomCarModel = -1;

    CStreaming::EnableStreaming();

    CHud::m_ItemToFlash = -1;
    CHud::bScriptDontDisplayRadar = false;
    CHud::bScriptDontDisplayVehicleName = false;
    CHud::bScriptDontDisplayAreaName = false;
    CHud::bScriptForceDisplayWithCounters = false;

    FrontEndMenuManager.bPauseWhenInWidescreen = false;

    CTheScripts::RadarZoomValue = 0;
    CTheScripts::RadarShowBlipOnAllLevels = false;
    CTheScripts::HideAllFrontEndMapBlips = false;

    C3dMarkers::ForceRender(false);

    CTheScripts::bDisplayHud = true;
    CTheScripts::fCameraHeadingWhenPlayerIsAttached = 0.0f;
    CTheScripts::fCameraHeadingStepWhenPlayerIsAttached = 0.0f;

    CTheScripts::bEnableCraneRaise = true;
    CTheScripts::bEnableCraneLower = true;
    CTheScripts::bEnableCraneRelease = true;

    CUserDisplay::OnscnTimer.FreezeTimers = false;

    CTheScripts::bUseMessageFormatting = false;
    CTheScripts::MessageCentre = 0;
    CTheScripts::MessageWidth = 0;

    CTheScripts::bDrawOddJobTitleBeforeFade = true;
    CTheScripts::bDrawSubtitlesBeforeFade = true;

    pPlayer = &CWorld::Players[0];
    PlayersGroup = pPlayer->pPed->GetPlayerData()->m_PlayerGroup;
    CPedGroups::ms_groups[PlayersGroup].GetGroupIntelligence()->SetDefaultTaskAllocatorType(
        CPedGroupDefaultTaskAllocatorTypes::DEFAULT_TASK_ALLOCATOR_FOLLOW_LIMITED);
    CPedGroups::ms_groups[PlayersGroup].GetGroupIntelligence()->SetGroupDecisionMakerType(
        CDecisionMakerTypes::DEFAULT_DECISION_MAKER);
    CPedGroups::ms_groups[PlayersGroup].GetGroupMembership()->SetMaxSeparation(
        CPedGroupMembership::ms_fPlayerGroupMaxSeparation);
    pPlayer->pPed->GetPlayerData()->m_GroupStuffDisabled = false;
    pPlayer->pPed->ForceGroupToAlwaysFollow(false);
    pPlayer->pPed->ForceGroupToNeverFollow(false);
    pPlayer->pPed->MakePlayerGroupReappear();

    pPlayer->pPed->GetPlayerData()->m_nScriptLimitToGangSize = 99;

    pPlayer->pPed->FireDamageMultiplier = 1.0f;

    pPlayer->PlayerPedData.m_bFadeDrunkenness = true;
    pPlayer->PlayerPedData.m_nDrugLevel = 0;

    pPlayer->pPed->EnablePedSpeech();
    pPlayer->pPed->EnablePedSpeechForScriptSpeech();

    CPad::GetPad(0)->SetDrunkInputDelay(0);
    CPad::GetPad(0)->bApplyBrakes = false;
    CPad::GetPad(0)->bDisablePlayerEnterCar = false;
    CPad::GetPad(0)->bDisablePlayerDuck = false;
    CPad::GetPad(0)->bDisablePlayerFireWeapon = false;
    CPad::GetPad(0)->bDisablePlayerFireWeaponWithL1 = false;
    CPad::GetPad(0)->bDisablePlayerCycleWeapon = false;
    CPad::GetPad(0)->bDisablePlayerJump = false;
    CPad::GetPad(0)->bDisablePlayerDisplayVitalStats = false;
    pPlayer->bCanDoDriveBy = true;

    pTaskPrimary =
        pPlayer->pPed->GetPedIntelligence()->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE);
    if (pTaskPrimary && pTaskPrimary->GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE)
    {
        CTaskComplexUseMobilePhone *pTaskPhone = (CTaskComplexUseMobilePhone *)pTaskPrimary;
        pTaskPhone->Stop(CWorld::Players[0].pPed);
    }

    CVehicle::bDisableRemoteDetonation = false;
    CVehicle::bDisableRemoteDetonationOnContact = false;

    CGameLogic::ClearSkip(true);

    if (CGameLogic::GameState != CGameLogic::GAMESTATE_DEATH && CGameLogic::GameState != CGameLogic::GAMESTATE_ARREST &&
        FindPlayerPed(-1)->GetPedState() != PED_DEAD && FindPlayerPed(-1)->GetPedState() != PED_DIE)
    {
        CRestart::ClearRespawnPointForDurationOfMission();
    }

    CTheScripts::RiotIntensity = 0;

    gFireManager.ClearAllScriptFireFlags();

    CTheScripts::StoreVehicleIndex = -1;
    CTheScripts::StoreVehicleWasRandom = true;

    CTheScripts::UpsideDownCars.Init();
    CTheScripts::StuckCars.Init();

    CStats::bShowUpdateStats = true;

    CEventGunShot::ms_fGunShotSenseRangeForRiot2 = -1.0f;

    CVehicle::ms_forceVehicleLightsOff = false;

    if (!CTheScripts::bMiniGameInProgress)
    {
        if (CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle == NULL)
        {
            TheCamera.Restore();
        }
        CWorld::Players[0].pPed->GetPlayerWanted()->m_PoliceBackOff = false;
        CWorld::Players[0].pPed->GetPlayerWanted()->m_EverybodyBackOff = false;

        CWorld::Players[0].MakePlayerSafe(false, 10000.0f);

        CHud::SetHelpMessage(NULL, NULL, true, false, false, 0);
    }

    Curr = cleanup_entities;
    for (loop = 0; loop < 75; loop++)
    {
        if (Curr->Type != CLEANUP_UNUSED)
        {
            switch (Curr->Type)
            {
            case CLEANUP_CAR:
                pVehicle = CPools::GetVehiclePool().GetAt(Curr->Id);
                if (pVehicle)
                {
                    CTheScripts::CleanUpThisVehicle(pVehicle);
                }
                break;
            case CLEANUP_CHAR:
                pPed = CPools::GetPedPool().GetAt(Curr->Id);
                if (pPed)
                {
                    CTheScripts::CleanUpThisPed(pPed);
                }
                break;
            case CLEANUP_OBJECT:
                pObject = CPools::GetObjectPool().GetAt(Curr->Id);
                if (pObject)
                {
                    CTheScripts::CleanUpThisObject(pObject);
                }
                break;
            case CLEANUP_EFFECT_SYSTEM:
                ActualIndex = CTheScripts::GetActualScriptThingIndex(Curr->Id, 1);
                if (ActualIndex >= 0)
                {
                    if (CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem)
                    {
                        CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem->Kill();
                        CTheScripts::RemoveScriptEffectSystem(Curr->Id);
                    }
                }
                break;
            case CLEANUP_DECISION_MAKER:
                ActualIndex = CTheScripts::GetActualScriptThingIndex(Curr->Id, 7);
                if (ActualIndex >= 0)
                {
                    CDecisionMakerTypesFileLoader::UnloadDecisionMaker(ActualIndex);
                }
                break;
            case CLEANUP_PEDGROUP:
                ActualIndex = CTheScripts::GetActualScriptThingIndex(Curr->Id, 8);
                if (ActualIndex >= 0)
                {
                    CPedGroups::RemoveGroup(ActualIndex);
                }
                break;
            case CLEANUP_SEQUENCE_TASK:
                ActualIndex = CTheScripts::GetActualScriptThingIndex(Curr->Id, 4);
                if (ActualIndex >= 0)
                {
                    CTaskSequences::ms_taskSequence[ActualIndex].SetCanBeEmptied(true);
                    CTaskSequences::ms_bIsOpened[ActualIndex] = false;
                    CTheScripts::ScriptSequenceTaskArray[ActualIndex].bUsed = false;
                }
                break;
            case CLEANUP_ATTRACTOR:
                ActualIndex = CTheScripts::GetActualScriptThingIndex(Curr->Id, 6);
                if (ActualIndex >= 0)
                {
                    CScripted2dEffects::ms_activated[ActualIndex] = false;
                }
                break;
            case CLEANUP_SEARCHLIGHT:
                ActualIndex = CTheScripts::GetActualScriptThingIndex(Curr->Id, 2);
                if (ActualIndex >= 0)
                {
                    CTheScripts::RemoveScriptSearchLight(Curr->Id);
                }
                break;
            case CLEANUP_CHECKPOINT:
                ActualIndex = CTheScripts::GetActualScriptThingIndex(Curr->Id, 3);
                if (ActualIndex >= 0)
                {
                    CTheScripts::RemoveScriptCheckpoint(Curr->Id);
                }
                break;
            case CLEANUP_TEXTURE_DICTIONARY:
                CTheScripts::RemoveScriptTextureDictionary();
                break;
            }
            RemoveEntityFromList(Curr->Id, Curr->Type);
        }
        Curr++;
    }

    for (pedtype = PEDTYPE_PLAYER1; pedtype < PEDTYPE_MISSION1; pedtype++)
    {
        for (int otherpedtype = PEDTYPE_MISSION1; otherpedtype < PEDTYPE_LAST_PEDTYPE; otherpedtype++)
        {
            for (int acquaintancetype = 0; acquaintancetype < MAX_NUM_ACQUAINTANCE_TYPES; acquaintancetype++)
            {
                CPedType::ClearPedTypeAsAcquaintance(acquaintancetype, pedtype, CPedType::GetPedFlag(otherpedtype));
            }
        }
    }

    for (pedtype = PEDTYPE_MISSION1; pedtype < PEDTYPE_LAST_PEDTYPE; pedtype++)
    {
        for (int acquaintancetype = 0; acquaintancetype < MAX_NUM_ACQUAINTANCE_TYPES; acquaintancetype++)
        {
            CPedType::ClearPedTypeAcquaintances(acquaintancetype, pedtype);
        }
    }
}

void CUpsideDownCarCheck::Init()
{
    UInt16 loop;

    for (loop = 0; loop < 6; loop++)
    {
        Cars[loop].CarID = -1;
        Cars[loop].UpsideDownTimer = 0;
    }
}

Bool8 CUpsideDownCarCheck::IsCarUpsideDown(Int32 CarToCheckID)
{
    return IsCarUpsideDown(CPools::GetVehiclePool().GetAt(CarToCheckID));
}

Bool8 CUpsideDownCarCheck::IsCarUpsideDown(const CVehicle *pVehicleToCheck)
{
    uint32 nNumWheelsOnGround = 0;

    if (pVehicleToCheck->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
        nNumWheelsOnGround = ((const CAutomobile *)pVehicleToCheck)->nNoOfContactWheels;
    else if (pVehicleToCheck->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
        nNumWheelsOnGround = ((const CBike *)pVehicleToCheck)->nNoOfContactWheels;

    if ((pVehicleToCheck->GetMatrix().GetUp().z < 0.3f && nNumWheelsOnGround < 4) ||
        pVehicleToCheck->GetMatrix().GetUp().z < 0.0f)
    {
        if (pVehicleToCheck->CanPedStepOutCar(false))
            return true;
    }
    return false;
}

void CUpsideDownCarCheck::UpdateTimers()
{
    UInt16 loop;
    UInt32 TimeStep = CTimer::GetTimeElapsedInMilliseconds();
    CVehicle *pVehicle;

    for (loop = 0; loop < 6; loop++)
    {
        pVehicle = NULL;
        if (Cars[loop].CarID != -1)
            pVehicle = CPools::GetVehiclePool().GetAt(Cars[loop].CarID);

        if (pVehicle)
        {
            if (IsCarUpsideDown(Cars[loop].CarID))
                Cars[loop].UpsideDownTimer += TimeStep;
            else
                Cars[loop].UpsideDownTimer = 0;
        }
        else
        {
            Cars[loop].CarID = -1;
            Cars[loop].UpsideDownTimer = 0;
        }
    }
}

Bool8 CUpsideDownCarCheck::AreAnyCarsUpsideDown()
{
    UInt16 loop;

    for (loop = 0; loop < 6; loop++)
    {
        if (Cars[loop].CarID >= 0)
        {
            if (Cars[loop].UpsideDownTimer > 2000)
                return true;
        }
    }
    return false;
}

void CUpsideDownCarCheck::AddCarToCheck(Int32 NewCarID)
{
    UInt16 loop = 0;

    while (loop < 6 && Cars[loop].CarID >= 0)
        loop++;

    if (loop < 6)
    {
        Cars[loop].CarID = NewCarID;
        Cars[loop].UpsideDownTimer = 0;
    }
}

void CUpsideDownCarCheck::RemoveCarFromCheck(Int32 RemoveCarID)
{
    UInt16 loop;

    for (loop = 0; loop < 6; loop++)
    {
        if (Cars[loop].CarID == RemoveCarID)
        {
            Cars[loop].CarID = -1;
            Cars[loop].UpsideDownTimer = 0;
        }
    }
}

Bool8 CUpsideDownCarCheck::HasCarBeenUpsideDownForAWhile(Int32 CheckCarID)
{
    UInt16 loop;

    for (loop = 0; loop < 6; loop++)
    {
        if (Cars[loop].CarID == CheckCarID)
        {
            if (Cars[loop].UpsideDownTimer > 2000)
                return true;
            return false;
        }
    }
    return false;
}

void CStuckCarCheck::ResetArrayElement(UInt16 Index)
{
    Cars[Index].CarID = -1;
    Cars[Index].LastPos = CVector(-5000.0f, -5000.0f, -5000.0f);
    Cars[Index].LastChecked = -1;
    Cars[Index].StuckRadius = 0.0f;
    Cars[Index].CheckTime = 0;
    Cars[Index].bStuck = false;
    Cars[Index].bWarpCar = false;
    Cars[Index].bWarpIfStuckFlag = false;
    Cars[Index].bWarpIfUpsideDownFlag = false;
    Cars[Index].bWarpIfInWaterFlag = false;
    Cars[Index].NumberOfNodesToCheck = 0;
}

void CStuckCarCheck::Init()
{
    UInt16 loop;

    for (loop = 0; loop < 16; loop++)
        ResetArrayElement(loop);
}

bool CStuckCarCheck::AttemptToWarpVehicle(CVehicle *pVehicle, CVector &NewCoords, float NewHeading)
{
    float fRadiusForOffScreenChecks = 4.0f;
    float MinX, MinY, MinZ;
    float MaxX, MaxY, MaxZ;
    Int16 NumberOfEnts;

    if (TheCamera.IsSphereVisible(NewCoords, fRadiusForOffScreenChecks))
        return false;

    MinX = NewCoords.x - fRadiusForOffScreenChecks;
    MaxX = NewCoords.x + fRadiusForOffScreenChecks;

    MinY = NewCoords.y - fRadiusForOffScreenChecks;
    MaxY = NewCoords.y + fRadiusForOffScreenChecks;

    MinZ = NewCoords.z - fRadiusForOffScreenChecks;
    MaxZ = NewCoords.z + fRadiusForOffScreenChecks;

    CWorld::FindMissionEntitiesIntersectingCube(CVector(MinX, MinY, MinZ), CVector(MaxX, MaxY, MaxZ), &NumberOfEnts, 2,
                                                NULL, true, true, true);

    if (NumberOfEnts != 0)
        return false;

    CCarCtrl::SetCoordsOfScriptCar(pVehicle, NewCoords.x, NewCoords.y, NewCoords.z, true, true);
    pVehicle->SetHeading(NewHeading * PI / 180.0f);
    return true;
}

void CStuckCarCheck::Process()
{
    UInt32 TimeStep = CTimer::GetTimeInMilliseconds();
    UInt32 loop;
    CVehicle *pVehicle;
    CVector DiffVec;
    float DistanceMoved;
    Bool8 bAttemptToWarpThisCarNow;
    CVector NewCoords;
    float NewHeading;
    Bool8 bFound;
    UInt8 ClosestNodeIndex;
    CNodeAddress ResultNode;

    for (loop = 0; loop < 16; loop++)
    {
        if (Cars[loop].CarID >= 0)
        {
            pVehicle = CPools::GetVehiclePool().GetAt(Cars[loop].CarID);

            if (pVehicle)
            {
                if (pVehicle->pDriver)
                {
                    if (TimeStep > Cars[loop].LastChecked + Cars[loop].CheckTime)
                    {
                        const CVector &NewPos = pVehicle->GetPosition();
                        DiffVec = NewPos - Cars[loop].LastPos;
                        DistanceMoved = DiffVec.Magnitude();

                        if (DistanceMoved < Cars[loop].StuckRadius)
                            Cars[loop].bStuck = true;
                        else
                            Cars[loop].bStuck = false;

                        Cars[loop].LastPos = NewPos;
                        Cars[loop].LastChecked = TimeStep;
                    }

                    if (Cars[loop].bWarpCar)
                    {
                        bAttemptToWarpThisCarNow = false;

                        if (Cars[loop].bWarpIfStuckFlag)
                        {
                            if (Cars[loop].bStuck)
                                bAttemptToWarpThisCarNow = true;
                        }

                        if (Cars[loop].bWarpIfUpsideDownFlag)
                        {
                            if (CTheScripts::UpsideDownCars.IsCarUpsideDown(pVehicle))
                                bAttemptToWarpThisCarNow = true;
                        }

                        if (Cars[loop].bWarpIfInWaterFlag)
                        {
                            if (pVehicle->m_nPhysicalFlags.bIsInWater)
                                bAttemptToWarpThisCarNow = true;
                        }

                        if (bAttemptToWarpThisCarNow)
                        {
                            if (!TheCamera.IsSphereVisible(pVehicle->GetBoundCentre(), pVehicle->GetBoundRadius()))
                            {
                                if (Cars[loop].NumberOfNodesToCheck < 0)
                                {
                                    CNodeAddress OldNode, NewNode;

                                    OldNode = pVehicle->AutoPilot.OldNode;
                                    NewNode = pVehicle->AutoPilot.NewNode;

                                    bool bSuccess;
                                    NewCoords =
                                        ThePaths.FindNodeCoorsForScript(OldNode, NewNode, &NewHeading, &bSuccess);

                                    if (bSuccess)
                                    {
                                        AttemptToWarpVehicle(pVehicle, NewCoords, NewHeading);
                                    }
                                }
                                else
                                {
                                    bFound = false;
                                    ClosestNodeIndex = 0;
                                    while (ClosestNodeIndex < Cars[loop].NumberOfNodesToCheck && !bFound)
                                    {
                                        ResultNode = ThePaths.FindNthNodeClosestToCoors(
                                            pVehicle->GetPosition(), 0, 999999.9f, false, true, ClosestNodeIndex, false,
                                            false, NULL);

                                        bool bSuccess;
                                        NewCoords = ThePaths.FindNodeCoorsForScript(ResultNode, &bSuccess);

                                        if (bSuccess)
                                        {
                                            NewHeading = ThePaths.FindNodeOrientationForCarPlacement(ResultNode);

                                            if (AttemptToWarpVehicle(pVehicle, NewCoords, NewHeading))
                                            {
                                                bFound = true;
                                            }
                                            else
                                            {
                                                ClosestNodeIndex++;
                                            }
                                        }
                                        else
                                        {
                                            ClosestNodeIndex++;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                else
                {
                    Cars[loop].LastPos = pVehicle->GetPosition();
                    Cars[loop].LastChecked = TimeStep;
                }
            }
            else
            {
                ResetArrayElement(loop);
            }
        }
    }
}

void CStuckCarCheck::AddCarToCheck(Int32 NewCarID, float StuckRad, UInt32 CheckEvery, Bool8 bWarpCar, Bool8 bStuckFlag,
                                   Bool8 bUpsideDownFlag, Bool8 bInWaterFlag, Int8 NumberOfNodesToCheck)
{
    UInt16 loop;
    CVehicle *pVehicle = CPools::GetVehiclePool().GetAt(NewCarID);

    if (pVehicle == NULL)
        return;

    loop = 0;
    while (loop < 16 && Cars[loop].CarID >= 0)
        loop++;

    if (loop < 16)
    {
        Cars[loop].CarID = NewCarID;
        Cars[loop].LastPos = pVehicle->GetPosition();
        Cars[loop].LastChecked = CTimer::GetTimeInMilliseconds();
        Cars[loop].StuckRadius = StuckRad;
        Cars[loop].CheckTime = CheckEvery;
        Cars[loop].bStuck = false;

        Cars[loop].bWarpCar = bWarpCar;
        Cars[loop].bWarpIfStuckFlag = bStuckFlag;
        Cars[loop].bWarpIfUpsideDownFlag = bUpsideDownFlag;
        Cars[loop].bWarpIfInWaterFlag = bInWaterFlag;
        Cars[loop].NumberOfNodesToCheck = NumberOfNodesToCheck;
    }
}

void CStuckCarCheck::RemoveCarFromCheck(Int32 RemoveCarID)
{
    UInt16 loop;

    for (loop = 0; loop < 16; loop++)
    {
        if (Cars[loop].CarID == RemoveCarID)
            ResetArrayElement(loop);
    }
}

Bool8 CStuckCarCheck::HasCarBeenStuckForAWhile(Int32 CheckCarID)
{
    UInt16 loop;

    for (loop = 0; loop < 16; loop++)
    {
        if (Cars[loop].CarID == CheckCarID)
        {
            if (Cars[loop].bStuck)
                return true;
            return false;
        }
    }
    return false;
}

void CStuckCarCheck::ClearStuckFlagForCar(Int32 CheckCarID)
{
    UInt16 loop;

    for (loop = 0; loop < 16; loop++)
    {
        if (Cars[loop].CarID == CheckCarID)
            Cars[loop].bStuck = false;
    }
}

Bool8 CStuckCarCheck::IsCarInStuckCarArray(Int32 CheckCarID)
{
    UInt16 loop;

    for (loop = 0; loop < 16; loop++)
    {
        if (Cars[loop].CarID == CheckCarID)
            return true;
    }
    return false;
}

Int32 *CRunningScript::GetPointerToLocalVariable(UInt32 VarIndex)
{
    if (ThisMustBeTheOnlyMissionRunning)
    {
        return &CTheScripts::LocalVariablesForCurrentMission[VarIndex];
    }
    else
    {
        return &Locals[VarIndex];
    }
}

Int32 *CRunningScript::GetPointerToLocalArrayElement(UInt32 BaseAddress, UInt16 ElementNumber, UInt8 SizeOfEachElement)
{
    UInt32 VarIndex = BaseAddress + SizeOfEachElement * ElementNumber;

    if (ThisMustBeTheOnlyMissionRunning)
    {
        return &CTheScripts::LocalVariablesForCurrentMission[VarIndex];
    }
    else
    {
        return &Locals[VarIndex];
    }
}

void CRunningScript::ReadArrayInformation(Int32 bUpdatePC, UInt16 *pReturnArrayBaseAddress, Int32 *pReturnArrayIndex)
{
    UInt8 *TempPCPointer = PCPointer;
    UInt16 VarIndex;
    UInt16 ArrayInfo;
    UInt16 TypeOfArrayElements, SizeOfThisArray;
    Int32 *pLocalVariable;

    *pReturnArrayBaseAddress = CTheScripts::ReadUInt16FromScript(TempPCPointer);
    VarIndex = CTheScripts::ReadUInt16FromScript(TempPCPointer);
    ArrayInfo = CTheScripts::ReadUInt16FromScript(TempPCPointer);
    // the negated test puts the global case first and the local one in the branch's false edge, as the original's
    // literal pool order and compare (cmp #-1, ble) need
    if (!(ArrayInfo < 0x8000))
    {
        pLocalVariable = (Int32 *)&CTheScripts::ScriptSpace[VarIndex];
    }
    else
    {
        pLocalVariable = GetPointerToLocalVariable(VarIndex);
    }
    *pReturnArrayIndex = *pLocalVariable;

    if (bUpdatePC)
    {
        PCPointer = TempPCPointer;
    }
}

void CRunningScript::ReadTextLabelFromScript(Char *pStringToFill, UInt8 MaxStringLength)
{
    Int8 ArgType;
    UInt16 VarIndex;
    UInt16 ArrayBaseAddress;
    Int32 ArrayIndex;
    Int16 LengthOfString;
    UInt8 CharLoop;
    Int32 *pLocalVariable;

    ArgType = CTheScripts::ReadInt8FromScript(PCPointer);
    switch (ArgType)
    {
    case ARGLIST_TEXT_LABEL:
        for (CharLoop = 0; CharLoop < 8; CharLoop++)
        {
            pStringToFill[CharLoop] = CTheScripts::ReadInt8FromScript(PCPointer);
        }
        break;
    case ARGLIST_GLOBAL_TEXT_LABEL_VARIABLE:
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        strncpy(pStringToFill, (Char *)&CTheScripts::ScriptSpace[VarIndex], 8);
        break;
    case ARGLIST_LOCAL_TEXT_LABEL_VARIABLE:
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        strncpy(pStringToFill, (Char *)GetPointerToLocalVariable(VarIndex), 8);
        break;
    case ARGLIST_GLOBAL_TEXT_LABEL_ARRAY:
    case ARGLIST_GLOBAL_TEXT_LABEL16_ARRAY:
        ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
        if (ArgType == ARGLIST_GLOBAL_TEXT_LABEL_ARRAY)
        {
            strncpy(pStringToFill, (Char *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 8 * ArrayIndex], 8);
        }
        else
        {
            if (MaxStringLength < 16)
            {
                strncpy(pStringToFill, (Char *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 16 * ArrayIndex],
                        MaxStringLength);
            }
            else
            {
                strncpy(pStringToFill, (Char *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 16 * ArrayIndex], 16);
            }
        }
        break;
    case ARGLIST_LOCAL_TEXT_LABEL_ARRAY:
    case ARGLIST_LOCAL_TEXT_LABEL16_ARRAY:
        ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
        if (ArgType == ARGLIST_LOCAL_TEXT_LABEL_ARRAY)
        {
            pLocalVariable = GetPointerToLocalArrayElement(ArrayBaseAddress, ArrayIndex, 2);
            strncpy(pStringToFill, (Char *)pLocalVariable, 8);
        }
        else
        {
            pLocalVariable = GetPointerToLocalArrayElement(ArrayBaseAddress, ArrayIndex, 4);
            if (MaxStringLength < 16)
            {
                strncpy(pStringToFill, (Char *)pLocalVariable, MaxStringLength);
            }
            else
            {
                strncpy(pStringToFill, (Char *)pLocalVariable, 16);
            }
        }
        break;
    case ARGLIST_LONG_TEXT_LABEL:
        LengthOfString = CTheScripts::ReadInt8FromScript(PCPointer);
        for (CharLoop = 0; CharLoop < LengthOfString; CharLoop++)
        {
            pStringToFill[CharLoop] = CTheScripts::ReadInt8FromScript(PCPointer);
        }
        for (CharLoop = LengthOfString; CharLoop < MaxStringLength; CharLoop++)
        {
            pStringToFill[CharLoop] = 0;
        }
        break;
    case ARGLIST_TEXT_LABEL16:
        if (MaxStringLength < 16)
        {
            for (CharLoop = 0; CharLoop < MaxStringLength; CharLoop++)
            {
                pStringToFill[CharLoop] = CTheScripts::ReadInt8FromScript(PCPointer);
            }
            for (; CharLoop < 16; CharLoop++)
            {
                CTheScripts::ReadInt8FromScript(PCPointer);
            }
        }
        else
        {
            for (CharLoop = 0; CharLoop < 16; CharLoop++)
            {
                pStringToFill[CharLoop] = CTheScripts::ReadInt8FromScript(PCPointer);
            }
        }
        break;
    case ARGLIST_GLOBAL_TEXT_LABEL16_VARIABLE:
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        if (MaxStringLength < 16)
        {
            strncpy(pStringToFill, (Char *)&CTheScripts::ScriptSpace[VarIndex], MaxStringLength);
        }
        else
        {
            strncpy(pStringToFill, (Char *)&CTheScripts::ScriptSpace[VarIndex], 16);
        }
        break;
    case ARGLIST_LOCAL_TEXT_LABEL16_VARIABLE:
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        pLocalVariable = GetPointerToLocalVariable(VarIndex);
        if (MaxStringLength < 16)
        {
            strncpy(pStringToFill, (Char *)pLocalVariable, MaxStringLength);
        }
        else
        {
            strncpy(pStringToFill, (Char *)pLocalVariable, 16);
        }
        break;
    }
}

bool CRunningScript::CanAllowMissionReplay()
{
    bool bAllow = false;

    if (strcmp(ScriptName, "desert5") != 0)
    {
        bAllow = !AllowMissionReplay && missionReplaySetting;
    }

    return bAllow;
}

void CRunningScript::CollectParameters(Int16 Number)
{
    Int8 ArgType;
    UInt16 VarIndex;
    Int32 *pScriptParams = ScriptParams;
    UInt16 ArrayBaseAddress;
    Int32 ArrayIndex;
    Int32 *pLocalVariable;

    while (Number--)
    {
        ArgType = CTheScripts::ReadInt8FromScript(PCPointer);
        switch (ArgType)
        {
        case ARGLIST_VALUE:
            *pScriptParams = CTheScripts::ReadInt32FromScript(PCPointer);
            break;
        case ARGLIST_GLOBAL:
            VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
            *pScriptParams = *(Int32 *)&CTheScripts::ScriptSpace[VarIndex];
            break;
        case ARGLIST_LOCAL:
            VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
            pLocalVariable = GetPointerToLocalVariable(VarIndex);
            *pScriptParams = *pLocalVariable;
            break;
        case ARGLIST_VALUE8:
            *pScriptParams = CTheScripts::ReadInt8FromScript(PCPointer);
            break;
        case ARGLIST_VALUE16:
            *pScriptParams = CTheScripts::ReadInt16FromScript(PCPointer);
            break;
        case ARGLIST_FLOAT:
            *pScriptParams = CTheScripts::ReadInt32FromScript(PCPointer);
            break;
        case ARGLIST_GLOBAL_ARRAY:
            ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
            *pScriptParams = *(Int32 *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 4 * ArrayIndex];
            break;
        case ARGLIST_LOCAL_ARRAY:
            ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
            pLocalVariable = GetPointerToLocalArrayElement(ArrayBaseAddress, ArrayIndex, 1);
            *pScriptParams = *pLocalVariable;
            break;
        }
        pScriptParams++;
    }
}

Int32 CRunningScript::CollectNextParameterWithoutIncreasingPC()
{
    Int8 ArgType;
    UInt16 VarIndex;
    Int32 ArgValue = -1;
    UInt16 ArrayBaseAddress;
    Int32 ArrayIndex;
    Int32 *pLocalVariable;
    UInt8 *TempPCPointer = PCPointer;

    ArgType = CTheScripts::ReadInt8FromScript(PCPointer);
    switch (ArgType)
    {
    case ARGLIST_VALUE:
    case ARGLIST_FLOAT:
        ArgValue = CTheScripts::ReadInt32FromScript(PCPointer);
        break;
    case ARGLIST_GLOBAL:
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        ArgValue = *(Int32 *)&CTheScripts::ScriptSpace[VarIndex];
        break;
    case ARGLIST_LOCAL:
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        pLocalVariable = GetPointerToLocalVariable(VarIndex);
        ArgValue = *pLocalVariable;
        break;
    case ARGLIST_VALUE8:
        ArgValue = CTheScripts::ReadInt8FromScript(PCPointer);
        break;
    case ARGLIST_VALUE16:
        ArgValue = CTheScripts::ReadInt16FromScript(PCPointer);
        break;
    case ARGLIST_GLOBAL_ARRAY:
        ReadArrayInformation(false, &ArrayBaseAddress, &ArrayIndex);
        ArgValue = *(Int32 *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 4 * ArrayIndex];
        break;
    case ARGLIST_LOCAL_ARRAY:
        ReadArrayInformation(false, &ArrayBaseAddress, &ArrayIndex);
        pLocalVariable = GetPointerToLocalArrayElement(ArrayBaseAddress, ArrayIndex, 1);
        ArgValue = *pLocalVariable;
        break;
    }

    PCPointer = TempPCPointer;

    return ArgValue;
}

void CRunningScript::StoreParameters(Int16 Number)
{
    Int16 C;
    Int8 ArgType;
    UInt16 VarIndex;
    UInt16 ArrayBaseAddress;
    Int32 ArrayIndex;
    Int32 *pLocalVariable;

    for (C = 0; C < Number; C++)
    {
        ArgType = CTheScripts::ReadInt8FromScript(PCPointer);
        switch (ArgType)
        {
        // constants can't be stored to (the original's lines 2520-2528 hold no code, an assert here?); listing
        // these cases first gives the original's literal pool order
        case ARGLIST_VALUE:
        case ARGLIST_VALUE8:
        case ARGLIST_VALUE16:
        case ARGLIST_FLOAT:
            break;
        case ARGLIST_GLOBAL:
            VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
            *(Int32 *)&CTheScripts::ScriptSpace[VarIndex] = ScriptParams[C];
            break;
        case ARGLIST_LOCAL:
            VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
            pLocalVariable = GetPointerToLocalVariable(VarIndex);
            *pLocalVariable = ScriptParams[C];
            break;
        case ARGLIST_GLOBAL_ARRAY:
            ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
            *(Int32 *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 4 * ArrayIndex] = ScriptParams[C];
            break;
        case ARGLIST_LOCAL_ARRAY:
            ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
            pLocalVariable = GetPointerToLocalArrayElement(ArrayBaseAddress, ArrayIndex, 1);
            *pLocalVariable = ScriptParams[C];
            break;
        }
    }
}

void CRunningScript::ReadParametersForNewlyStartedScript(CRunningScript *pNewScript)
{
    Int32 *pLocals = pNewScript->Locals;
    Int8 ArgType;
    UInt16 VarIndex;
    UInt16 ArrayBaseAddress;
    Int32 ArrayIndex;
    Int32 *pLocalVariable;

    ArgType = CTheScripts::ReadInt8FromScript(PCPointer);
    while (ArgType != ARGLIST_END)
    {
        switch (ArgType)
        {
        case ARGLIST_VALUE:
            *pLocals = CTheScripts::ReadInt32FromScript(PCPointer);
            break;
        case ARGLIST_GLOBAL:
            VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
            *pLocals = *(Int32 *)&CTheScripts::ScriptSpace[VarIndex];
            break;
        case ARGLIST_LOCAL:
            VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
            pLocalVariable = GetPointerToLocalVariable(VarIndex);
            *pLocals = *pLocalVariable;
            break;
        case ARGLIST_VALUE8:
            *pLocals = CTheScripts::ReadInt8FromScript(PCPointer);
            break;
        case ARGLIST_VALUE16:
            *pLocals = CTheScripts::ReadInt16FromScript(PCPointer);
            break;
        case ARGLIST_FLOAT:
            *pLocals = CTheScripts::ReadInt32FromScript(PCPointer);
            break;
        case ARGLIST_GLOBAL_ARRAY:
            ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
            *pLocals = *(Int32 *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 4 * ArrayIndex];
            break;
        case ARGLIST_LOCAL_ARRAY:
            ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
            pLocalVariable = GetPointerToLocalArrayElement(ArrayBaseAddress, ArrayIndex, 1);
            *pLocals = *pLocalVariable;
            break;
        }
        pLocals++;
        ArgType = CTheScripts::ReadInt8FromScript(PCPointer);
    }
}

void CTheScripts::PrintListSizes()
{
    Int16 Actives = 0;
    Int16 Idles = 0;
    CRunningScript *pNode;

    pNode = pActiveScripts;
    while (pNode)
    {
        Actives++;
        pNode = pNode->pNext;
    }

    pNode = pIdleScripts;
    while (pNode)
    {
        Idles++;
        pNode = pNode->pNext;
    }
}

UInt16 CRunningScript::GetIndexOfGlobalVariable()
{
    Int8 ArgType;
    UInt16 VarIndex;
    UInt16 ArrayBaseAddress;
    Int32 ArrayIndex;

    ArgType = CTheScripts::ReadInt8FromScript(PCPointer);
    switch (ArgType)
    {
    case ARGLIST_GLOBAL:
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        break;
    case ARGLIST_GLOBAL_ARRAY:
        ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
        VarIndex = ArrayBaseAddress + 4 * ArrayIndex;
        break;
    }

    return VarIndex;
}

Int32 *CRunningScript::GetPointerToScriptVariable(UInt8 VariableScope)
{
    Int8 ArgType;
    UInt16 VarIndex;
    UInt16 ArrayBaseAddress;
    Int32 ArrayIndex;
    Int32 *pLocalVariable;

    ArgType = CTheScripts::ReadInt8FromScript(PCPointer);
    switch (ArgType)
    {
    case ARGLIST_GLOBAL:
    case ARGLIST_GLOBAL_TEXT_LABEL_VARIABLE:
    case ARGLIST_GLOBAL_TEXT_LABEL16_VARIABLE:
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        return (Int32 *)&CTheScripts::ScriptSpace[VarIndex];
    case ARGLIST_LOCAL:
    case ARGLIST_LOCAL_TEXT_LABEL_VARIABLE:
    case ARGLIST_LOCAL_TEXT_LABEL16_VARIABLE:
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        pLocalVariable = GetPointerToLocalVariable(VarIndex);
        return pLocalVariable;
    case ARGLIST_GLOBAL_ARRAY:
    case ARGLIST_GLOBAL_TEXT_LABEL_ARRAY:
    case ARGLIST_GLOBAL_TEXT_LABEL16_ARRAY:
        ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
        if (ArgType == ARGLIST_GLOBAL_TEXT_LABEL16_ARRAY)
        {
            return (Int32 *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 16 * ArrayIndex];
        }
        else if (ArgType == ARGLIST_GLOBAL_TEXT_LABEL_ARRAY)
        {
            return (Int32 *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 8 * ArrayIndex];
        }
        else
        {
            return (Int32 *)&CTheScripts::ScriptSpace[ArrayBaseAddress + 4 * ArrayIndex];
        }
    case ARGLIST_LOCAL_ARRAY:
    case ARGLIST_LOCAL_TEXT_LABEL_ARRAY:
    case ARGLIST_LOCAL_TEXT_LABEL16_ARRAY:
        ReadArrayInformation(true, &ArrayBaseAddress, &ArrayIndex);
        if (ArgType == ARGLIST_LOCAL_TEXT_LABEL16_ARRAY)
        {
            pLocalVariable = GetPointerToLocalArrayElement(ArrayBaseAddress, ArrayIndex, 4);
        }
        else if (ArgType == ARGLIST_LOCAL_TEXT_LABEL_ARRAY)
        {
            pLocalVariable = GetPointerToLocalArrayElement(ArrayBaseAddress, ArrayIndex, 2);
        }
        else
        {
            pLocalVariable = GetPointerToLocalArrayElement(ArrayBaseAddress, ArrayIndex, 1);
        }
        return pLocalVariable;
    }

    return NULL;
}

void CRunningScript::Init()
{
    UInt16 loop;

    strcpy(ScriptName, "noname");

    BaseAddressOfThisScript = NULL;

    pNext = pPrevious = NULL;
    for (loop = 0; loop < 8; loop++)
    {
        PCStack[loop] = NULL;
    }
    PCPointer = NULL;
    StackDepth = 0;

    ActivateTime = 0;

    bActive = false;
    CmpFlag = false;
    IsThisAMissionScript = false;
    bIsThisAStreamedScript = false;
    bIsThisAMiniGameScript = false;

    ScriptBrainType = -1;

    for (loop = 0; loop < 42; loop++)
    {
        Locals[loop] = 0;
    }

    AndOrState = 0;
    NotForLatestExpression = false;
    DeatharrestCheckEnabled = true;
    DoneDeatharrest = false;
    EndOfScriptedCutscenePC = 0;

    ThisMustBeTheOnlyMissionRunning = false;
}

void CTheScripts::RemoveScriptTextureDictionary()
{
    UInt16 loop;
    Int32 txdIndex;

    for (loop = 0; loop < 128; loop++)
    {
        ScriptSprites[loop].Delete();
    }

    txdIndex = CTxdStore::FindTxdSlot("script");

    if (txdIndex != -1)
    {
        if (CTxdStore::GetTxd(txdIndex))
        {
            CTxdStore::RemoveTxd(txdIndex);
        }
    }
}

void CTheScripts::DrawScriptSpritesAndRectangles(Bool8 bBeforeFade)
{
    UInt16 loop;
    float CentreX, CentreY, Width, Height;
    float x1, y1, x2, y2, x3, y3, x4, y4;
    float sin_float, cos_float;

    for (loop = 0; loop < 128; loop++)
    {
        if (IntroRectangles[loop].ScriptRectBeforeFade == bBeforeFade)
        {
            switch (IntroRectangles[loop].eWindowType)
            {
            case WINDOW_NONE:
                break;

            case WINDOW_HEADER_AND_TEXT:
                FrontEndMenuManager.DrawWindowedText(IntroRectangles[loop].ScriptRectMinX,
                                                     IntroRectangles[loop].ScriptRectMinY,
                                                     IntroRectangles[loop].ScriptRectMaxX, IntroRectangles[loop].pTitle,
                                                     IntroRectangles[loop].pMessage, IntroRectangles[loop].nAlignment);
                break;

            case WINDOW_HEADER_NO_TEXT:
                FrontEndMenuManager.DrawWindow(
                    CRect(IntroRectangles[loop].ScriptRectMinX, IntroRectangles[loop].ScriptRectMinY,
                          IntroRectangles[loop].ScriptRectMaxX, IntroRectangles[loop].ScriptRectMaxY),
                    IntroRectangles[loop].pTitle, 0, CRGBA(0, 0, 0, 190), IntroRectangles[loop].nSwirl, true);
                break;

            case WINDOW_SOLID_COLOUR:
                CSprite2d::DrawRect(CRect(IntroRectangles[loop].ScriptRectMinX, IntroRectangles[loop].ScriptRectMinY,
                                          IntroRectangles[loop].ScriptRectMaxX, IntroRectangles[loop].ScriptRectMaxY),
                                    IntroRectangles[loop].ScriptRectColour);
                break;

            case WINDOW_SPRITE_NO_ROTATION:
                ScriptSprites[IntroRectangles[loop].ScriptSpriteIndex].Draw(
                    CRect(IntroRectangles[loop].ScriptRectMinX, IntroRectangles[loop].ScriptRectMinY,
                          IntroRectangles[loop].ScriptRectMaxX, IntroRectangles[loop].ScriptRectMaxY),
                    IntroRectangles[loop].ScriptRectColour);
                break;

            case WINDOW_SPRITE_WITH_ROTATION:
                CentreX = (IntroRectangles[loop].ScriptRectMinX + IntroRectangles[loop].ScriptRectMaxX) * 0.5f;
                CentreY = (IntroRectangles[loop].ScriptRectMinY + IntroRectangles[loop].ScriptRectMaxY) * 0.5f;
                Width = CentreX - IntroRectangles[loop].ScriptRectMinX;
                Height = CentreY - IntroRectangles[loop].ScriptRectMinY;

                cos_float = CMaths::Cos(IntroRectangles[loop].ScriptRectRotation);
                sin_float = CMaths::Sin(IntroRectangles[loop].ScriptRectRotation);

                x1 = -Width * cos_float + Height * sin_float;
                y1 = -Width * sin_float - Height * cos_float;
                x1 += CentreX;
                y1 += CentreY;

                x2 = Width * cos_float + Height * sin_float;
                y2 = Width * sin_float - Height * cos_float;
                x2 += CentreX;
                y2 += CentreY;

                x3 = -Width * cos_float - Height * sin_float;
                y3 = -Width * sin_float + Height * cos_float;
                x3 += CentreX;
                y3 += CentreY;

                x4 = Width * cos_float - Height * sin_float;
                y4 = Width * sin_float + Height * cos_float;
                x4 += CentreX;
                y4 += CentreY;

                ScriptSprites[IntroRectangles[loop].ScriptSpriteIndex].Draw(x1, y1, x2, y2, x3, y3, x4, y4,
                                                                            IntroRectangles[loop].ScriptRectColour);
                break;
            }
        }
    }
}

void CTheScripts::Init()
{
    Int32 Counter, Counter2;

    for (Counter = 0; Counter < 339000; Counter++)
    {
        ScriptSpace[Counter] = 0;
    }

    WipeLocalVariableMemoryForMissionScript();

    pActiveScripts = pIdleScripts = NULL;

    for (Counter = 0; Counter < 96; Counter++)
    {
        ScriptsArray[Counter].Init();
        ScriptsArray[Counter].AddScriptToList(&pIdleScripts);
    }

    MissionCleanUp.Init();
    UpsideDownCars.Init();
    StuckCars.Init();

    ScriptsForBrains.Init();

    ScriptResourceManager.Initialise();

    for (Counter = 0; Counter < 150; Counter++)
    {
        EntitiesWaitingForScriptBrain[Counter].pEntity = NULL;
        EntitiesWaitingForScriptBrain[Counter].ScriptBrainIndex = -1;
    }

    if (CGame::bMissionPackGame)
    {
        Int32 SizeRead = 0;

        while (SizeRead < 1 && FrontEndMenuManager.CheckMissionPackValidMenu())
        {
            CFileMgr::SetDirMyDocuments();

            sprintf(gString, "MPACK//MPACK%d//SCR.SCM", CGame::bMissionPackGame);
            u_native gFileId = CFileMgr::OpenFile(gString, "rb");

            if (gFileId)
            {
                SizeRead = CFileMgr::ReadBytes(gFileId, (char *)ScriptSpace, 270000);
                CFileMgr::CloseFile(gFileId);
            }
        }

        if (SizeRead >= 1)
        {
            TheText.Load(false);
        }

        CFileMgr::SetDir("");
    }

    if (!CGame::bMissionPackGame)
    {
        UInt32 fpos = 0;  // unused

        CFileMgr::SetDir("data\\script");
        u_native id = CFileMgr::OpenFile("mainV1.scm", "rb");
        // Folded away (it returns true), but the original lays CheckScriptVersion out right after AddScriptToList,
        // so Init referenced it; where and with which arguments is unconfirmed
        CheckScriptVersion(id, (char *)"mainV1.scm");
        CFileMgr::ReadBytes(id, (char *)ScriptSpace, 270000);
        CFileMgr::CloseFile(id);
    }

    CFileMgr::SetDir("");

    StoreVehicleIndex = -1;
    StoreVehicleWasRandom = true;
    OnAMissionFlag = 0;
    LastMissionPassedTime = -1;
    LastRandomPedId = -1;

    for (Counter = 0; Counter < 395; Counter++)
    {
        for (Counter2 = 0; Counter2 < 24; Counter2++)
        {
            UsedObjectArray[Counter].Name[Counter2] = 0;
        }
        UsedObjectArray[Counter].Index = 0;
    }

    NumberOfUsedObjects = 0;

    ReadObjectNamesFromScript();
    UpdateObjectIndices();

    bAlreadyRunningAMissionScript = false;
    bUsingAMultiScriptFile = true;

    for (Counter = 0; Counter < 200; Counter++)
    {
        MultiScriptArray[Counter].StartOfScriptIndex = 0;
    }

    MainScriptSize = 0;
    LargestMissionScriptSize = 0;
    NumberOfMissionScripts = 0;
    NumberOfExclusiveMissionScripts = 0;
    LargestNumberOfMissionScriptLocalVariables = 0;

    ReadMultiScriptFileOffsetsFromScript();

    if (!CGame::bMissionPackGame)
    {
        StreamedScripts.ReadStreamedScriptData();
    }

    FailCurrentMission = 0;
    ScriptPickupCycleIndex = 0;

    bMiniGameInProgress = false;
    bDisplayNonMiniGameHelpMessages = true;

    bPlayerHasMetDebbieHarry = false;
    RiotIntensity = 0;
    bPlayerIsOffTheMap = false;
    RadarZoomValue = 0;
    RadarShowBlipOnAllLevels = false;
    HideAllFrontEndMapBlips = false;
    bDisplayHud = true;
    fCameraHeadingWhenPlayerIsAttached = 0.0f;
    fCameraHeadingStepWhenPlayerIsAttached = 0.0f;

    bEnableCraneRaise = true;
    bEnableCraneLower = true;
    bEnableCraneRelease = true;

    bDrawCrossHair = SCRIPT_CROSSHAIR_OFF;

    gAllowScriptedFixedCameraCollision = false;

    ForceRandomCarModel = -1;

    bAddNextMessageToPreviousBriefs = true;
    bScriptHasFadedOut = false;

    bDrawOddJobTitleBeforeFade = true;
    bDrawSubtitlesBeforeFade = true;

    for (Counter = 0; Counter < 16; Counter++)
    {
        ScriptSphereArray[Counter].bUsed = false;
        ScriptSphereArray[Counter].ReferenceIndex = 1;
        ScriptSphereArray[Counter].UniqueId = 0;
        ScriptSphereArray[Counter].Centre = CVector(0.0f, 0.0f, 0.0f);
        ScriptSphereArray[Counter].Radius = 0.0f;
    }

    for (Counter = 0; Counter < 96; Counter++)
    {
        IntroTextLines[Counter].ScriptTextXScale = 0.48f;
        IntroTextLines[Counter].ScriptTextYScale = 1.12f;
        IntroTextLines[Counter].ScriptTextColor = CRGBA(225, 225, 225, 255);
        IntroTextLines[Counter].ScriptTextJustify = false;
        IntroTextLines[Counter].ScriptTextRightJustify = false;
        IntroTextLines[Counter].ScriptTextCentre = false;
        IntroTextLines[Counter].ScriptTextBackgrnd = false;
        IntroTextLines[Counter].ScriptTextBackgrndOnlyText = false;
        IntroTextLines[Counter].ScriptTextWrapX = (float)RsGlobal.screenWidth;
        IntroTextLines[Counter].ScriptTextCentreSize = (float)RsGlobal.screenWidth;
        IntroTextLines[Counter].ScriptTextBackgrndColor = CRGBA(128, 128, 128, 128);
        IntroTextLines[Counter].ScriptTextProportional = true;
        IntroTextLines[Counter].ScriptTextDropShadowColour = CRGBA(0, 0, 0, 255);
        IntroTextLines[Counter].ScriptTextDropShadow = 2;
        IntroTextLines[Counter].ScriptTextEdge = 0;
        IntroTextLines[Counter].ScriptTextBeforeFade = false;
        IntroTextLines[Counter].ScriptTextFontStyle = FO_FONT_STYLE_STANDARD;
        IntroTextLines[Counter].ScriptTextAtX = 0.0f;
        IntroTextLines[Counter].ScriptTextAtY = 0.0f;
        for (Counter2 = 0; Counter2 < 8; Counter2++)
        {
            IntroTextLines[Counter].ScriptTextLabel[Counter2] = 0;
        }
        IntroTextLines[Counter].NumberToInsert1 = -1;
        IntroTextLines[Counter].NumberToInsert2 = -1;
    }

    NumberOfIntroTextLinesThisFrame = 0;

    UseTextCommands = 0;

    bUseMessageFormatting = false;
    MessageCentre = 0;
    MessageWidth = 0;

    for (Counter = 0; Counter < 128; Counter++)
    {
        IntroRectangles[Counter].eWindowType = WINDOW_NONE;
        IntroRectangles[Counter].ScriptRectBeforeFade = false;
        IntroRectangles[Counter].ScriptSpriteIndex = -1;
        IntroRectangles[Counter].ScriptRectMinX = 0.0f;
        IntroRectangles[Counter].ScriptRectMinY = 0.0f;
        IntroRectangles[Counter].ScriptRectMaxX = 0.0f;
        IntroRectangles[Counter].ScriptRectMaxY = 0.0f;
        IntroRectangles[Counter].ScriptRectRotation = 0.0f;
        IntroRectangles[Counter].ScriptRectColour = CRGBA(255, 255, 255, 255);
        IntroRectangles[Counter].pTitle[0] = 0;
        IntroRectangles[Counter].nSwirl = SWIRLS_BOTH;
    }

    NumberOfIntroRectanglesThisFrame = 0;

    RemoveScriptTextureDictionary();

    for (Counter = 0; Counter < 25; Counter++)
    {
        BuildingSwapArray[Counter].pBuilding = NULL;
        BuildingSwapArray[Counter].NewModelIndex = -1;
        BuildingSwapArray[Counter].OldModelIndex = -1;
    }

    for (Counter = 0; Counter < 20; Counter++)
    {
        InvisibilitySettingArray[Counter].pEntity = NULL;
    }

    ClearAllSuppressedCarModels();
    ClearAllVehicleModelsBlockedByScript();

    InitialiseAllConnectLodObjects();
    InitialiseSpecialAnimGroupsAttachedToCharModels();

    for (Counter = 0; Counter < 32; Counter++)
    {
        ScriptEffectSystemArray[Counter].bUsed = false;
        ScriptEffectSystemArray[Counter].ReferenceIndex = 1;
        ScriptEffectSystemArray[Counter].pFXSystem = NULL;
    }

    for (Counter = 0; Counter < 8; Counter++)
    {
        ScriptSearchLightArray[Counter].bUsed = false;
        ScriptSearchLightArray[Counter].bClipIfColliding = false;
        ScriptSearchLightArray[Counter].bRenderGroundLight = true;
        ScriptSearchLightArray[Counter].SearchLightState = SEARCHLIGHT_STATIONARY;
        ScriptSearchLightArray[Counter].ReferenceIndex = 1;
        ScriptSearchLightArray[Counter].SearchLightSource.Set(0.0f, 0.0f, 0.0f);
        ScriptSearchLightArray[Counter].SearchLightPointAt.Set(0.0f, 0.0f, 0.0f);
        ScriptSearchLightArray[Counter].Radius = 0.0f;
        ScriptSearchLightArray[Counter].SourceRadius = 0.0f;
        ScriptSearchLightArray[Counter].SearchLightPoint1.Set(0.0f, 0.0f, 0.0f);
        ScriptSearchLightArray[Counter].SearchLightPoint2.Set(0.0f, 0.0f, 0.0f);
        ScriptSearchLightArray[Counter].MoveSpeed = 0.0f;
        ScriptSearchLightArray[Counter].pSearchLightSourceEntity = NULL;
        ScriptSearchLightArray[Counter].pSearchLightTargetEntity = NULL;
        ScriptSearchLightArray[Counter].pSearchLightBase = NULL;
        ScriptSearchLightArray[Counter].pSearchLightHousing = NULL;
        ScriptSearchLightArray[Counter].pSearchLightBulb = NULL;
    }

    NumberOfScriptSearchLights = 0;

    for (Counter = 0; Counter < 20; Counter++)
    {
        ScriptCheckpointArray[Counter].bUsed = false;
        ScriptCheckpointArray[Counter].ReferenceIndex = 1;
        ScriptCheckpointArray[Counter].pCheckpoint = NULL;
    }

    NumberOfScriptCheckpoints = 0;

    for (Counter = 0; Counter < CTaskSequences::MAX_NUM_SEQUENCE_TASKS; Counter++)
    {
        ScriptSequenceTaskArray[Counter].bUsed = false;
        ScriptSequenceTaskArray[Counter].ReferenceIndex = 1;
    }

    CScripted2dEffects::Init();
    CTaskSequences::Init();
    CPedGroups::Init();
    CInformFriendsEventQueue::Init();
    CInformGroupEventQueue::Init();

    CDecisionMakerTypes::GetDecisionMakerTypes();
}

void CTheScripts::WipeLocalVariableMemoryForMissionScript()
{
    UInt32 loop;

    for (loop = 0; loop < 1024; loop++)
    {
        LocalVariablesForCurrentMission[loop] = 0;
    }
}

void CRunningScript::ShutdownThisScript()
{
    Int32 StreamedScriptIndex;
    UInt8 CurrentNumberOfUsers;
    int32 *pLocalVariable;

    bActive = FALSE;
    if (bIsThisAStreamedScript)
    {
        StreamedScriptIndex =
            CTheScripts::StreamedScripts.GetStreamedScriptWithThisStartAddress(BaseAddressOfThisScript);
        CurrentNumberOfUsers = CTheScripts::StreamedScripts.GetNumUsersOfStreamedScript(StreamedScriptIndex);
        CTheScripts::StreamedScripts.SetNumUsersOfStreamedScript(StreamedScriptIndex, CurrentNumberOfUsers - 1);
    }

    switch (ScriptBrainType)
    {
    case 0:
    case 2:
    case 3:
    case 5:
    {
        CPed *pPed;

        pLocalVariable = GetPointerToLocalVariable(0);
        pPed = CPools::GetPedPool().GetAt(*pLocalVariable);
        if (pPed)
        {
            pPed->m_nPedFlags.bHasAScriptBrain = false;
            if (ScriptBrainType == 5)
                CScriptedBrainTaskStore::SetTask(pPed, new CTaskSimpleFinishBrain());
        }
        break;
    }
    case 1:
    case 4:
    {
        CObject *pObject;

        pLocalVariable = GetPointerToLocalVariable(0);
        pObject = CPools::GetObjectPool().GetAt(*pLocalVariable);
        if (pObject)
            pObject->m_nObjectFlags.ScriptBrainStatus = CObject::OBJECT_SCRIPT_BRAIN_NOT_LOADED;
        break;
    }
    }
}

void CRunningScript::RemoveScriptFromList(CRunningScript **ppList)
{
    if (pPrevious)
        pPrevious->pNext = pNext;
    else
        *ppList = pNext;

    if (pNext)
        pNext->pPrevious = pPrevious;
}

void CRunningScript::AddScriptToList(CRunningScript **ppList)
{
    pNext = *ppList;
    pPrevious = NULL;

    if (*ppList)
        (*ppList)->pPrevious = this;

    *ppList = this;
}

CRunningScript *CTheScripts::StartNewScript(UInt8 *pStartPC)
{
    CRunningScript *pNewOne;

    pNewOne = pIdleScripts;
    pNewOne->RemoveScriptFromList(&pIdleScripts);
    pNewOne->Init();
    pNewOne->PCPointer = pStartPC;
    pNewOne->AddScriptToList(&pActiveScripts);
    pNewOne->bActive = TRUE;
    return pNewOne;
}

CRunningScript *CTheScripts::StartNewScript(UInt8 *pStartPC, UInt16 ScriptIndex)
{
    CRunningScript *pNewOne, *pScriptToUse;

    pScriptToUse = &ScriptsArray[ScriptIndex];
    pNewOne = pIdleScripts;
    while (pNewOne && pNewOne != pScriptToUse)
        pNewOne = pNewOne->pNext;

    if (pNewOne)
    {
        pNewOne->RemoveScriptFromList(&pIdleScripts);
        pNewOne->Init();
        pNewOne->PCPointer = pStartPC;
        pNewOne->AddScriptToList(&pActiveScripts);
        pNewOne->bActive = TRUE;
    }
    return pNewOne;
}

UInt16 CTheScripts::GetScriptIndexFromPointer(CRunningScript *pScript)
{
    UInt16 ScriptIndex = pScript - ScriptsArray;

    return ScriptIndex;
}

void CTheScripts::Process()
{
    CRunningScript *pCurrent, *pNextOne;
    UInt32 Timer;
    UInt32 TimeStep;
    UInt16 loop, loop2;

    CommandsExecuted = 0;
    ScriptsUpdated = 0;
    TimeStep = CTimer::GetTimeElapsedInMillisecondsNonClipped();

    UpsideDownCars.UpdateTimers();

    StuckCars.Process();

    MissionCleanUp.CheckIfCollisionHasLoadedForMissionObjects();

    DrawScriptSpheres();

    ProcessAllSearchLights();

    ProcessWaitingForScriptBrainArray();

    if (FailCurrentMission)
        FailCurrentMission--;

    if (UseTextCommands)
    {
        for (loop = 0; loop < 96; loop++)
        {
            IntroTextLines[loop].ScriptTextXScale = 0.48f;
            IntroTextLines[loop].ScriptTextYScale = 1.12f;
            IntroTextLines[loop].ScriptTextColor = CRGBA(225, 225, 225, 255);
            IntroTextLines[loop].ScriptTextJustify = FALSE;
            IntroTextLines[loop].ScriptTextRightJustify = FALSE;
            IntroTextLines[loop].ScriptTextCentre = FALSE;
            IntroTextLines[loop].ScriptTextBackgrnd = FALSE;
            IntroTextLines[loop].ScriptTextBackgrndOnlyText = FALSE;
            IntroTextLines[loop].ScriptTextWrapX = 182.0f;
            IntroTextLines[loop].ScriptTextCentreSize = 640.0f;
            IntroTextLines[loop].ScriptTextBackgrndColor = CRGBA(128, 128, 128, 128);
            IntroTextLines[loop].ScriptTextProportional = TRUE;
            IntroTextLines[loop].ScriptTextDropShadowColour = CRGBA(0, 0, 0, 255);
            IntroTextLines[loop].ScriptTextDropShadow = 2;
            IntroTextLines[loop].ScriptTextEdge = 0;
            IntroTextLines[loop].ScriptTextBeforeFade = FALSE;
            IntroTextLines[loop].ScriptTextFontStyle = FO_FONT_STYLE_STANDARD;
            IntroTextLines[loop].ScriptTextAtX = 0.0f;
            IntroTextLines[loop].ScriptTextAtY = 0.0f;
            for (loop2 = 0; loop2 < 8; loop2++)
                IntroTextLines[loop].ScriptTextLabel[loop2] = 0;
            IntroTextLines[loop].NumberToInsert1 = -1;
            IntroTextLines[loop].NumberToInsert2 = -1;
        }
        NumberOfIntroTextLinesThisFrame = 0;

        for (loop = 0; loop < 128; loop++)
        {
            IntroRectangles[loop].eWindowType = WINDOW_NONE;
            IntroRectangles[loop].ScriptRectBeforeFade = FALSE;
        }
        NumberOfIntroRectanglesThisFrame = 0;

        if (UseTextCommands == 1)
            UseTextCommands = 0;
    }

    Bool8 bBreakOutDueToSingleStep = FALSE;

    static uint32 TimeToWaitTill;
    static bool RestoredHealth;

    switch (AllowMissionReplay)
    {
    case 2:
        TimeToWaitTill = CTimer::GetTimeInMilliseconds() + 4000;
        AllowMissionReplay = 3;
        break;
    case 3:
        if (TimeToWaitTill < CTimer::GetTimeInMilliseconds())
            AllowMissionReplay = 4;
        break;
    case 4:
        AllowMissionReplay = 5;
        Menu_ShowMissionRetry();
        break;
    case 6:
        TimeToWaitTill = CTimer::GetTimeInMilliseconds() + 500;
        AllowMissionReplay = 7;
        RestoredHealth = false;
        break;
    case 7:
        if (!RestoredHealth)
        {
            RestoredHealth = true;
            CPlayerPed *pPlayerPed = FindPlayerPed(-1);
            if (pPlayerPed)
            {
                CPlayerInfo *pPlayer = pPlayerPed->GetPlayerInfoForThisPlayerPed();
                if (pPlayer)
                    pPlayerPed->m_nHealth = pPlayer->MaxHealth;
            }
        }
        AllowMissionReplay = 0;
        return;
    }

    LocalVariablesForCurrentMission[40] += TimeStep;
    LocalVariablesForCurrentMission[41] += TimeStep;

    pCurrent = pActiveScripts;

    CLoadingScreen::NewChunkLoaded();

    while (pCurrent != NULL && !bBreakOutDueToSingleStep)
    {
        ScriptsUpdated++;
        pNextOne = pCurrent->pNext;
        pCurrent->Locals[40] += TimeStep;
        pCurrent->Locals[41] += TimeStep;

        if (pCurrent->IsThisAMissionScript && skipMissionStartCount > 0)
            skipMissionStartCount--;
        else
            pCurrent->Process();

        pCurrent = pNextOne;
        if (pCurrent && !pCurrent->bActive)
            break;
    }

    DoingCheckpointLoad = false;

    CLoadingScreen::NewChunkLoaded();

    CPedPool &pool = CPools::GetPedPool();
    CPed *pPed;
    int32 i = pool.GetSize();
    while (i--)
    {
        pPed = pool.GetSlot(i);
        if (pPed && pPed->GetCharCreatedBy() == MISSION_CHAR)
            pPed->GetPedIntelligence()->RecordEventForScript(CEventTypes::EVENT_NONE, 0);
    }
}

void CTheScripts::StartTestScript()
{
    StartNewScript(ScriptSpace);
}

Bool8 CTheScripts::IsPlayerOnAMission()
{
    if (OnAMissionFlag && *(Int32 *)&ScriptSpace[OnAMissionFlag] == 1)
        return TRUE;

    return FALSE;
}

Bool8 CRunningScript::IsPedDead(CPed *pPed)
{
    if (pPed->GetPedState() == PED_DIE || pPed->GetPedState() == PED_DEAD || pPed->GetPedState() == PED_DIE_BY_STEALTH)
        return TRUE;

    return FALSE;
}

void CRunningScript::GivePedScriptedTask(int32 iPedID, CTask *pTask, int32 CurrCommand)
{
    if (iPedID != -1)
    {
        CPed *pPed = CPools::GetPedPool().GetAt(iPedID);
        CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(pPed);
        CPed *pPedForBrain = NULL;
        if (ScriptBrainType == 0 || ScriptBrainType == 2 || ScriptBrainType == 3 || ScriptBrainType == 5)
        {
            int32 *pLocalVariable = GetPointerToLocalVariable(0);
            pPedForBrain = CPools::GetPedPool().GetAt(*pLocalVariable);
        }

        if (pPed->m_nPedFlags.bHasAScriptBrain && pPedForBrain != pPed)
        {
            delete pTask;
            return;
        }

        if (pPedForBrain && ScriptBrainType == 5)
        {
            if (CScriptedBrainTaskStore::SetTask(pPed, pTask))
            {
                const int iVacantSlot = CPedScriptedTaskRecord::GetVacantSlot();
                CPedScriptedTaskRecord::ms_scriptedTasks[iVacantSlot].SetAsAttractorScriptTask(pPed, CurrCommand,
                                                                                               pTask);
            }
        }
        else if (pPedGroup && !pPed->IsPlayer())
        {
            pPedGroup->GetGroupIntelligence()->SetScriptCommandTask(pPed, *pTask);
            const CTask *pTaskInGroup = pPedGroup->GetGroupIntelligence()->GetTaskScriptCommand(pPed);
            const int iVacantSlot = CPedScriptedTaskRecord::GetVacantSlot();
            CPedScriptedTaskRecord::ms_scriptedTasks[iVacantSlot].SetAsGroupTask(pPed, CurrCommand, pTaskInGroup);
            delete pTask;
        }
        else
        {
            CEventScriptCommand event(TASK_PRIORITY_PRIMARY, pTask, false);
            CEvent *pEvent = pPed->GetPedIntelligence()->AddEvent(event, false);
            if (pEvent)
            {
                const int iVacantSlot = CPedScriptedTaskRecord::GetVacantSlot();
                CPedScriptedTaskRecord::ms_scriptedTasks[iVacantSlot].Set(pPed, CurrCommand,
                                                                          (CEventScriptCommand *)pEvent);
            }
        }
    }
    else
    {
        CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTask);
    }
}

void CRunningScript::UpdatePC(Int32 NewPCValue)
{
    if (NewPCValue < 0)
        PCPointer = BaseAddressOfThisScript - NewPCValue;
    else
        PCPointer = &CTheScripts::ScriptSpace[NewPCValue];
}

Bool8 CRunningScript::Process()
{
    if (EndOfScriptedCutscenePC)
    {
        if (CCutsceneMgr::IsCutsceneSkipButtonBeingPressed() == TRUE)
        {
            CHud::m_BigMessage[BIG_MESSAGE_TITLE][0] = 0;
            UpdatePC(EndOfScriptedCutscenePC);
            EndOfScriptedCutscenePC = 0;
            ActivateTime = 0;
        }
    }

    if (IsThisAMissionScript)
        DoDeatharrestCheck();

    if (ThisMustBeTheOnlyMissionRunning && CTheScripts::FailCurrentMission == 1)
    {
        if (StackDepth > 1)
            StackDepth = 1;

        if (StackDepth == 1)
        {
            StackDepth--;
            PCPointer = PCStack[StackDepth];
        }
    }

    CTheScripts::ReinitialiseSwitchStatementData();

    if (CTimer::GetTimeInMilliseconds() >= ActivateTime)
    {
        while (!ProcessOneCommand())
            ;
    }
    return FALSE;
}

Int8 CRunningScript::ProcessOneCommand()
{
    typedef Int8 (CRunningScript::*ScriptFunction)(Int32);
    static ScriptFunction processCommandFuncs[] = {
        &CRunningScript::ProcessCommands0To99,      &CRunningScript::ProcessCommands100To199,
        &CRunningScript::ProcessCommands200To299,   &CRunningScript::ProcessCommands300To399,
        &CRunningScript::ProcessCommands400To499,   &CRunningScript::ProcessCommands500To599,
        &CRunningScript::ProcessCommands600To699,   &CRunningScript::ProcessCommands700To799,
        &CRunningScript::ProcessCommands800To899,   &CRunningScript::ProcessCommands900To999,
        &CRunningScript::ProcessCommands1000To1099, &CRunningScript::ProcessCommands1100To1199,
        &CRunningScript::ProcessCommands1200To1299, &CRunningScript::ProcessCommands1300To1399,
        &CRunningScript::ProcessCommands1400To1499, &CRunningScript::ProcessCommands1500To1599,
        &CRunningScript::ProcessCommands1600To1699, &CRunningScript::ProcessCommands1700To1799,
        &CRunningScript::ProcessCommands1800To1899, &CRunningScript::ProcessCommands1900To1999,
        &CRunningScript::ProcessCommands2000To2099, &CRunningScript::ProcessCommands2100To2199,
        &CRunningScript::ProcessCommands2200To2299, &CRunningScript::ProcessCommands2300To2399,
        &CRunningScript::ProcessCommands2400To2499, &CRunningScript::ProcessCommands2500To2599,
        &CRunningScript::ProcessCommands2600To2699,
    };
    Int16 CurrentCommand;
    Int8 ReturnValue = -1;

    CTheScripts::CommandsExecuted++;
    CurrentCommand = CTheScripts::ReadInt16FromScript(PCPointer);
    // the command word's top bit negates the condition it tests (UpdateCompareFlag inverts its result)
    NotForLatestExpression = (CurrentCommand & 0x8000) ? TRUE : FALSE;
    CurrentCommand &= 0x7FFF;

    ScriptFunction fn;
    if (CurrentCommand >= 2700)
        fn = &CRunningScript::ProcessCommands2600To2699;
    else
        fn = processCommandFuncs[CurrentCommand / 100];
    return (this->*fn)(CurrentCommand);
}

Int8 CRunningScript::ProcessCommands0To99(Int32 CurrCommand)
{
    Int32 PlayerIndex;
    Bool8 LatestCmpFlagResult;
    CVector TempCoors;
    float NewX, NewY, NewZ;
    Int32 *pGlobalVar, *pGlobalVar2;
    Int32 *pLocalVar, *pLocalVar2;

    switch (CurrCommand)
    {
    case 0:
        return 0;
    case 1:
        CollectParameters(1);
        if (ScriptParams[0] == 1234)
            return 0;
        ActivateTime = CTimer::GetTimeInMilliseconds() + ScriptParams[0];
        return 1;
    case 2:
        CollectParameters(1);
        UpdatePC(ScriptParams[0]);
        return 0;
    case 3:
        CollectParameters(1);
        CamShakeNoPos(&TheCamera, ScriptParams[0] * 0.001f);
        return 0;
    case 4:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pGlobalVar = ScriptParams[0];
        return 0;
    case 5:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pGlobalVar = *(float *)&ScriptParams[0];
        return 0;
    case 6:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pLocalVar = ScriptParams[0];
        return 0;
    case 7:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pLocalVar = *(float *)&ScriptParams[0];
        return 0;
    case 8:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pGlobalVar += ScriptParams[0];
        return 0;
    case 9:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pGlobalVar += *(float *)&ScriptParams[0];
        return 0;
    case 10:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pLocalVar += ScriptParams[0];
        return 0;
    case 11:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pLocalVar += *(float *)&ScriptParams[0];
        return 0;
    case 12:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pGlobalVar -= ScriptParams[0];
        return 0;
    case 13:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pGlobalVar -= *(float *)&ScriptParams[0];
        return 0;
    case 14:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pLocalVar -= ScriptParams[0];
        return 0;
    case 15:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pLocalVar -= *(float *)&ScriptParams[0];
        return 0;
    case 16:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pGlobalVar *= ScriptParams[0];
        return 0;
    case 17:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pGlobalVar *= *(float *)&ScriptParams[0];
        return 0;
    case 18:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pLocalVar *= ScriptParams[0];
        return 0;
    case 19:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pLocalVar *= *(float *)&ScriptParams[0];
        return 0;
    case 20:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pGlobalVar /= ScriptParams[0];
        return 0;
    case 21:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pGlobalVar /= *(float *)&ScriptParams[0];
        return 0;
    case 22:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *pLocalVar /= ScriptParams[0];
        return 0;
    case 23:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pLocalVar /= *(float *)&ScriptParams[0];
        return 0;
    case 24:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*pGlobalVar > ScriptParams[0]);
        return 0;
    case 25:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*pLocalVar > ScriptParams[0]);
        return 0;
    case 26:
        CollectParameters(1);
        pGlobalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(ScriptParams[0] > *pGlobalVar);
        return 0;
    case 27:
        CollectParameters(1);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(ScriptParams[0] > *pLocalVar);
        return 0;
    case 28:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pGlobalVar > *pGlobalVar2);
        return 0;
    case 29:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pLocalVar > *pLocalVar2);
        return 0;
    case 30:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pGlobalVar > *pLocalVar);
        return 0;
    case 31:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pLocalVar > *pGlobalVar);
        return 0;
    case 32:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*(float *)pGlobalVar > *(float *)&ScriptParams[0]);
        return 0;
    case 33:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*(float *)pLocalVar > *(float *)&ScriptParams[0]);
        return 0;
    case 34:
        CollectParameters(1);
        pGlobalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)&ScriptParams[0] > *(float *)pGlobalVar);
        return 0;
    case 35:
        CollectParameters(1);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)&ScriptParams[0] > *(float *)pLocalVar);
        return 0;
    case 36:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pGlobalVar > *(float *)pGlobalVar2);
        return 0;
    case 37:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pLocalVar > *(float *)pLocalVar2);
        return 0;
    case 38:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pGlobalVar > *(float *)pLocalVar);
        return 0;
    case 39:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pLocalVar > *(float *)pGlobalVar);
        return 0;
    case 40:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*pGlobalVar >= ScriptParams[0]);
        return 0;
    case 41:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*pLocalVar >= ScriptParams[0]);
        return 0;
    case 42:
        CollectParameters(1);
        pGlobalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(ScriptParams[0] >= *pGlobalVar);
        return 0;
    case 43:
        CollectParameters(1);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(ScriptParams[0] >= *pLocalVar);
        return 0;
    case 44:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pGlobalVar >= *pGlobalVar2);
        return 0;
    case 45:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pLocalVar >= *pLocalVar2);
        return 0;
    case 46:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pGlobalVar >= *pLocalVar);
        return 0;
    case 47:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pLocalVar >= *pGlobalVar);
        return 0;
    case 48:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*(float *)pGlobalVar >= *(float *)&ScriptParams[0]);
        return 0;
    case 49:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*(float *)pLocalVar >= *(float *)&ScriptParams[0]);
        return 0;
    case 50:
        CollectParameters(1);
        pGlobalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)&ScriptParams[0] >= *(float *)pGlobalVar);
        return 0;
    case 51:
        CollectParameters(1);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)&ScriptParams[0] >= *(float *)pLocalVar);
        return 0;
    case 52:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pGlobalVar >= *(float *)pGlobalVar2);
        return 0;
    case 53:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pLocalVar >= *(float *)pLocalVar2);
        return 0;
    case 54:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pGlobalVar >= *(float *)pLocalVar);
        return 0;
    case 55:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pLocalVar >= *(float *)pGlobalVar);
        return 0;
    case 56:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*pGlobalVar == ScriptParams[0]);
        return 0;
    case 57:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*pLocalVar == ScriptParams[0]);
        return 0;
    case 58:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pGlobalVar == *pGlobalVar2);
        return 0;
    case 59:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pLocalVar == *pLocalVar2);
        return 0;
    case 60:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*pGlobalVar == *pLocalVar);
        return 0;
    case 66:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*(float *)pGlobalVar == *(float *)&ScriptParams[0]);
        return 0;
    case 67:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*(float *)pLocalVar == *(float *)&ScriptParams[0]);
        return 0;
    case 68:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pGlobalVar == *(float *)pGlobalVar2);
        return 0;
    case 69:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pLocalVar == *(float *)pLocalVar2);
        return 0;
    case 70:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*(float *)pGlobalVar == *(float *)pLocalVar);
        return 0;
    case 77:
        CollectParameters(1);
        if (!CmpFlag)
            UpdatePC(ScriptParams[0]);
        return 0;
    case 78:
        if (ThisMustBeTheOnlyMissionRunning)
            CTheScripts::bAlreadyRunningAMissionScript = FALSE;
        RemoveScriptFromList(&CTheScripts::pActiveScripts);
        AddScriptToList(&CTheScripts::pIdleScripts);
        ShutdownThisScript();
        if (ThisMustBeTheOnlyMissionRunning && strcmp(ScriptName, "catalin"))
        {
            CPlayerInfo &pi = CWorld::Players[CWorld::PlayerInFocus];
            if (pi.pPed->GetPedState() != PED_DEAD && pi.PlayerState == 0 && !DoneDeatharrest)
            {
                if (!AllowMissionReplay && missionReplaySetting)
                    SaveGameForPause(eTeminateSave, NULL);
            }
            if (DoMissionCleanup)
            {
                DoMissionCleanup = false;
                CTheScripts::MissionCleanUp.Process();
            }
            IsOddJob = 0;
        }
        return 1;
    case 79:
    {
        CRunningScript *pNewOne;
        Int32 NewScriptStartIndex;

        CollectParameters(1);
        NewScriptStartIndex = ScriptParams[0];
        pNewOne = CTheScripts::StartNewScript(&CTheScripts::ScriptSpace[NewScriptStartIndex]);
        ReadParametersForNewlyStartedScript(pNewOne);
        return 0;
    }
    case 80:
        CollectParameters(1);
        PCStack[StackDepth++] = PCPointer;
        UpdatePC(ScriptParams[0]);
        return 0;
    case 81:
        PCPointer = PCStack[--StackDepth];
        return 0;
    case 82:
        CollectParameters(6);
        return 0;
    case 83:
        CollectParameters(4);
        PlayerIndex = ScriptParams[0];
        if (!CStreaming::HasModelLoaded(0))
        {
            CStreaming::RequestSpecialModel(0, "player",
                                            STRFLAG_DONTDELETE | STRFLAG_FORCE_LOAD | STRFLAG_PRIORITY_LOAD);
            CStreaming::LoadAllRequestedModels(true);
        }
        CPlayerPed::SetupPlayerPed(PlayerIndex);
        CWorld::Players[PlayerIndex].pPed->SetCharCreatedBy(MISSION_CHAR);
        CPlayerPed::DeactivatePlayerPed(PlayerIndex);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        NewZ += CWorld::Players[PlayerIndex].pPed->GetDistanceFromCentreOfMassToBaseOfModel();
        CWorld::Players[PlayerIndex].pPed->SetPosition(NewX, NewY, NewZ);
        TempCoors = CVector(NewX, NewY, NewZ);
        CTheScripts::ClearSpaceForMissionEntity(TempCoors, CWorld::Players[PlayerIndex].pPed);
        CPlayerPed::ReactivatePlayerPed(PlayerIndex);
        ScriptParams[0] = PlayerIndex;
        StoreParameters(1);
        CWorld::Players[PlayerIndex].pPed->GetPedIntelligence()->AddTaskDefault(new CTaskSimplePlayerOnFoot(), false);
        return 0;
    case 88:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *pGlobalVar += *pGlobalVar2;
        return 0;
    case 89:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar += *(float *)pGlobalVar2;
        return 0;
    case 90:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *pLocalVar += *pLocalVar2;
        return 0;
    case 91:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *(float *)pLocalVar += *(float *)pLocalVar2;
        return 0;
    case 92:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *pLocalVar += *pGlobalVar;
        return 0;
    case 93:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *(float *)pLocalVar += *(float *)pGlobalVar;
        return 0;
    case 94:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *pGlobalVar += *pLocalVar;
        return 0;
    case 95:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar += *(float *)pLocalVar;
        return 0;
    case 96:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *pGlobalVar -= *pGlobalVar2;
        return 0;
    case 97:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar -= *(float *)pGlobalVar2;
        return 0;
    case 98:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *pLocalVar -= *pLocalVar2;
        return 0;
    case 99:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *(float *)pLocalVar -= *(float *)pLocalVar2;
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands100To199(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CPed *pPed;
    CVehicle *pVehicle;
    CVector TempCoors;
    GxtChar *pString;
    Char TextLabel[10];
    CVehicle *pNewVehicle;
    float NewX, NewY, NewZ;
    float CentreZ;
    Int32 *pGlobalVar, *pGlobalVar2;
    Int32 *pLocalVar, *pLocalVar2;

    switch (CurrCommand)
    {
    case 100:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *pGlobalVar -= *pGlobalVar2;
        return 0;
    case 101:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar -= *(float *)pGlobalVar2;
        return 0;
    case 102:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *pLocalVar -= *pLocalVar2;
        return 0;
    case 103:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *(float *)pLocalVar -= *(float *)pLocalVar2;
        return 0;
    case 104:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *pGlobalVar *= *pGlobalVar2;
        return 0;
    case 105:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar *= *(float *)pGlobalVar2;
        return 0;
    case 106:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *pLocalVar *= *pLocalVar2;
        return 0;
    case 107:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *(float *)pLocalVar *= *(float *)pLocalVar2;
        return 0;
    case 108:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *pGlobalVar *= *pLocalVar;
        return 0;
    case 109:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar *= *(float *)pLocalVar;
        return 0;
    case 110:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *pLocalVar *= *pGlobalVar;
        return 0;
    case 111:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *(float *)pLocalVar *= *(float *)pGlobalVar;
        return 0;
    case 112:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *pGlobalVar /= *pGlobalVar2;
        return 0;
    case 113:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar /= *(float *)pGlobalVar2;
        return 0;
    case 114:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        if (*pLocalVar2 != 0)
            *pLocalVar /= *pLocalVar2;
        return 0;
    case 115:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *(float *)pLocalVar /= *(float *)pLocalVar2;
        return 0;
    case 116:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *pGlobalVar /= *pLocalVar;
        return 0;
    case 117:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar /= *(float *)pLocalVar;
        return 0;
    case 118:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *pLocalVar /= *pGlobalVar;
        return 0;
    case 119:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *(float *)pLocalVar /= *(float *)pGlobalVar;
        return 0;
    case 120:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pGlobalVar += *(float *)&ScriptParams[0] * CTimer::GetTimeStep();
        return 0;
    case 121:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pLocalVar += *(float *)&ScriptParams[0] * CTimer::GetTimeStep();
        return 0;
    case 122:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar += *(float *)pGlobalVar2 * CTimer::GetTimeStep();
        return 0;
    case 123:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *(float *)pLocalVar += *(float *)pLocalVar2 * CTimer::GetTimeStep();
        return 0;
    case 124:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *(float *)pLocalVar += *(float *)pGlobalVar * CTimer::GetTimeStep();
        return 0;
    case 125:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar += *(float *)pLocalVar * CTimer::GetTimeStep();
        return 0;
    case 126:
        pGlobalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pGlobalVar -= *(float *)&ScriptParams[0] * CTimer::GetTimeStep();
        return 0;
    case 127:
        pLocalVar = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *(float *)pLocalVar -= *(float *)&ScriptParams[0] * CTimer::GetTimeStep();
        return 0;
    case 128:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar -= *(float *)pGlobalVar2 * CTimer::GetTimeStep();
        return 0;
    case 129:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *(float *)pLocalVar -= *(float *)pLocalVar2 * CTimer::GetTimeStep();
        return 0;
    case 130:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *(float *)pLocalVar -= *(float *)pGlobalVar * CTimer::GetTimeStep();
        return 0;
    case 131:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar -= *(float *)pLocalVar * CTimer::GetTimeStep();
        return 0;
    case 132:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *pGlobalVar = *pGlobalVar2;
        return 0;
    case 133:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *pGlobalVar = *pGlobalVar2;
        return 0;
    case 134:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *pLocalVar = *pLocalVar2;
        return 0;
    case 135:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *pLocalVar = *pLocalVar2;
        return 0;
    case 136:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *pLocalVar = *pGlobalVar;
        return 0;
    case 137:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *pLocalVar = *pGlobalVar;
        return 0;
    case 138:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *pGlobalVar = *pLocalVar;
        return 0;
    case 139:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *pGlobalVar = *pLocalVar;
        return 0;
    case 140:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *pGlobalVar = (Int32) * (float *)pGlobalVar2;
        return 0;
    case 141:
        pGlobalVar = GetPointerToScriptVariable(0);
        pGlobalVar2 = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar = (float)*pGlobalVar2;
        return 0;
    case 142:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *pLocalVar = (Int32) * (float *)pGlobalVar;
        return 0;
    case 143:
        pLocalVar = GetPointerToScriptVariable(0);
        pGlobalVar = GetPointerToScriptVariable(0);
        *(float *)pLocalVar = (float)*pGlobalVar;
        return 0;
    case 144:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *pGlobalVar = (Int32) * (float *)pLocalVar;
        return 0;
    case 145:
        pGlobalVar = GetPointerToScriptVariable(0);
        pLocalVar = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar = (float)*pLocalVar;
        return 0;
    case 146:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *pLocalVar = (Int32) * (float *)pLocalVar2;
        return 0;
    case 147:
        pLocalVar = GetPointerToScriptVariable(0);
        pLocalVar2 = GetPointerToScriptVariable(0);
        *(float *)pLocalVar = (float)*pLocalVar2;
        return 0;
    case 148:
        pGlobalVar = GetPointerToScriptVariable(0);
        *pGlobalVar = ABS(*pGlobalVar);
        return 0;
    case 149:
        pLocalVar = GetPointerToScriptVariable(0);
        *pLocalVar = ABS(*pLocalVar);
        return 0;
    case 150:
        pGlobalVar = GetPointerToScriptVariable(0);
        *(float *)pGlobalVar = ABS(*(float *)pGlobalVar);
        return 0;
    case 151:
        pLocalVar = GetPointerToScriptVariable(0);
        *(float *)pLocalVar = ABS(*(float *)pLocalVar);
        return 0;
    case 152:
        pGlobalVar = GetPointerToScriptVariable(0);
        CGeneral::GetRandomNumber();
        CGeneral::GetRandomNumber();
        CGeneral::GetRandomNumber();
        *(float *)pGlobalVar = CGeneral::GetRandomNumber() / 65536.0f;
        return 0;
    case 153:
        pGlobalVar = GetPointerToScriptVariable(0);
        *pGlobalVar = CGeneral::GetRandomNumber();
        return 0;
    case 154:
        CollectParameters(5);
        GetCorrectPedModelIndexForEmergencyServiceType(ScriptParams[0], &ScriptParams[1]);
        if (ScriptParams[0] == PEDTYPE_COP)
            pPed = new CCopPed((eCopType)ScriptParams[1]);
        else if (ScriptParams[0] == PEDTYPE_MEDIC || ScriptParams[0] == PEDTYPE_FIRE)
            pPed = new CEmergencyPed(ScriptParams[0], ScriptParams[1]);
        else
            pPed = new CCivilianPed((ePedType)ScriptParams[0], ScriptParams[1]);
        pPed->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
        pPed->SetCharCreatedBy(MISSION_CHAR);
        pPed->m_nPedFlags.bAllowMedicsToReviveMe = false;
        NewX = *(float *)&ScriptParams[2];
        NewY = *(float *)&ScriptParams[3];
        NewZ = *(float *)&ScriptParams[4];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        NewZ += 1.0f;
        TempCoors = CVector(NewX, NewY, NewZ);
        pPed->SetPosition(TempCoors);
        pPed->SetOrientation(0.0f, 0.0f, 0.0f);
        CTheScripts::ClearSpaceForMissionEntity(TempCoors, pPed);
        if (IsThisAMissionScript)
            pPed->m_nFlags.bIsStaticWaitingForCollision = true;
        CWorld::Add(pPed);
        CPopulation::ms_nTotalMissionPeds++;
        ScriptParams[0] = CPools::GetPedPool().GetIndex(pPed);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    case 155:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        CTheScripts::RemoveThisPed(pPed);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    case 160:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
            TempCoors = pPed->m_pMyVehicle->GetPosition();
        else
            TempCoors = pPed->GetPosition();
        *(float *)&ScriptParams[0] = TempCoors.x;
        *(float *)&ScriptParams[1] = TempCoors.y;
        *(float *)&ScriptParams[2] = TempCoors.z;
        StoreParameters(3);
        return 0;
    case 161:
        CollectParameters(4);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        SetCharCoordinates(pPed, NewX, NewY, NewZ, true, true);
        return 0;
    case 163:
        CollectParameters(6);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bInVehicle)
            pVehicle = pPed->m_pMyVehicle;
        else
            pVehicle = NULL;
        if (pVehicle)
            LatestCmpFlagResult =
                pVehicle->IsWithinArea(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                       *(float *)&ScriptParams[3], *(float *)&ScriptParams[4]) != FALSE;
        else
            LatestCmpFlagResult = pPed->IsWithinArea(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                                     *(float *)&ScriptParams[3], *(float *)&ScriptParams[4]) != FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        if (ScriptParams[5])
            CTheScripts::HighlightImportantArea((UInt32)(u_native)this + (u_native)PCPointer,
                                                *(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                                *(float *)&ScriptParams[3], *(float *)&ScriptParams[4], -100.0f);
        return 0;
    case 164:
        CollectParameters(8);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bInVehicle)
            pVehicle = pPed->m_pMyVehicle;
        else
            pVehicle = NULL;
        if (pVehicle)
            LatestCmpFlagResult =
                pVehicle->IsWithinArea(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                       *(float *)&ScriptParams[3], *(float *)&ScriptParams[4],
                                       *(float *)&ScriptParams[5], *(float *)&ScriptParams[6]) != FALSE;
        else
            LatestCmpFlagResult = pPed->IsWithinArea(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                                     *(float *)&ScriptParams[3], *(float *)&ScriptParams[4],
                                                     *(float *)&ScriptParams[5], *(float *)&ScriptParams[6]) != FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        if (ScriptParams[7])
        {
            CentreZ = (*(float *)&ScriptParams[3] + *(float *)&ScriptParams[6]) * 0.5f;
            CTheScripts::HighlightImportantArea((UInt32)(u_native)this + (u_native)PCPointer,
                                                *(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                                *(float *)&ScriptParams[4], *(float *)&ScriptParams[5], CentreZ);
        }
        return 0;
    case 165:
        CollectParameters(4);
        if (SaveGameStateType == eStartmissionSave && !CStreaming::HasModelLoaded(ScriptParams[0]))
        {
            CStreaming::RequestModel(ScriptParams[0], STRFLAG_FORCE_LOAD);
            CStreaming::LoadAllRequestedModels(false);
        }
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        pNewVehicle = CCarCtrl::CreateCarForScript(ScriptParams[0], CVector(NewX, NewY, NewZ), IsThisAMissionScript);
        ScriptParams[0] = CPools::GetVehiclePool().GetIndex(pNewVehicle);
        StoreParameters(1);
        return 0;
    case 166:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle)
        {
            CWorld::Remove(pVehicle);
            CWorld::RemoveReferencesToDeletedObject(pVehicle);
            delete pVehicle;
        }
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR);
        return 0;
    case 167:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        NewZ += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
        if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, CVector(NewX, NewY, NewZ), false, false))
            pVehicle->AutoPilot.SetMission(MISSION_GOTOCOORDINATES_STRAIGHTLINE);
        else
            pVehicle->AutoPilot.SetMission(MISSION_GOTOCOORDINATES);
        pVehicle->SetStatus(STATUS_PHYSICS);
        pVehicle->SetEngineOn(true);
        pVehicle->AutoPilot.CruiseSpeed = MAX(pVehicle->AutoPilot.CruiseSpeed, 1);
        pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
        return 0;
    case 168:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CCarCtrl::JoinCarWithRoadSystem(pVehicle);
        pVehicle->AutoPilot.SetMission(MISSION_CRUISE);
        pVehicle->SetEngineOn(true);
        pVehicle->AutoPilot.CruiseSpeed = MAX(pVehicle->AutoPilot.CruiseSpeed, 1);
        pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
        return 0;
    case 169:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->AutoPilot.SetMission(MISSION_NONE);
        return 0;
    case 170:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        TempCoors = pVehicle->GetPosition();
        *(float *)&ScriptParams[0] = TempCoors.x;
        *(float *)&ScriptParams[1] = TempCoors.y;
        *(float *)&ScriptParams[2] = TempCoors.z;
        StoreParameters(3);
        return 0;
    case 171:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        CCarCtrl::SetCoordsOfScriptCar(pVehicle, NewX, NewY, NewZ, false, true);
        return 0;
    case 173:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->AutoPilot.CruiseSpeed = *(float *)&ScriptParams[1];
        pVehicle->AutoPilot.CruiseSpeed =
            MIN((float)pVehicle->AutoPilot.CruiseSpeed, pVehicle->pHandling->Transmission.m_fMaxFlatVelocity * 60.0f);
        return 0;
    case 174:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->AutoPilot.DrivingMode = ScriptParams[1];
        return 0;
    case 175:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->AutoPilot.SetMission(ScriptParams[1]);
        pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
        pVehicle->SetEngineOn(true);
        return 0;
    case 176:
        CollectParameters(6);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle->IsWithinArea(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3],
                                   *(float *)&ScriptParams[4]))
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        if (ScriptParams[5])
            CTheScripts::HighlightImportantArea((UInt32)(u_native)this + (u_native)PCPointer,
                                                *(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                                *(float *)&ScriptParams[3], *(float *)&ScriptParams[4], -100.0f);
        return 0;
    case 177:
        CollectParameters(8);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle->IsWithinArea(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3],
                                   *(float *)&ScriptParams[4], *(float *)&ScriptParams[5], *(float *)&ScriptParams[6]))
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        if (ScriptParams[7])
        {
            CentreZ = (*(float *)&ScriptParams[3] + *(float *)&ScriptParams[6]) * 0.5f;
            CTheScripts::HighlightImportantArea((UInt32)(u_native)this + (u_native)PCPointer,
                                                *(float *)&ScriptParams[1], *(float *)&ScriptParams[2],
                                                *(float *)&ScriptParams[4], *(float *)&ScriptParams[5], CentreZ);
        }
        return 0;
    case 186:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        if (!strcmp(TextLabel, "M_FAIL"))
        {
            if (CanAllowMissionReplay())
                AllowMissionReplay = 2;
        }
        if (!strcmp(ScriptName, "mtbiker") && !strcmp(TextLabel, "RACES_8"))
            AllowMissionReplay = 2;
        CollectParameters(2);
        CMessages::AddBigMessage(pString, ScriptParams[0], ScriptParams[1] - 1);
        return 0;
    case 187:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(2);
        if (!strcmp(TextLabel, "DES9_42"))
        {
            if (CanAllowMissionReplay())
                AllowMissionReplay = 2;
        }
        if (!strcmp(TextLabel, "WUZ1_DA") || !strcmp(TextLabel, "GAR2_10"))
            CPad::GetPad(0)->bRegainControl = true;
        // "~z~" lines are subtitles: shown only when they're switched on
        if (!pString || pString[0] != '~' || pString[1] != 'z' || pString[2] != '~' ||
            MobileSettings::Get(MS_Subtitles))
            CMessages::AddMessage(TextLabel, pString, ScriptParams[0], ScriptParams[1],
                                  CTheScripts::bAddNextMessageToPreviousBriefs != FALSE);
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 188:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(2);
        // "~z~" lines are subtitles: shown only when they're switched on
        if (!pString || pString[0] != '~' || pString[1] != 'z' || pString[2] != '~' ||
            MobileSettings::Get(MS_Subtitles))
            CMessages::AddMessageJumpQ(TextLabel, pString, ScriptParams[0], ScriptParams[1],
                                       CTheScripts::bAddNextMessageToPreviousBriefs != FALSE);
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 190:
        CMessages::ClearMessages(false);
        return 0;
    case 191:
        ScriptParams[0] = CClock::GetGameClockHours();
        ScriptParams[1] = CClock::GetGameClockMinutes();
        StoreParameters(2);
        return 0;
    case 192:
        CollectParameters(2);
        CClock::SetGameClock(ScriptParams[0], ScriptParams[1], 0);
        return 0;
    case 193:
        CollectParameters(2);
        ScriptParams[0] = CClock::GetGameClockMinutesUntil(ScriptParams[0], ScriptParams[1]);
        StoreParameters(1);
        return 0;
    case 194:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        if (TheCamera.IsSphereVisible(CVector(NewX, NewY, NewZ), *(float *)&ScriptParams[3]))
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 195:
        return 0;
    case 196:
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands200To299(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CVehicle *pVehicle;
    CVehicle *pVehicle2;
    CPlayerInfo *pPlayer;
    CVector TempCoors;
    CPed *pPed;
    CObject *pObj;
    Int16 ButtonState;
    float NewX, NewY, NewZ;
    Int32 ArrayIndex;
    Int32 NewStoreVehicleIndex;
    CVehicle *pOldStoreVehicle;

    switch (CurrCommand)
    {
    case 214:
        CollectParameters(1);
        AndOrState = ScriptParams[0];
        if (AndOrState == 0)
        {
            CmpFlag = FALSE;
        }
        else if (AndOrState >= 1 && AndOrState <= 8)
        {
            CmpFlag = TRUE;
            AndOrState += 1;
        }
        else if (AndOrState >= 21 && AndOrState <= 28)
        {
            CmpFlag = FALSE;
            AndOrState += 1;
        }
        return 0;
    case 215:
    {
        CRunningScript *pNewOne;

        CollectParameters(1);
        pNewOne = CTheScripts::StartNewScript(&CTheScripts::ScriptSpace[ScriptParams[0]]);
        return 0;
    }
    case 216:
        if (IsThisAMissionScript)
        {
            CTheScripts::MissionCleanUp.Process();
        }
        return 0;
    case 217:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bInVehicle)
            pVehicle = pPed->m_pMyVehicle;
        else
            pVehicle = NULL;
        NewStoreVehicleIndex = CPools::GetVehiclePool().GetIndex(pVehicle);
        if (NewStoreVehicleIndex != CTheScripts::StoreVehicleIndex)
        {
            if (IsThisAMissionScript)
            {
                pOldStoreVehicle = CPools::GetVehiclePool().GetAt(CTheScripts::StoreVehicleIndex);
                if (pOldStoreVehicle)
                {
                    CCarCtrl::RemoveFromInterestingVehicleList(pOldStoreVehicle);
                    if (pOldStoreVehicle->GetVehicleCreatedBy() == MISSION_VEHICLE &&
                        CTheScripts::StoreVehicleWasRandom)
                    {
                        pOldStoreVehicle->SetVehicleCreatedBy(RANDOM_VEHICLE, false);
                        pOldStoreVehicle->m_nVehicleFlags.bIsLocked = false;
                        CTheScripts::MissionCleanUp.RemoveEntityFromList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
                    }
                }
                CTheScripts::StoreVehicleIndex = NewStoreVehicleIndex;
                switch (pVehicle->GetVehicleCreatedBy())
                {
                case RANDOM_VEHICLE:
                    pVehicle->SetVehicleCreatedBy(MISSION_VEHICLE, false);
                    CTheScripts::StoreVehicleWasRandom = TRUE;
                    CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
                    break;
                case PARKED_VEHICLE:
                    pVehicle->SetVehicleCreatedBy(MISSION_VEHICLE, false);
                    CTheScripts::StoreVehicleWasRandom = TRUE;
                    CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
                    break;
                case MISSION_VEHICLE:
                case PERMANENT_VEHICLE:
                    CTheScripts::StoreVehicleWasRandom = FALSE;
                    break;
                }
            }
        }
        ScriptParams[0] = CTheScripts::StoreVehicleIndex;
        StoreParameters(1);
        return 0;
    case 219:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        if (pPed->m_nPedFlags.bInVehicle)
            pVehicle2 = pPed->m_pMyVehicle;
        else
            pVehicle2 = NULL;
        if (pVehicle2 && pVehicle2 == pVehicle)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 221:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bInVehicle)
            pVehicle = pPed->m_pMyVehicle;
        else
            pVehicle = NULL;
        if (pVehicle && pVehicle->GetModelIndex() == ScriptParams[1])
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 223:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 225:
        CollectParameters(2);
        if (GetPadState(ScriptParams[0], ScriptParams[1]) && !CPad::GetPad(0)->JustOutOfFrontEnd)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 226:
        CollectParameters(2);
        ButtonState = GetPadState(ScriptParams[0], ScriptParams[1]);
        ScriptParams[0] = ButtonState;
        StoreParameters(1);
        return 0;
    case 236:
    case 237:
    case 238:
    case 239:
    case 240:
    case 241:
        LocateCharCommand(CurrCommand);
        return 0;
    case 242:
    case 243:
    case 244:
        LocateCharCharCommand(CurrCommand);
        return 0;
    case 254:
    case 255:
    case 256:
    case 257:
    case 258:
    case 259:
        LocateCharCommand(CurrCommand);
        return 0;
    case 260:
    case 261:
    case 262:
        LocateCharCharCommand(CurrCommand);
        return 0;
    case 263:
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
        NewZ += pObject->GetDistanceFromCentreOfMassToBaseOfModel();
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
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_OBJECT);
        return 0;
    }
    case 264:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (pObj)
        {
            CWorld::Remove(pObj);
            CWorld::RemoveReferencesToDeletedObject(pObj);
            delete pObj;
        }
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
        return 0;
    case 265:
        CollectParameters(2);
        CWorld::Players[ScriptParams[0]].Score += ScriptParams[1];
        return 0;
    case 266:
    {
        Int32 PlayerScore;

        CollectParameters(2);
        PlayerScore = CWorld::Players[ScriptParams[0]].Score;
        UpdateCompareFlag(PlayerScore > ScriptParams[1]);
        return 0;
    }
    case 267:
        CollectParameters(1);
        ScriptParams[0] = CWorld::Players[ScriptParams[0]].Score;
        StoreParameters(1);
        return 0;
    case 268:
        return 0;
    case 269:
        CollectParameters(2);
        CWorld::Players[ScriptParams[0]].pPed->SetWantedLevel(ScriptParams[1]);
        return 0;
    case 270:
        CollectParameters(2);
        CWorld::Players[ScriptParams[0]].pPed->SetWantedLevelNoDrop(ScriptParams[1]);
        return 0;
    case 271:
        CollectParameters(2);
        UpdateCompareFlag(FindPlayerWanted(ScriptParams[0])->m_WantedLevel > ScriptParams[1]);
        return 0;
    case 272:
        CollectParameters(1);
        CWorld::Players[ScriptParams[0]].pPed->SetWantedLevel(0);
        return 0;
    case 273:
        CollectParameters(1);
        DeatharrestCheckEnabled = (ScriptParams[0] == 1);
        return 0;
    case 274:
        UpdateCompareFlag(DoneDeatharrest != FALSE);
        return 0;
    case 276:
        CollectParameters(3);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->GrantAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
        return 0;
    case 279:
        CollectParameters(1);
        UpdateCompareFlag(CWorld::Players[ScriptParams[0]].PlayerState == 1);
        return 0;
    case 280:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed)
        {
            if (IsPedDead(pPed))
                LatestCmpFlagResult = TRUE;
            else
                LatestCmpFlagResult = FALSE;
        }
        else
            LatestCmpFlagResult = TRUE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 281:
        CollectParameters(1);
        LatestCmpFlagResult = TRUE;
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle)
        {
            if (pVehicle->GetStatus() != STATUS_WRECKED)
                LatestCmpFlagResult = pVehicle->m_nVehicleFlags.bIsDrowning;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 290:
        CollectParameters(1);
        if (CWorld::Players[ScriptParams[0]].pPed->GetPedState() == PED_DRIVING)
            LatestCmpFlagResult = CPad::GetPad(ScriptParams[0])->GetHorn(true);
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 297:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        GetCorrectPedModelIndexForEmergencyServiceType(ScriptParams[1], &ScriptParams[2]);
        if (ScriptParams[1] == PEDTYPE_COP)
            pPed = new CCopPed((eCopType)ScriptParams[2]);
        else if (ScriptParams[1] == PEDTYPE_MEDIC || ScriptParams[1] == PEDTYPE_FIRE)
            pPed = new CEmergencyPed(ScriptParams[1], ScriptParams[2]);
        else
            pPed = new CCivilianPed((ePedType)ScriptParams[1], ScriptParams[2]);
        pPed->SetCharCreatedBy(MISSION_CHAR);
        pPed->m_nPedFlags.bAllowMedicsToReviveMe = false;
        {
            CTaskSimpleCarSetPedInAsDriver task(pVehicle, NULL);
            task.SetIsWarpingPedIntoCar();
            task.ProcessPed(pPed);
        }
        CWorld::Add(pPed);
        CPopulation::ms_nTotalMissionPeds++;
        ScriptParams[0] = CPools::GetPedPool().GetIndex(pPed);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    }
    return -1;
}

void CRunningScript::SetCharCoordinates(CPed *pPed, float NewX, float NewY, float NewZ, bool bWarpGang, bool bOffset)
{
    CVehicle *pVehicle;

    if (pPed->m_nPedFlags.bInVehicle)
        pVehicle = pPed->m_pMyVehicle;
    else
        pVehicle = NULL;

    if (NewZ <= -100.0f)
        NewZ = CWorld::FindGroundZForCoord(NewX, NewY);

    if (pVehicle)
    {
        NewZ += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
        // Three identical cases: the compares are all on the switch's line, and the line table has a 13-line gap
        // up to ClearSpaceForMissionEntity; BOAT first gives the original's compare order
        switch (pVehicle->GetBaseVehicleType())
        {
        case VEHICLE_TYPE_BOAT:
            pVehicle->Teleport(CVector(NewX, NewY, NewZ), false);
            break;
        case VEHICLE_TYPE_BIKE:
            pVehicle->Teleport(CVector(NewX, NewY, NewZ), false);
            break;
        default:
            pVehicle->Teleport(CVector(NewX, NewY, NewZ), false);
            break;
        }

        CTheScripts::ClearSpaceForMissionEntity(CVector(NewX, NewY, NewZ), pVehicle);
    }
    else
    {
        if (bOffset == TRUE)
            NewZ += pPed->GetDistanceFromCentreOfMassToBaseOfModel();
        CTheScripts::ClearSpaceForMissionEntity(CVector(NewX, NewY, NewZ), pPed);

        CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(pPed);
        if (pPedGroup && pPedGroup->GetGroupMembership()->IsLeader(pPed) == TRUE && bWarpGang == TRUE)
            pPedGroup->Teleport(CVector(NewX, NewY, NewZ));
        else
            pPed->Teleport(CVector(NewX, NewY, NewZ), false);
    }
}

void CRunningScript::GetCorrectPedModelIndexForEmergencyServiceType(Int32 PedType, Int32 *pPedModelIndex)
{
    switch (*pPedModelIndex)
    {
    case 280:
    case 281:
    case 282:
    case 284:
        if (PedType == PEDTYPE_COP)
            *pPedModelIndex = 0;
        break;
    case 285:
        if (PedType == PEDTYPE_COP)
            *pPedModelIndex = 2;
        break;
    case 286:
        if (PedType == PEDTYPE_COP)
            *pPedModelIndex = 4;
        break;
    case 287:
        if (PedType == PEDTYPE_COP)
            *pPedModelIndex = 5;
        break;
    case 283:
        if (PedType == PEDTYPE_COP)
            *pPedModelIndex = 7;
        break;
    }
}

bool CTheScripts::CheckScriptVersion(u_native nFileID, char *strFileName)
{
    return true;
}

bool CTheScripts::CheckStreamedScriptVersion(RwStream *pStream, char *strFileName)
{
    return true;
}

void CMissionCleanup::DoFadeScrewUpCheck()
{
    CPlayerInfo *pPlayer;

    if (CTheScripts::bScriptHasFadedOut)
    {
        CTheScripts::bScriptHasFadedOut = false;

        pPlayer = &CWorld::Players[0];
        if (pPlayer->PlayerState != 1 && pPlayer->PlayerState != 2)
        {
            TheCamera.Fade(0.5f, CCamera::FADE_IN);
            CPad::GetPad(0)->EnableControlsScript();
        }
    }
}

char *CTheScripts::CurrentMissionName()
{
    if (pActiveScripts)
    {
        CRunningScript *script = pActiveScripts;
        bool found = false;

        while (script && !found)
        {
            if (script->IsThisAMissionScript && strcmp(script->ScriptName, "noname") != 0)
            {
                found = true;
                return script->ScriptName;
            }
            script = script->pNext;
        }
    }

    return (char *)"";
}
