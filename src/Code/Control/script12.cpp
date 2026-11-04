#include "script.h"
#include "conversations.h"
#include "entryexits.h"
#include "gamelogic.h"
#include "gangwars.h"
#include "restart.h"
#include "shopping.h"
#include "tag.h"
#include "../Animation/AnimManager.h"
#include "../Animation/CutsceneMgr.h"
#include "../Clothes/clothes.h"
#include "../Core/General.h"
#include "../Core/Pools.h"
#include "../Core/Stats.h"
#include "../Core/TimeCycle.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Core/zones.h"
#include "../Effects/fx.h"
#include "../Event/Events.h"
#include "../FrontEnd/Radar.h"
#include "../FrontEnd/menusystem.h"
#include "../Maths/Maths.h"
#include "../Maths/Vector2D.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/PopCycle.h"
#include "../Peds/copped.h"
#include "../Peds/population.h"
#include "../Renderer/PostEffects.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/specialfx.h"
#include "../Core/Fire.h"
#include "../Effects/fxManager.h"
#include "../FrontEnd/hud.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskPlayer.h"
#include "../Task/TaskSecondary.h"
#include "../Vehicles/train.h"
#include "record.h"
#include "../Task/TaskTypes.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/DamageMgr.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/Vehicle.h"
#include "../skeleton/skeleton.h"
#include "darkel.h"
#include "garages.h"
#include "pathfind.h"
#include "pickups.h"
#include "../Audio/AudioEngine.h"
#include "../Audio/audiozones.h"
#include "../Core/Camera.h"
#include "../Core/Pad.h"
#include "../Effects/fxSystem.h"
#include "../Effects/fxUtils.h"
#include "../FrontEnd/TouchInterface.h"
#include "../FrontEnd/WidgetHelpText.h"
#include "../FrontEnd/hud_colour.h"
#include "../Peds/PedAttractor.h"
#include "../Renderer/weather.h"
#include "../Vehicles/WaterLevel.h"
#include "../Weapons/explosion.h"
#include "../Core/ModelIndices.h"
#include <string.h>
#include <utility>

bool IsVecIn2dAngledArea(CVector &vecPos, float TargetX1, float TargetY1, float TargetX2, float TargetY2,
                         float DistanceFrom1To4);
bool IsVecIn3dAngledArea(CVector &vecPos, float TargetX1, float TargetY1, float TargetZ1, float TargetX2,
                         float TargetY2, float TargetZ2, float DistanceFrom1To4);

void CTheScripts::InitialiseSpecialAnimGroup(UInt16 ArrayIndex)
{
    ScriptAttachedAnimGroups[ArrayIndex].CharModelIndex = -1;
    ScriptAttachedAnimGroups[ArrayIndex].AnimGroupName[0] = 0;
}

void CTheScripts::InitialiseSpecialAnimGroupsAttachedToCharModels()
{
    for (UInt16 loop = 0; loop < 8; loop++)
        InitialiseSpecialAnimGroup(loop);
}

void CTheScripts::AddToListOfSpecialAnimGroupsAttachedToCharModels(Int32 modelId, Char *pAnimGroupName)
{
    int32 free_index = -1, loop;

    for (loop = 0; loop < 8; loop++)
    {
        if (ScriptAttachedAnimGroups[loop].CharModelIndex == modelId)
        {
            if (strcmp(ScriptAttachedAnimGroups[loop].AnimGroupName, pAnimGroupName) == 0)
                return;
        }
        else if (ScriptAttachedAnimGroups[loop].CharModelIndex == -1)
            free_index = loop;
    }

    if (free_index != -1)
    {
        ScriptAttachedAnimGroups[free_index].CharModelIndex = modelId;
        strcpy(ScriptAttachedAnimGroups[free_index].AnimGroupName, pAnimGroupName);
    }
}

Bool8 CTheScripts::ScriptAttachAnimGroupToCharModel(Int32 PedModelIndex, Char *pAnimGroupName)
{
    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(PedModelIndex);
    int32 index1 = pModelInfo->GetAnimFileIndex();
    int32 index2 = CAnimManager::GetAnimationBlockIndex(pAnimGroupName);

    if (index1 == index2)
        return FALSE;

    pModelInfo->SetAnimFile(pAnimGroupName);
    pModelInfo->ConvertAnimFileIndex();
    return TRUE;
}

Int8 CRunningScript::ProcessCommands2200To2299(Int32 CurrCommand)
{
    CPed *pPed;
    Bool8 LatestCmpFlagResult;
    float NewX, NewY, NewZ;
    float fRadius, fHeading;
    CVector CentreVec, TempVec, VecDiff;
    CVehicle *pVehicle;
    CPlayerInfo *pPlayer;

    float temp_float;
    Char TextLabel[10];
    Char TextLabel1[10];
    Char TextLabel2[10];
    Char LongTextLabel[16];

    Int32 iPedID;
    Int32 ModelIndex, ArrayIndex;
    Int32 *pGlobalVar;
    Int32 *pLocalVar;

    Char ScriptBrainName[10];

    CTask *pTask;

    Int32 RowIndex, ColumnIndex, MenuIndex;

    Char AnimName[24], ModelName[10];

    switch (CurrCommand)
    {
    case 2200:
        CollectParameters(3);
        if (ScriptParams[0])
            CTheScripts::bEnableCraneRaise = TRUE;
        else
            CTheScripts::bEnableCraneRaise = FALSE;
        if (ScriptParams[1])
            CTheScripts::bEnableCraneLower = TRUE;
        else
            CTheScripts::bEnableCraneLower = FALSE;
        if (ScriptParams[2])
            CTheScripts::bEnableCraneRelease = TRUE;
        else
            CTheScripts::bEnableCraneRelease = FALSE;
        return 0;
    case 2201:
        return 0;
    case 2202:
        return 0;
    case 2203:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(CConversations::IsPlayerInPositionForConversation(pPed, false));
        return 0;
    case 2204:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            CConversations::EnableConversation(pPed, true);
        else
            CConversations::EnableConversation(pPed, false);
        return 0;
    case 2205:
        return 0;
    case 2206:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        CentreVec = CVector(NewX, NewY, NewZ);
        fRadius = *(float *)&ScriptParams[3];
        {
            int32 PedPoolIndex = CPools::GetPedPool().GetSize();
            int32 RandomPedIndex = -1;
            int32 ClosestDistance = 9999;
            while (PedPoolIndex--)
            {
                pPed = CPools::GetPedPool().GetSlot(PedPoolIndex);
                if (pPed)
                {
                    if (pPed->GetCharCreatedBy() == RANDOM_CHAR && !pPed->m_nFlags.bRemoveFromWorld &&
                        !pPed->m_nPedFlags.bFadeOut && !IsPedDead(pPed))
                    {
                        if (((CPedModelInfo *)CModelInfo::GetModelInfo(pPed->GetModelIndex()))->GetFlag(0))
                        {
                            if (CPedGroups::GetPedsGroup(pPed) == NULL)
                            {
                                TempVec = pPed->GetPosition();
                                float Distance = (TempVec - CentreVec).Magnitude();
                                if (Distance < fRadius && Distance < ClosestDistance)
                                {
                                    RandomPedIndex = CPools::GetPedPool().GetIndex(pPed);
                                    ClosestDistance = Distance;
                                }
                            }
                        }
                    }
                }
            }
            if (RandomPedIndex >= 0)
            {
                pPed = CPools::GetPedPool().GetAt(RandomPedIndex);
                pPed->SetCharCreatedBy(MISSION_CHAR);
                CPopulation::ms_nTotalMissionPeds++;
                if (IsThisAMissionScript)
                    CTheScripts::MissionCleanUp.AddEntityToList(RandomPedIndex, CLEANUP_CHAR);
            }
            ScriptParams[0] = RandomPedIndex;
        }
        StoreParameters(1);
        return 0;
    case 2207:
        CollectParameters(1);
        ScriptParams[0] = CPools::GetPedPool().GetAt(ScriptParams[0])->GetPedType();
        StoreParameters(1);
        return 0;
    case 2208:
        CollectParameters(6);
        iPedID = ScriptParams[0];
        fRadius = *(float *)&ScriptParams[1];
        ModelIndex = ScriptParams[2];
        NewX = *(float *)&ScriptParams[3];
        NewY = *(float *)&ScriptParams[4];
        NewZ = *(float *)&ScriptParams[5];
        ReadTextLabelFromScript(ScriptBrainName, 8);
        {
            CVector vPos;
            if (iPedID == -1)
            {
                vPos = CVector(NewX, NewY, NewZ);
                pPed = NULL;
            }
            else
            {
                pPed = CPools::GetPedPool().GetAt(iPedID);
                vPos = pPed->GetPosition();
            }

            C2dEffect *pEffectToAvoid = NULL;
            if (pPed)
                pEffectToAvoid = pPed->GetPedIntelligence()->GetEffectInUse();

            if (ModelIndex == 0)
                ModelIndex = -1;
            else if (ModelIndex < 0)
                ModelIndex = CTheScripts::UsedObjectArray[-ModelIndex].Index;

            C2dEffect *pNearestEffect = NULL;
            CEntity *pNearestEntity = NULL;

            CAttractorScanner::GetClosestAttractorOfType(vPos, fRadius, ModelIndex, 5, ScriptBrainName, true,
                                                         pEffectToAvoid, pNearestEffect, pNearestEntity);
            LatestCmpFlagResult = FALSE;
            if (pNearestEffect)
            {
                if (ScriptBrainType != -1)
                {
                    RemoveScriptFromList(&CTheScripts::pActiveScripts);
                    AddScriptToList(&CTheScripts::pIdleScripts);
                    ShutdownThisScript();

                    CEventAttractor event(pNearestEffect, pNearestEntity, true);
                    event.SetResponseTaskType(CTaskTypes::TASK_COMPLEX_USE_EFFECT);
                    pPed->GetPedIntelligence()->AddEvent(event, true);
                    pPed->GetPedIntelligence()->SetEffectInUse(pNearestEffect);
                    return 1;
                }
                pTask = new CTaskComplexUseEffect(pNearestEffect, pNearestEntity);
                GivePedScriptedTask(iPedID, pTask, 2208);
                LatestCmpFlagResult = TRUE;
            }
            UpdateCompareFlag(LatestCmpFlagResult);
        }
        return 0;
    case 2209:
        return 0;
    case 2210:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            float fMinHeightAboveTerrain = *(float *)&ScriptParams[2];
            pVehicle->AutoPilot.SetMission(63);
            ((CHeli *)pVehicle)->m_MinHeightAboveTerrain = fMinHeightAboveTerrain;
        }
        return 0;
    case 2211:
        CollectParameters(1);
        CGangWars::bCanTriggerGangWarWhenOnAMission = ScriptParams[0];
        return 0;
    case 2212:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ((CAutomobile *)pVehicle)->UpdateMovingCollision(*(float *)&ScriptParams[1]);
        return 0;
    case 2213:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nVehicleFlags.bWinchCanPickMeUp = TRUE;
        else
            pVehicle->m_nVehicleFlags.bWinchCanPickMeUp = FALSE;
        return 0;
    case 2214:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            const eDoors DoorId = (eDoors)ScriptParams[1];
            int32 PanelId = CDamageManager::GetCarNodeIndexFromDoor(DoorId);
            if (!pVehicle->IsDoorMissing(DoorId) && ((CAutomobile *)pVehicle)->m_aCarNodes[PanelId])
            {
                float fRatio = *(float *)&ScriptParams[2];
                pVehicle->OpenDoor(NULL, PanelId, DoorId, fRatio, true);
            }
        }
        return 0;
    case 2215:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            const eDoors DoorId = (eDoors)ScriptParams[1];
            int32 PanelId = CDamageManager::GetCarNodeIndexFromDoor(DoorId);
            UpdateCompareFlag(pVehicle->IsDoorFullyOpen((uint32)PanelId));
        }
        return 0;
    case 2216:
        CollectParameters(1);
        if (ScriptParams[0])
            C3dMarkers::ForceRender(true);
        else
            C3dMarkers::ForceRender(false);
        return 0;
    case 2217:
        CollectParameters(1);
        ScriptParams[0] = CTheScripts::StreamedScripts.GetProperIndexFromIndexUsedByScript(ScriptParams[0]);
        CStreaming::RequestScript(ScriptParams[0], 4);
        return 0;
    case 2218:
        return 0;
    case 2219:
        CollectParameters(1);
        ScriptParams[0] = CTheScripts::StreamedScripts.GetProperIndexFromIndexUsedByScript(ScriptParams[0]);
        UpdateCompareFlag(CStreaming::HasScriptLoaded(ScriptParams[0]));
        return 0;
    case 2220:
        CollectParameters(1);
        CGangWars::bTrainingMission = ScriptParams[0];
        return 0;
    case 2221:
        CollectParameters(4);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        {
            int32 EntryExitID = CEntryExitManager::FindNearestEntryExit(
                CVector2D(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2]), *(float *)&ScriptParams[3], -1);
            CEntryExit *pEntryExit = CEntryExitManager::GetEntryExit(EntryExitID);
            CEntryExit *pSpawnEE = pEntryExit;

            if (pEntryExit->pLink)
            {
                pSpawnEE = pEntryExit->pLink;
                pSpawnEE->pLink = pEntryExit;
            }

            pPed->SetAreaCode(pSpawnEE->areacode);
            if (pSpawnEE->areacode == 0)
                pPed->m_pLastEntryExit = NULL;
            else
                pPed->m_pLastEntryExit = pEntryExit;

            if (pPed->IsPlayer() == true)
            {
                CEntryExitManager::ClearEntryExitStack();
                CEntryExitManager::AddEntryExitToStack(pEntryExit);
                if (pSpawnEE->extracol)
                    CTimeCycle::StartExtraColour(pSpawnEE->extracol - 1, false);
                else
                    CTimeCycle::StopExtraColour(false);
            }
        }
        return 0;
    case 2222:
        return 0;
    case 2223:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nMaxHealth = ScriptParams[1];
        return 0;
    case 2224:
        return 0;
    case 2225:
        CollectParameters(1);
        {
            Bool bSet = ScriptParams[0];
            if (bSet)
                CPostEffects::ScriptNightVisionSwitch(true);
            else
                CPostEffects::ScriptNightVisionSwitch(false);
        }
        return 0;
    case 2226:
        CollectParameters(1);
        {
            Bool bSet = ScriptParams[0];
            if (bSet)
                CPostEffects::ScriptInfraredVisionSwitch(true);
            else
                CPostEffects::ScriptInfraredVisionSwitch(false);
        }
        return 0;
    case 2227:
        ReadTextLabelFromScript(TextLabel, 8);
        {
            int32 index = CTheZones::FindZoneByLabelAndReturnIndex(TextLabel, ZONE_INFORMATION);
            CGangWars::ZoneInfoForTraining = CTheZones::NavigationZoneArray[index].ZoneInfoIndex;
        }
        return 0;
    case 2228:
    case 2229:
    case 2230:
    case 2231:
    case 2232:
    case 2233:
        CollectParameters(2);
        {
            int32 nInt = ScriptParams[0];
            int32 nBit = ScriptParams[1];
            Bool bResult = (nInt & (1 << nBit)) != 0;
            UpdateCompareFlag(bResult);
        }
        return 0;
    case 2234:
    case 2235:
    case 2236:
    {
        Int32 *pGlobalVar = GetPointerToScriptVariable(2);
        CollectParameters(1);
        int32 nBit = ScriptParams[0];
        *pGlobalVar |= (1 << nBit);
    }
        return 0;
    case 2237:
    case 2238:
    case 2239:
    {
        Int32 *pLocalVar = GetPointerToScriptVariable(1);
        CollectParameters(1);
        int32 nBit = ScriptParams[0];
        *pLocalVar |= (1 << nBit);
    }
        return 0;
    case 2240:
    case 2241:
    case 2242:
    {
        Int32 *pGlobalVar = GetPointerToScriptVariable(2);
        CollectParameters(1);
        int32 nBit = ScriptParams[0];
        *pGlobalVar &= ~(1 << nBit);
    }
        return 0;
    case 2243:
    case 2244:
    case 2245:
    {
        Int32 *pLocalVar = GetPointerToScriptVariable(1);
        CollectParameters(1);
        int32 nBit = ScriptParams[0];
        *pLocalVar &= ~(1 << nBit);
    }
        return 0;
    case 2246:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nPedFlags.CantBeKnockedOffBike = ScriptParams[1];
        return 0;
    case 2247:
        CollectParameters(4);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        SetCharCoordinates(pPed, NewX, NewY, NewZ, false, true);
        return 0;
    case 2248:
        CollectParameters(2);
        {
            uint32 nKey = ScriptParams[0];
            int32 nPrice = ScriptParams[1];
            CShopping::AddPriceModifier(nKey, nPrice);
        }
        return 0;
    case 2249:
        CollectParameters(1);
        {
            uint32 nKey = ScriptParams[0];
            CShopping::RemovePriceModifier(nKey);
        }
        return 0;
    case 2250:
        CTheZones::InitZonesPopulationSettings();
        return 0;
    case 2251:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->SetCanBeDamaged(true);
        {
            bool bDontShakeCam = ScriptParams[1] == 0;
            bool bDontSpawnStuff = ScriptParams[2] == 0;
            bool bMakeNoise = ScriptParams[3] != 0;
            pVehicle->BlowUpCarCutSceneNoExtras(bDontShakeCam, bDontSpawnStuff, false, bMakeNoise);
        }
        return 0;
    case 2252:
        return 0;
    case 2253:
        return 0;
    case 2254:
        return 0;
    case 2255:
        return 0;
    case 2256:
        UpdateCompareFlag(CCutsceneMgr::IsCutsceneSkipButtonBeingPressed());
        return 0;
    case 2257:
        TempVec = CCutsceneMgr::GetCutsceneOffset();
        *(float *)&ScriptParams[0] = TempVec.x;
        *(float *)&ScriptParams[1] = TempVec.y;
        *(float *)&ScriptParams[2] = TempVec.z;
        StoreParameters(3);
        return 0;
    case 2258:
        CollectParameters(2);
        {
            CObject *pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
            pObject->SetObjectScale(*(float *)&ScriptParams[1]);
        }
        return 0;
    case 2259:
        ScriptParams[0] = CPopCycle::m_nCurrentZoneType;
        StoreParameters(1);
        return 0;
    case 2260:
        ReadTextLabelFromScript(TextLabel, 8);
        {
            char pTitle[10];
            pTitle[0] = 0;
            if (strcasecmp(TextLabel, "DUMMY") != 0)
                strcpy(pTitle, TextLabel);

            CollectParameters(7);
            NewX = *(float *)&ScriptParams[0];
            NewY = *(float *)&ScriptParams[1];
            float column_size = *(float *)&ScriptParams[2];
            int32 num_columns = ScriptParams[3];

            Bool bInput = ScriptParams[4];
            Bool bBorder = ScriptParams[5];

            int32 orientation = ScriptParams[6];

            NewX = NewX * (RsGlobal.screenWidth / 640.0f);
            column_size = column_size * (RsGlobal.screenWidth / 640.0f);
            NewY = NewY * (RsGlobal.screenHeight / 448.0f);

            ScriptParams[0] = CMenuSystem::CreateNewMenu(0, pTitle, NewX, NewY, column_size, num_columns, bInput,
                                                         bBorder, orientation);
        }
        StoreParameters(1);
        return 0;
    case 2261:
        return 0;
    case 2262:
        CollectParameters(3);
        {
            int32 nMenuID = ScriptParams[0];
            int32 nColumn = ScriptParams[1];
            int32 nOrientation = ScriptParams[2];
            CMenuSystem::SetColumnOrientation(nMenuID, nColumn, nOrientation);
        }
        return 0;
    case 2263:
        CollectParameters(1);
        {
            int32 nMenuID = ScriptParams[0];
            ScriptParams[0] = CMenuSystem::CheckForSelected(nMenuID);
        }
        StoreParameters(1);
        return 0;
    case 2264:
        CollectParameters(1);
        {
            int32 nMenuID = ScriptParams[0];
            ScriptParams[0] = CMenuSystem::CheckForAccept(nMenuID);
        }
        StoreParameters(1);
        return 0;
    case 2265:
        CollectParameters(3);
        {
            int32 nMenuID = ScriptParams[0];
            int32 nItemNum = ScriptParams[1];
            bool8 bActivate = ScriptParams[2];
            CMenuSystem::ActivateOneItem(nMenuID, nItemNum, bActivate);
        }
        return 0;
    case 2266:
        CollectParameters(1);
        {
            int32 nMenuID = ScriptParams[0];
            CMenuSystem::SwitchOffMenu(nMenuID);
        }
        return 0;
    case 2267:
        CollectParameters(2);
        {
            int32 nMenuID = ScriptParams[0];
            int32 nColumn = ScriptParams[1];

            char pText[10];
            pText[0] = 0;
            ReadTextLabelFromScript(TextLabel, 8);
            if (strcasecmp(TextLabel, "DUMMY") != 0)
                strcpy(pText, TextLabel);

            char pText2[10];
            pText2[0] = 0;
            ReadTextLabelFromScript(TextLabel1, 8);
            if (strcasecmp(TextLabel1, "DUMMY") != 0)
                strcpy(pText2, TextLabel1);

            const int num_optional_labels = 11;
            char aTextLabels[num_optional_labels][10];
            for (uint32 i = 0; i < num_optional_labels; i++)
                aTextLabels[i][0] = 0;
            for (uint32 i = 0; i < num_optional_labels; i++)
            {
                ReadTextLabelFromScript(TextLabel2, 8);
                if (strcasecmp(TextLabel2, "DUMMY") != 0)
                    strcpy(aTextLabels[i], TextLabel2);
            }

            CMenuSystem::InsertMenu(nMenuID, nColumn, pText, pText2, aTextLabels[0], aTextLabels[1], aTextLabels[2],
                                    aTextLabels[3], aTextLabels[4], aTextLabels[5], aTextLabels[6], aTextLabels[7],
                                    aTextLabels[8], aTextLabels[9], aTextLabels[10]);
        }
        return 0;
    case 2268:
        CollectParameters(4);
        {
            int32 blipId = ScriptParams[0];
            int32 EntryExitID = CEntryExitManager::FindNearestEntryExit(
                CVector2D(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2]), *(float *)&ScriptParams[3], 0);
            CEntryExit *pEntryExit = CEntryExitManager::GetEntryExit(EntryExitID);
            CRadar::SetBlipEntryExit(blipId, pEntryExit);
        }
        return 0;
    case 2269:
        CollectParameters(1);
        CGameLogic::bPenaltyForDeathApplies = ScriptParams[0];
        return 0;
    case 2270:
        CollectParameters(1);
        CGameLogic::bPenaltyForArrestApplies = ScriptParams[0];
        return 0;
    case 2271:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        fRadius = *(float *)&ScriptParams[3];
        fHeading = *(float *)&ScriptParams[4];

        CentreVec = CVector(NewX, NewY, NewZ);

        CRestart::ExtraHospitalRestartCoors = CentreVec;
        CRestart::ExtraHospitalRestartRadius = fRadius;
        CRestart::ExtraHospitalRestartHeading = fHeading;
        return 0;
    case 2272:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        fRadius = *(float *)&ScriptParams[3];
        fHeading = *(float *)&ScriptParams[4];

        CentreVec = CVector(NewX, NewY, NewZ);

        CRestart::ExtraPoliceStationRestartCoors = CentreVec;
        CRestart::ExtraPoliceStationRestartRadius = fRadius;
        CRestart::ExtraPoliceStationRestartHeading = fHeading;
        return 0;
    case 2273:
        ScriptParams[0] = CTagManager::GetNumTagged();
        StoreParameters(1);
        return 0;
    case 2274:
        ScriptParams[0] = CGangWars::GetTerritoryUnderControlPercentage() * 100.0f;
        StoreParameters(1);
        return 0;
    case 2275:
    case 2276:
        ObjectInAngledAreaCheckCommand(CurrCommand);
        return 0;
    case 2277:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        CentreVec = CVector(NewX, NewY, NewZ);
        fRadius = *(float *)&ScriptParams[3];
        {
            int32 PedPoolIndex = CPools::GetPedPool().GetSize();
            int32 RandomPedIndex = -1;
            int32 ClosestDistance = 9999;
            while (PedPoolIndex--)
            {
                pPed = CPools::GetPedPool().GetSlot(PedPoolIndex);
                if (pPed)
                {
                    if (pPed->GetCharCreatedBy() == RANDOM_CHAR && !pPed->m_nFlags.bRemoveFromWorld &&
                        !pPed->m_nPedFlags.bFadeOut && !IsPedDead(pPed))
                    {
                        if (CPedGroups::GetPedsGroup(pPed) == NULL && !pPed->m_nPedFlags.bHasAScriptBrain)
                        {
                            TempVec = pPed->GetPosition();
                            float Distance = (TempVec - CentreVec).Magnitude();
                            if (Distance < fRadius && Distance < ClosestDistance)
                            {
                                RandomPedIndex = CPools::GetPedPool().GetIndex(pPed);
                                ClosestDistance = Distance;
                            }
                        }
                    }
                }
            }
            if (RandomPedIndex >= 0)
            {
                pPed = CPools::GetPedPool().GetAt(RandomPedIndex);
                pPed->SetCharCreatedBy(MISSION_CHAR);
                CPopulation::ms_nTotalMissionPeds++;
                if (IsThisAMissionScript)
                    CTheScripts::MissionCleanUp.AddEntityToList(RandomPedIndex, CLEANUP_CHAR);
            }
            ScriptParams[0] = RandomPedIndex;
        }
        StoreParameters(1);
        return 0;
    case 2278:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            ((CPlane *)pVehicle)->SetGearUp();
        else
            ((CPlane *)pVehicle)->SetGearDown();
        return 0;
    case 2279:
        CollectParameters(1);
        CEntryExitManager::DisableAllEntryExits(ScriptParams[0]);
        return 0;
    case 2280:
        CollectParameters(1);
        {
            int32 modelId = ScriptParams[0];
            ReadTextLabelFromScript(TextLabel1, 8);
            if (modelId < 0)
                modelId = CTheScripts::UsedObjectArray[-modelId].Index;
            CTheScripts::ScriptAttachAnimGroupToCharModel(modelId, TextLabel1);
            CTheScripts::AddToListOfSpecialAnimGroupsAttachedToCharModels(modelId, TextLabel1);
        }
        return 0;
    case 2281:
        CollectParameters(2);
        {
            CObject *pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
            if (ScriptParams[1])
                pObject->m_nObjectFlags.bIsStealable = TRUE;
            else
                pObject->m_nObjectFlags.bIsStealable = FALSE;
        }
        return 0;
    case 2282:
        CollectParameters(1);
        CPopulation::m_bDontCreateRandomGangMembers = !ScriptParams[0];
        return 0;
    case 2283:
        CollectParameters(7);
        CentreVec.x = *(float *)&ScriptParams[0];
        CentreVec.y = *(float *)&ScriptParams[1];
        CentreVec.z = *(float *)&ScriptParams[2];
        TempVec.x = *(float *)&ScriptParams[3];
        TempVec.y = *(float *)&ScriptParams[4];
        TempVec.z = *(float *)&ScriptParams[5];
        {
            Int32 nSparks = ScriptParams[6];
            CVector vecMoveSpeed;
            CVector sparkDir = TempVec;
            float sparkSpeed = sparkDir.NormaliseAndMag();
            g_fx.AddSparks(CentreVec, sparkDir, sparkSpeed, nSparks, CVector(0.0f, 0.0f, 0.0f), true, 0.4f, 1.0f);
        }
        return 0;
    case 2284:
        CollectParameters(1);
        ScriptParams[0] = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(
                               CPools::GetVehiclePool().GetAt(ScriptParams[0])->GetModelIndex()))
                              ->GetVehicleList();
        StoreParameters(1);
        return 0;
    case 2285:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed)
            CConversations::RemoveConversationForPed(pPed);
        return 0;
    case 2286:
    case 2287:
        CollectParameters(3);
        MenuIndex = ScriptParams[0];
        ColumnIndex = ScriptParams[1];
        RowIndex = ScriptParams[2];
        ReadTextLabelFromScript(TextLabel, 8);
        char pLabel[10];
        strcpy(pLabel, TextLabel);

        if (CurrCommand == 2286)
        {
            CollectParameters(1);
            CMenuSystem::InsertOneMenuItemWithNumber(MenuIndex, ColumnIndex, RowIndex, pLabel, ScriptParams[0], -1);
        }
        else if (CurrCommand == 2287)
        {
            CollectParameters(2);
            CMenuSystem::InsertOneMenuItemWithNumber(MenuIndex, ColumnIndex, RowIndex, pLabel, ScriptParams[0],
                                                     ScriptParams[1]);
        }
        return 0;
    case 2288:
        ReadTextLabelFromScript(ModelName, 8);
        ReadTextLabelFromScript(AnimName, 8);
        CCutsceneMgr::AppendToNextCutscene(ModelName, AnimName);
        return 0;
    case 2289:
        CollectParameters(3);
        TempVec.x = *(float *)&ScriptParams[0];
        TempVec.y = *(float *)&ScriptParams[1];
        TempVec.z = *(float *)&ScriptParams[2];
        {
            CZone *pZone = CTheZones::FindSmallestZoneForPosition(&TempVec, true);
            pGlobalVar = GetPointerToScriptVariable(2);
            strncpy((char *)pGlobalVar, (char *)&pZone->InfoLabel, 8);
        }
        return 0;
    case 2290:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nVehicleFlags.bVehicleCanBeTargettedByHS = TRUE;
        else
            pVehicle->m_nVehicleFlags.bVehicleCanBeTargettedByHS = FALSE;
        return 0;
    case 2291:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nVehicleFlags.bFreebies = TRUE;
        else
            pVehicle->m_nVehicleFlags.bFreebies = FALSE;
        return 0;
    case 2292:
        CollectParameters(1);
        FindPlayerPed(-1)->GetPlayerData()->m_nScriptLimitToGangSize = ScriptParams[0];
        {
            Int32 PlayerGroup = FindPlayerPed(-1)->GetPlayerData()->m_PlayerGroup;
            Int32 ToBeRemoved = CPedGroups::ms_groups[PlayerGroup].GetGroupMembership()->CountMembersExcludingLeader() -
                                FindPlayerPed(-1)->GetPlayerData()->m_nScriptLimitToGangSize;
            if (ToBeRemoved > 0)
                CPedGroups::ms_groups[PlayerGroup].GetGroupMembership()->RemoveNFollowers(ToBeRemoved);
        }
        return 0;
    case 2293:
        FindPlayerPed(-1)->MakePlayerGroupDisappear();
        return 0;
    case 2294:
        FindPlayerPed(-1)->MakePlayerGroupReappear();
        return 0;
    case 2295:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        {
            int32 clothesId = ScriptParams[1];
            Int32 modelId = CClothes::GetTextureDependency(clothesId);
            ScriptParams[0] = pPlayer->PlayerPedData.m_pClothes->GetTexture(clothesId);
            ScriptParams[1] = pPlayer->PlayerPedData.m_pClothes->GetModel(modelId);
        }
        StoreParameters(2);
        return 0;
    case 2296:
        CollectParameters(1);
        if (ScriptParams[0])
            CStats::bShowUpdateStats = TRUE;
        else
            CStats::bShowUpdateStats = FALSE;
        return 0;
    case 2297:
        pGlobalVar = GetPointerToScriptVariable(2);
        ReadTextLabelFromScript(LongTextLabel, 16);
        UpdateCompareFlag(strncmp((char *)pGlobalVar, LongTextLabel, 16) == 0);
        return 0;
    case 2298:
        pLocalVar = GetPointerToScriptVariable(1);
        ReadTextLabelFromScript(LongTextLabel, 16);
        UpdateCompareFlag(strncmp((char *)pLocalVar, LongTextLabel, 16) == 0);
        return 0;
    case 2299:
        CollectParameters(2);
        CRadar::SetCoordBlipAppearance(ScriptParams[0], ScriptParams[1]);
        return 0;
    }
    return -1;
}

// Same size, in config/nonmatching.csv: 2361 stores the rotation's x after its y (the two vstr to sp+0x24/0x28); the
// rest matches. The DWARF puts TempVec at sp+0x24 and gives CentreVec no location, but the original's code keeps one
// vector at sp+0x18 in every case that uses one (sharing the slot with 2332's pNearestEffect): 2361's position, the
// vectors 2376 and 2384 build, and 2396's particle position (its velocity is at sp+0x24). Those are CentreVec, so
// TempVec is declared first. 2361's multiply and divide share one column in the line table (a DEGTORAD-like macro),
// which changes nothing; nor does any order of the three rotation statements, or copying the position as
// `*(CVector *)&ScriptParams[2]` (8 bytes long).
Int8 CRunningScript::ProcessCommands2300To2399(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    float NewX, NewY, NewZ;
    float fRadius;

    float fTemp, temp_float;

    Int32 ModelIndex, ArrayIndex;

    CVector TempVec, CentreVec;

    Char ScriptBrainName[10];

    CObject *pObject;
    CPed *pPed;
    CVehicle *pVehicle;

    CPlayerInfo *pPlayer;

    Char TextLabel[10];

    Char *pGlobalVar;

    switch (CurrCommand)
    {
    case 2300:
        return 0;
    case 2301:
        CollectParameters(1);
        CPostEffects::ScriptHeatHazeFXSwitch(ScriptParams[0]);
        return 0;
    case 2302:
    {
        int nNumQueuedMessages = 0;
        {
            CWidgetHelpText *pWidgetHelpText =
                (CWidgetHelpText *)CTouchInterface::GetWidget(CTouchInterface::WIDGET_HELP_TEXT);
            if (pWidgetHelpText)
                nNumQueuedMessages = pWidgetHelpText->GetNumQueuedMessages();
        }
        UpdateCompareFlag(nNumQueuedMessages > 0);
    }
        return 0;
    case 2303:
        CollectParameters(2);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pObject)
        {
            if (ScriptParams[1] == 56 || ScriptParams[1] == 57)
                LatestCmpFlagResult = CDarkel::CheckDamagedWeaponType(pObject->LastDamagedWeaponType, ScriptParams[1]);
            else if (pObject->LastDamagedWeaponType == ScriptParams[1])
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2304:
        CollectParameters(1);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (pObject)
            pObject->LastDamagedWeaponType = -1;
        return 0;
    case 2305:
        CollectParameters(2);
        CPad::GetPad(ScriptParams[0])->bDisablePlayerJump = ScriptParams[1] == 0;
        return 0;
    case 2306:
        return 0;
    case 2307:
        return 0;
    case 2308:
        CollectParameters(1);
        {
            CRGBA rgba = HudColour.GetRGBA(ScriptParams[0]);
            ScriptParams[0] = rgba.red;
            ScriptParams[1] = rgba.green;
            ScriptParams[2] = rgba.blue;
            ScriptParams[3] = rgba.alpha;
        }
        StoreParameters(4);
        return 0;
    case 2309:
        CollectParameters(2);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pObject->LockDoor();
        else
        {
            pObject->m_nPhysicalFlags.bInfiniteMass = false;
            pObject->m_nPhysicalFlags.bInfiniteMassFixed = false;
            pObject->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
            pObject->SetIsStatic(true);
        }
        return 0;
    case 2310:
        CollectParameters(2);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pObject->SetMass(*(float *)&ScriptParams[1]);
        return 0;
    case 2311:
        CollectParameters(1);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        *(float *)&ScriptParams[0] = pObject->GetMass();
        StoreParameters(1);
        return 0;
    case 2312:
        CollectParameters(2);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pObject->SetTurnMass(*(float *)&ScriptParams[1]);
        return 0;
    case 2313:
        CollectParameters(1);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        *(float *)&ScriptParams[0] = pObject->GetTurnMass();
        StoreParameters(1);
        return 0;
    case 2314:
        return 0;
    case 2315:
        return 0;
    case 2316:
        ReadTextLabelFromScript(TextLabel, 8);
        {
            int32 index = CTheZones::FindZoneByLabelAndReturnIndex(TextLabel, ZONE_INFORMATION);
            CGangWars::SetSpecificZoneToTriggerGangWar(index);
        }
        return 0;
    case 2317:
        CGangWars::ClearSpecificZonesToTriggerGangWar();
        return 0;
    case 2318:
        CollectParameters(2);
        {
            int8 MenuIndex = ScriptParams[0];
            int8 ItemIndex = ScriptParams[1];
            CMenuSystem::SetActiveMenuItem(MenuIndex, ItemIndex);
        }
        return 0;
    case 2319:
        CollectParameters(1);
        ScriptParams[0] = CTheScripts::StreamedScripts.GetProperIndexFromIndexUsedByScript(ScriptParams[0]);
        CStreaming::SetMissionDoesntRequireScript(ScriptParams[0]);
        return 0;
    case 2320:
        CollectParameters(1);
        ScriptParams[0] = CTheScripts::StreamedScripts.GetProperIndexFromIndexUsedByScript(ScriptParams[0]);
        CStreaming::RemoveScript(ScriptParams[0]);
        return 0;
    case 2321:
        return 0;
    case 2322:
        CollectParameters(3);
        if (ScriptParams[0])
            CTheScripts::bUseMessageFormatting = TRUE;
        else
            CTheScripts::bUseMessageFormatting = FALSE;
        CTheScripts::MessageCentre = ScriptParams[1];
        CTheScripts::MessageWidth = ScriptParams[2];
        return 0;
    case 2323:
    {
        CRunningScript *pNewOne;
        CollectParameters(1);
        ScriptParams[0] = CTheScripts::StreamedScripts.GetProperIndexFromIndexUsedByScript(ScriptParams[0]);
        pNewOne = CTheScripts::StreamedScripts.StartNewStreamedScript(ScriptParams[0]);
        ReadParametersForNewlyStartedScript(pNewOne);
    }
        return 0;
    case 2324:
        CollectParameters(1);
        return 0;
    case 2325:
        CWeather::SetWeatherToAppropriateTypeNow();
        return 0;
    case 2326:
        CollectParameters(2);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pObject->m_nObjectFlags.bWinchCanPickMeUp = TRUE;
        else
            pObject->m_nObjectFlags.bWinchCanPickMeUp = FALSE;
        return 0;
    case 2327:
        ReadTextLabelFromScript(TextLabel, 8);
        CollectParameters(1);
        CAudioZones::SwitchAudioZone(TextLabel, ScriptParams[0]);
        return 0;
    case 2328:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->SetEngineOn(ScriptParams[1]);
        return 0;
    case 2329:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->m_nVehicleFlags.bLightsOn = ScriptParams[1] != 0;
        return 0;
    case 2330:
    {
        Int32 *pGlobalVar = GetPointerToScriptVariable(2);
    }
        return 0;
    case 2331:
        return 0;
    case 2332:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        fRadius = *(float *)&ScriptParams[3];
        ModelIndex = ScriptParams[4];
        ReadTextLabelFromScript(ScriptBrainName, 8);
        TempVec = CVector(NewX, NewY, NewZ);
        if (ModelIndex == 0)
            ModelIndex = -1;
        else if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;

            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }
        {
            C2dEffect *pNearestEffect = NULL;
            CEntity *pNearestEntity = NULL;

            CAttractorScanner::GetClosestAttractorOfType(TempVec, fRadius, ModelIndex, 5, ScriptBrainName, false, NULL,
                                                         pNearestEffect, pNearestEntity);
            ScriptParams[0] = -1;
            if (pNearestEffect)
            {
                pPed = GetPedAttractorManager()->GetPedUsingEffect(pNearestEffect, pNearestEntity);
                if (pPed)
                    ScriptParams[0] = CPools::GetPedPool().GetIndex(pPed);
            }
        }
        StoreParameters(1);
        return 0;
    case 2333:
        CollectParameters(6);
        {
            float MinX = *(float *)&ScriptParams[0];
            float MinY = *(float *)&ScriptParams[1];
            float MinZ = *(float *)&ScriptParams[2];
            float MaxX = *(float *)&ScriptParams[3];
            float MaxY = *(float *)&ScriptParams[4];
            float MaxZ = *(float *)&ScriptParams[5];

            float temp_float;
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

            ThePaths.SwitchRoadsOffInArea(MinX, MaxX, MinY, MaxY, MinZ, MaxZ, false, true, true);
        }
        return 0;
    case 2334:
        CollectParameters(6);
        {
            float MinX = *(float *)&ScriptParams[0];
            float MinY = *(float *)&ScriptParams[1];
            float MinZ = *(float *)&ScriptParams[2];
            float MaxX = *(float *)&ScriptParams[3];
            float MaxY = *(float *)&ScriptParams[4];
            float MaxZ = *(float *)&ScriptParams[5];

            float temp_float;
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

            ThePaths.SwitchPedRoadsOffInArea(MinX, MaxX, MinY, MaxY, MinZ, MaxZ, false, true);
        }
        return 0;
    case 2335:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        *(float *)&ScriptParams[0] = ((CPlane *)pVehicle)->m_fLGearAngle;
        StoreParameters(1);
        return 0;
    case 2336:
        CollectParameters(8);
        {
            float FromX, FromY, FromZ;
            float ToX, ToY, ToZ;
            FromX = *(float *)&ScriptParams[0];
            FromY = *(float *)&ScriptParams[1];
            FromZ = *(float *)&ScriptParams[2];
            ToX = *(float *)&ScriptParams[3];
            ToY = *(float *)&ScriptParams[4];
            ToZ = *(float *)&ScriptParams[5];

            CVector ToVector(ToX, ToY, ToZ);
            CVector FromVector(FromX, FromY, FromZ);

            TheCamera.VectorTrackLinear(&ToVector, &FromVector, ScriptParams[6], ScriptParams[7]);
        }
        return 0;
    case 2337:
        return 0;
    case 2338:
        CollectParameters(4);
        {
            float fFrom, fTo;
            fFrom = *(float *)&ScriptParams[0];
            fTo = *(float *)&ScriptParams[1];

            TheCamera.LerpFOV(fFrom, fTo, ScriptParams[2], ScriptParams[3]);
        }
        return 0;
    case 2339:
        CollectParameters(1);
        CPlane::SwitchAmbientPlanes(ScriptParams[0]);
        return 0;
    case 2340:
        CollectParameters(2);
        CPostEffects::ScriptDarknessFilterSwitch(ScriptParams[0], ScriptParams[1]);
        return 0;
    case 2341:
        TheCamera.InitialiseScriptableComponents();
        return 0;
    case 2342:
        CollectParameters(1);
        ScriptParams[0] = CTheScripts::StreamedScripts.GetProperIndexFromIndexUsedByScript(ScriptParams[0]);
        {
            UInt8 number_of_running_scripts = CTheScripts::StreamedScripts.GetNumUsersOfStreamedScript(ScriptParams[0]);
            ScriptParams[0] = number_of_running_scripts;
        }
        StoreParameters(1);
        return 0;
    case 2343:
        return 0;
    case 2344:
        CollectParameters(3);
        ScriptParams[0] = CTheScripts::StreamedScripts.GetProperIndexFromIndexUsedByScript(ScriptParams[0]);
        CTheScripts::ScriptsForBrains.AddNewScriptBrain(ScriptParams[0], ScriptParams[1], ScriptParams[2], 0, -1,
                                                        -1.0f);
        return 0;
    case 2345:
        CollectParameters(5);
        ScriptParams[0] = CTheScripts::StreamedScripts.GetProperIndexFromIndexUsedByScript(ScriptParams[0]);
        ModelIndex = ScriptParams[1];
        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;

            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }
        fRadius = *(float *)&ScriptParams[3];
        CTheScripts::ScriptsForBrains.AddNewScriptBrain(ScriptParams[0], ModelIndex, ScriptParams[2], 1,
                                                        ScriptParams[4], fRadius);
        return 0;
    case 2346:
        return 0;
    case 2347:
        CollectParameters(2);
        {
            int32 nGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 8);
            int32 nMember = ScriptParams[1];
            CPedGroup &pedGroup = CPedGroups::ms_groups[nGroupID];
            CPed *pMember = pedGroup.GetGroupMembership()->GetMember(nMember);
            int32 nPedID = -1;
            if (pMember)
                nPedID = CPools::GetPedPool().GetIndex(pMember);
            ScriptParams[0] = nPedID;
        }
        StoreParameters(1);
        return 0;
    case 2348:
        return 0;
    case 2349:
        return 0;
    case 2350:
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        if (ScriptParams[2])
        {
            if (CWaterLevel::GetWaterLevel(NewX, NewY, 0.0f, &NewZ, true, NULL) == false)
                NewZ = -1000.0f;
        }
        else
        {
            if (CWaterLevel::GetWaterLevelNoWaves(NewX, NewY, 0.0f, &NewZ, NULL, NULL) == false)
                NewZ = -1000.0f;
        }
        *(float *)&ScriptParams[0] = NewZ;
        StoreParameters(1);
        return 0;
    case 2351:
        CollectParameters(1);
        TheCamera.PersistLookAt(ScriptParams[0]);
        return 0;
    case 2352:
        CollectParameters(1);
        TheCamera.PersistPosition(ScriptParams[0]);
        return 0;
    case 2353:
        CollectParameters(1);
        TheCamera.PersistFOV(ScriptParams[0]);
        return 0;
    case 2354:
        return 0;
    case 2355:
        UpdateCompareFlag(TheCamera.IsCamMoveScriptRunning());
        return 0;
    case 2356:
        UpdateCompareFlag(TheCamera.IsCamTrackScriptRunning());
        return 0;
    case 2357:
        return 0;
    case 2358:
        CollectParameters(8);
        {
            float FromX, FromY, FromZ;
            float ToX, ToY, ToZ;
            FromX = *(float *)&ScriptParams[0];
            FromY = *(float *)&ScriptParams[1];
            FromZ = *(float *)&ScriptParams[2];
            ToX = *(float *)&ScriptParams[3];
            ToY = *(float *)&ScriptParams[4];
            ToZ = *(float *)&ScriptParams[5];

            CVector ToVector(ToX, ToY, ToZ);
            CVector FromVector(FromX, FromY, FromZ);

            float fTime = ScriptParams[6];

            TheCamera.VectorMoveLinear(&ToVector, &FromVector, fTime, ScriptParams[7]);
        }
        return 0;
    case 2359:
        CollectParameters(4);
        {
            float fPosXTop = *(float *)&ScriptParams[0];
            float fPosYTop = *(float *)&ScriptParams[1];

            float fPosXBottom = *(float *)&ScriptParams[2];
            float fPosYBottom = *(float *)&ScriptParams[3];

            ReadTextLabelFromScript(TextLabel, 8);

            char pTitle[10];
            pTitle[0] = 0;
            if (strcasecmp(TextLabel, "DUMMY") != 0)
                strcpy(pTitle, TextLabel);

            CollectParameters(1);

            int32 nSwirl = ScriptParams[0];

            fPosXTop = fPosXTop * (RsGlobal.screenWidth / 640.0f);
            fPosXBottom = fPosXBottom * (RsGlobal.screenWidth / 640.0f);
            fPosYTop = fPosYTop * (RsGlobal.screenHeight / 448.0f);
            fPosYBottom = fPosYBottom * (RsGlobal.screenHeight / 448.0f);

            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].eWindowType =
                WINDOW_HEADER_NO_TEXT;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptSpriteIndex = -1;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMinX = fPosXTop;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMinY = fPosYTop;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMaxX = fPosXBottom;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMaxY = fPosYBottom;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectRotation = 0.0f;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectColour =
                CRGBA(0, 0, 0, 190);
            strcpy(CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].pTitle, pTitle);
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].pMessage[0] = 0;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].nAlignment = 1;
            CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].nSwirl = nSwirl;

            CTheScripts::NumberOfIntroRectanglesThisFrame++;
        }
        return 0;
    case 2360:
        return 0;
    case 2361:
        CollectParameters(8);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        CentreVec.x = *(float *)&ScriptParams[2];
        CentreVec.y = *(float *)&ScriptParams[3];
        CentreVec.z = *(float *)&ScriptParams[4];
        TempVec.x = *(float *)&ScriptParams[5] * PI / 180.0f;
        TempVec.y = *(float *)&ScriptParams[6] * PI / 180.0f;
        TempVec.z = *(float *)&ScriptParams[7] * PI / 180.0f;
        pVehicle->AttachEntityToEntity(pObject, CentreVec, TempVec);
        return 0;
    case 2362:
        ReadTextLabelFromScript(TextLabel, 8);
        CollectParameters(1);
        {
            int32 GarageIndex = CGarages::FindGarageIndex(TextLabel);
            if (GarageIndex >= 0)
                CGarages::aGarages[GarageIndex].Flags.bFreeResprays = ScriptParams[0] != 0;
        }
        return 0;
    case 2363:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nPedFlags.bHasBulletProofVest = ScriptParams[1] != 0;
        return 0;
    case 2364:
        return 0;
    case 2365:
        CollectParameters(1);
        TheCamera.ForceCinemaCam(ScriptParams[0]);
        return 0;
    case 2366:
        CollectParameters(2);
        return 0;
    case 2367:
        return 0;
    case 2368:
        CollectParameters(2);
        {
            const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 8);
            if (iGroupID >= 0 && iGroupID < 8)
                CPedGroups::ms_groups[iGroupID].m_followLeader = ScriptParams[1] != 0;
        }
        return 0;
    case 2369:
        CollectParameters(2);
        {
            int32 ActualSearchlightIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 2);
            if (ActualSearchlightIndex >= 0)
                CTheScripts::ScriptSearchLightArray[ActualSearchlightIndex].bClipIfColliding = ScriptParams[1] != 0;
        }
        return 0;
    case 2370:
        CollectParameters(1);
        {
            UInt32 ItemID = ScriptParams[0];
            UpdateCompareFlag(CShopping::HasPlayerBought(ItemID));
        }
        return 0;
    case 2371:
        return 0;
    case 2372:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        TheCamera.SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAString(pPed);
        return 0;
    case 2373:
        CollectParameters(1);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        ScriptParams[0] = pPlayer->MaxArmour;
        StoreParameters(1);
        return 0;
    case 2374:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nPedFlags.bUpperBodyDamageAnimsOnly = ScriptParams[1] != 0;
        return 0;
    case 2375:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pPed->Say(ScriptParams[1], 0, 1.0f, false, false, false);
        StoreParameters(1);
        return 0;
    case 2376:
        CollectParameters(5);
        CentreVec.x = *(float *)&ScriptParams[0];
        CentreVec.y = *(float *)&ScriptParams[1];
        CentreVec.z = *(float *)&ScriptParams[2];
        fRadius = *(float *)&ScriptParams[4];
        CExplosion::AddExplosion(NULL, NULL, (eExplosionType)ScriptParams[3], CentreVec, 0, true, fRadius, false);
        return 0;
    case 2377:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[1]);
        AudioEngine.AttachMissionAudioToPed(ScriptParams[0] - 1, pPed);
        return 0;
    case 2378:
        CollectParameters(2);
        CPickups::UpdateMoneyPerDay(ScriptParams[0], ScriptParams[1]);
        return 0;
    case 2379:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pGlobalVar = (Char *)GetPointerToScriptVariable(2);
        if (pPed->m_pLastEntryExit)
            strcpy(pGlobalVar, pPed->m_pLastEntryExit->cTitle);
        else
            pGlobalVar[0] = 0;
        return 0;
    case 2380:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_pLastEntryExit)
        {
            CVector vTemp;
            float fHeading;
            if (pPed->m_pLastEntryExit->pLink)
            {
                vTemp.x = pPed->m_pLastEntryExit->spawnx;
                vTemp.y = pPed->m_pLastEntryExit->spawny;
                vTemp.z = pPed->m_pLastEntryExit->spawnz;
                fHeading = pPed->m_pLastEntryExit->spawnrot * PI / 180.0f;
            }
            else
            {
                pPed->m_pLastEntryExit->GetCentre(vTemp);
                fHeading = 0.0f;
            }
            ScriptParams[0] = *(Int32 *)&vTemp.x;
            ScriptParams[1] = *(Int32 *)&vTemp.y;
            ScriptParams[2] = *(Int32 *)&vTemp.z;
            ScriptParams[3] = *(Int32 *)&fHeading;
        }
        StoreParameters(4);
        return 0;
    case 2381:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pPed->GetPedTalking());
        return 0;
    case 2382:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->DisablePedSpeech(ScriptParams[1]);
        return 0;
    case 2383:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->EnablePedSpeech();
        return 0;
    case 2384:
        CollectParameters(4);
        CentreVec.x = *(float *)&ScriptParams[0];
        CentreVec.y = *(float *)&ScriptParams[1];
        CentreVec.z = *(float *)&ScriptParams[2];
        CGameLogic::SetUpSkip(CentreVec, *(float *)&ScriptParams[3], false, NULL, false);
        return 0;
    case 2385:
        CGameLogic::ClearSkip(false);
        return 0;
    case 2386:
        CollectParameters(1);
        AudioEngine.PreloadBeatTrack(ScriptParams[0]);
        return 0;
    case 2387:
        ScriptParams[0] = AudioEngine.GetBeatTrackStatus();
        StoreParameters(1);
        return 0;
    case 2388:
        AudioEngine.PlayPreloadedBeatTrack(false);
        return 0;
    case 2389:
        AudioEngine.StopBeatTrack();
        return 0;
    case 2390:
        ScriptParams[0] = CStats::FindMaxNumberOfGroupMembers();
        StoreParameters(1);
        return 0;
    case 2391:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->m_nVehicleFlags.bDoesProvideCover = ScriptParams[1] != 0;
        return 0;
    case 2392:
    case 2393:
    case 2394:
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        {
            Int32 PickUpType;
            if (CurrCommand == 2392)
            {
                ModelIndex = MI_PICKUP_CAMERA;
                CStats::IncrementStat(232, 1.0f);
                PickUpType = 20;
            }
            else if (CurrCommand == 2393)
            {
                ModelIndex = MI_HORSESHOE;
                CStats::IncrementStat(242, 1.0f);
                PickUpType = 3;
            }
            else
            {
                ModelIndex = MI_OYSTER;
                CStats::IncrementStat(244, 1.0f);
                PickUpType = 3;
            }

            if (NewZ <= -100.0f)
                NewZ = CWorld::FindGroundZForCoord(NewX, NewY) + 0.5f;

            int32 PickupIndex =
                CPickups::GenerateNewOne(CVector(NewX, NewY, NewZ), ModelIndex, PickUpType, 0, 0, false, NULL);
            ScriptParams[0] = PickupIndex;
        }
        StoreParameters(1);
        return 0;
    case 2395:
        CollectParameters(1);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(!pObject->GetIsStatic());
        return 0;
    case 2396:
        CollectParameters(12);
        CentreVec.x = *(float *)&ScriptParams[0];
        CentreVec.y = *(float *)&ScriptParams[1];
        CentreVec.z = *(float *)&ScriptParams[2];

        TempVec.x = *(float *)&ScriptParams[3];
        TempVec.y = *(float *)&ScriptParams[4];
        TempVec.z = *(float *)&ScriptParams[5];
        {
            float r = *(float *)&ScriptParams[6];
            float g = *(float *)&ScriptParams[7];
            float b = *(float *)&ScriptParams[8];
            float a = *(float *)&ScriptParams[9];
            float size = *(float *)&ScriptParams[10];
            float life = *(float *)&ScriptParams[11];

            FxPrtMult_c fxMults(r, g, b, a, size, 1.0f, life);
            g_fx.m_fxSysSmokeHuge->AddParticle((RwV3d *)&CentreVec, (RwV3d *)&TempVec, 0.0f, &fxMults, -1.0f, 1.2f,
                                               0.6f, 0);
        }
        return 0;
    case 2397:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pPed->m_nPedFlags.bStuckUnderCar);
        return 0;
    case 2398:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            const eDoors iDoor = (eDoors)ScriptParams[1];
            const uint32 nStatus = ScriptParams[2];
            const float fAngleRatio = ScriptParams[3];

            if (iDoor <= 5)
            {
                if (fAngleRatio >= 0.0f)
                    ((CAutomobile *)pVehicle)->Door[iDoor].Open(fAngleRatio);
                ((CAutomobile *)pVehicle)->Damage.SetDoorStatus(iDoor, nStatus);
                ((CAutomobile *)pVehicle)->SetDoorDamage(iDoor, false);
            }
            else
            {
                if (fAngleRatio >= 0.0f)
                    ((CAutomobile *)pVehicle)->ChassisDoor.Open(fAngleRatio);
                ((CAutomobile *)pVehicle)->ChassisDoor.m_nDoorState = nStatus;
            }
        }
        return 0;
    case 2399:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            const eDoors iDoor = (eDoors)ScriptParams[1];
            if (iDoor < 6)
                *(float *)&ScriptParams[0] = ((CAutomobile *)pVehicle)->Door[iDoor].RetDoorAngle();
            else
                *(float *)&ScriptParams[0] = ((CAutomobile *)pVehicle)->ChassisDoor.RetDoorAngle();
        }
        StoreParameters(1);
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands2400To2499(Int32 CurrCommand)
{
    CPed *pPed;
    CVehicle *pVehicle;
    CObject *pObject;

    float NewX, NewY, NewZ;
    float fRadius;
    Char TextLabel[10];
    Bool8 LatestCmpFlagResult;
    Int32 ModelIndex;
    Int32 FXSystemIndex, ActualIndex;
    Int32 TempID;

    Int32 *pGlobalVar, *pGlobalVar2, *pResultString;
    Int32 string_length, string_length2;

    float temp_float, temp_float2;

    CTask *pTask;

    CVector CentreVec, TempVec;

    Int32 EntryExitID;

    switch (CurrCommand)
    {
    case 2400:
        CollectParameters(2);
        if (ScriptParams[1] == 0)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        CPad::GetPad(ScriptParams[0])->bDisablePlayerDisplayVitalStats = LatestCmpFlagResult;
        return 0;
    case 2401:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nPedFlags.bKeepTasksAfterCleanUp = (ScriptParams[1] != 0);
        return 0;
    case 2402:
        return 0;
    case 2403:
        return 0;
    case 2404:
    {
        char pTitle[10];
        ReadTextLabelFromScript(TextLabel, 8);
        pTitle[0] = 0;
        if (strcasecmp(TextLabel, "DUMMY"))
        {
            strcpy(pTitle, TextLabel);
        }
        CollectParameters(7);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        float column_size = *(float *)&ScriptParams[2];
        int32 num_columns = ScriptParams[3];
        Bool bInput = ScriptParams[4];
        Bool bBorder = ScriptParams[5];
        int32 orientation = ScriptParams[6];
        NewX = NewX * (RsGlobal.screenWidth / 640.0f);
        column_size = column_size * (RsGlobal.screenHeight / 448.0f);
        NewY = NewY * (RsGlobal.screenHeight / 448.0f);
        ScriptParams[0] =
            CMenuSystem::CreateNewMenu(1, pTitle, NewX, NewY, column_size, num_columns, bInput, bBorder, orientation);
        StoreParameters(1);
    }
        return 0;
    case 2405:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pPed->GetPedIntelligence()->GetTaskSwim() != NULL);
        return 0;
    case 2406:
    {
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        CTaskSimpleSwim *pTaskSwim = pPed->GetPedIntelligence()->GetTaskSwim();
        ScriptParams[0] = pTaskSwim->m_nSwimState;
        StoreParameters(1);
    }
        return 0;
    case 2407:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ((CTaskComplexFacial *)pPed->GetPedIntelligence()->GetTaskSecondaryFacialComplex())
            ->SetRequest(7, ScriptParams[1], -1, 0);
        return 0;
    case 2408:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ((CTaskComplexFacial *)pPed->GetPedIntelligence()->GetTaskSecondaryFacialComplex())->StopAll();
        return 0;
    case 2409:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pVehicle->m_nVehicleFlags.bIsBig);
        return 0;
    case 2410:
        CollectParameters(1);
        CHeli::SwitchPoliceHelis(ScriptParams[0]);
        return 0;
    case 2411:
        CShopping::StoreVehicleMods();
        return 0;
    case 2412:
        CShopping::RestoreVehicleMods();
        return 0;
    case 2413:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ModelIndex = -1;
        switch (ScriptParams[1])
        {
        case 0:
            ModelIndex = pVehicle->GetUpgrade(0);
            break;
        case 1:
            ModelIndex = pVehicle->GetUpgrade(1);
            if (ModelIndex == -1)
                ModelIndex = pVehicle->GetUpgrade(2);
            break;
        case 2:
            ModelIndex = pVehicle->GetUpgrade(6);
            break;
        case 3:
            ModelIndex = pVehicle->GetUpgrade(8);
            if (ModelIndex == -1)
                ModelIndex = pVehicle->GetUpgrade(9);
            break;
        case 4:
            ModelIndex = pVehicle->GetUpgrade(10);
            break;
        case 5:
            ModelIndex = pVehicle->GetUpgrade(11);
            break;
        case 6:
            ModelIndex = pVehicle->GetUpgrade(12);
            break;
        case 7:
            ModelIndex = pVehicle->GetUpgrade(14);
            break;
        case 8:
            ModelIndex = pVehicle->GetUpgrade(15);
            break;
        case 9:
            ModelIndex = pVehicle->GetUpgrade(16);
            break;
        case 10:
            ModelIndex = pVehicle->GetUpgrade(17);
            break;
        case 11:
            break;
        case 12:
            ModelIndex = pVehicle->GetReplacementUpgrade(2);
            break;
        case 13:
            ModelIndex = pVehicle->GetReplacementUpgrade(19);
            break;
        case 14:
            ModelIndex = pVehicle->GetReplacementUpgrade(12);
            break;
        case 15:
            ModelIndex = pVehicle->GetReplacementUpgrade(13);
            break;
        case 16:
            ModelIndex = pVehicle->GetReplacementUpgrade(20);
            break;
        }
        ScriptParams[0] = ModelIndex;
        StoreParameters(1);
        return 0;
    case 2414:
    {
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex());
        int32 nHandlingIndex = pModelInfo->GetHandlingId();
        tHandlingData *pHandling = mod_HandlingManager.GetPointer(nHandlingIndex);
        bool bTemp = (pHandling->hFlags & HF_LOW_RIDER) != 0;
        UpdateCompareFlag(bTemp);
    }
        return 0;
    case 2415:
    {
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex());
        int32 nHandlingIndex = pModelInfo->GetHandlingId();
        tHandlingData *pHandling = mod_HandlingManager.GetPointer(nHandlingIndex);
        bool bTemp = (pHandling->hFlags & HF_STREET_RACER) != 0;
        UpdateCompareFlag(bTemp);
    }
        return 0;
    case 2416:
        CGameLogic::ForceDeathRestart();
        return 0;
    case 2417:
        CWaterLevel::SyncWater();
        return 0;
    case 2418:
        CollectParameters(4);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        SetCharCoordinates(pPed, NewX, NewY, NewZ, TRUE, FALSE);
        return 0;
    case 2419:
    {
        CollectParameters(1);
        int32 ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 5);
        if (ActualIndex >= 0 && ActualIndex < 60)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
    }
        return 0;
    case 2420:
        CGameLogic::ResetStuffUponResurrection();
        return 0;
    case 2421:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pVehicle->IsLawEnforcementVehicle())
        {
            LatestCmpFlagResult = TRUE;
        }
        else
        {
            ModelIndex = pVehicle->GetModelIndex();
            if (ModelIndex == 407 || ModelIndex == 544 || ModelIndex == 416)
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2422:
        CollectParameters(1);
        FXSystemIndex = ScriptParams[0];
        ActualIndex = CTheScripts::GetActualScriptThingIndex(FXSystemIndex, 1);
        if (ActualIndex >= 0)
        {
            if (CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem)
            {
                g_fxMan.DestroyFxSystem(CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem);
                CTheScripts::RemoveScriptEffectSystem(FXSystemIndex);
                if (IsThisAMissionScript)
                {
                    CTheScripts::MissionCleanUp.RemoveEntityFromList(FXSystemIndex, 4);
                }
            }
        }
        return 0;
    case 2423:
        CollectParameters(1);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (CWorld::Players[CWorld::PlayerInFocus].pPed && pObject)
        {
            const CVector PlayerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
            if (CTheScripts::ScriptsForBrains.IsObjectWithinBrainActivationRange(pObject, PlayerPos))
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2424:
    {
        CollectParameters(1);
        int iDecisionMakerIndex;
        if (ScriptParams[0] != -1)
        {
            iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 7);
        }
        else
        {
            iDecisionMakerIndex = -1;
        }
        TempID = CollectNextParameterWithoutIncreasingPC();
        if (CTheScripts::GetActualScriptThingIndex(TempID, 7) != -1)
        {
            ScriptParams[0] = TempID;
        }
        else
        {
            const int iCopy = CDecisionMakerTypes::GetDecisionMakerTypes()->CopyDecisionMaker(iDecisionMakerIndex, 0,
                                                                                              IsThisAMissionScript);
            TempID = CTheScripts::GetNewUniqueScriptThingIndex(iCopy, 7);
            ScriptParams[0] = TempID;
            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.AddEntityToList(TempID, 9);
            }
        }
        CTheScripts::ScriptResourceManager.AddToResourceManager(ScriptParams[0], 3, this);
        StoreParameters(1);
    }
        return 0;
    case 2425:
        return 0;
    case 2426:
    {
        CollectParameters(4);
        CVector vPosition;
        vPosition.x = *(float *)&ScriptParams[0];
        vPosition.y = *(float *)&ScriptParams[1];
        vPosition.z = *(float *)&ScriptParams[2];
        AudioEngine.ReportMissionAudioEvent(ScriptParams[3], vPosition);
    }
        return 0;
    case 2427:
    {
        CollectParameters(2);
        CObject *pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        AudioEngine.ReportMissionAudioEvent(ScriptParams[1], pObject);
    }
        return 0;
    case 2428:
        CollectParameters(2);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        AudioEngine.AttachMissionAudioToObject(ScriptParams[0] - 1, pObject);
        return 0;
    case 2429:
    {
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex());
        ScriptParams[0] = pModelInfo->m_numPossibleColours;
        StoreParameters(1);
    }
        return 0;
    case 2430:
        return 0;
    case 2431:
        return 0;
    case 2432:
    {
        CollectParameters(4);
        CVector vecPos;
        vecPos = CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);
        float fRadius = *(float *)&ScriptParams[3];
        gFireManager.ExtinguishPoint(vecPos, fRadius);
    }
        return 0;
    case 2433:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = ((CTrain *)pVehicle)->m_nTrainFlags.bDerailed;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2434:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nPedFlags.bForceDieInCar = ScriptParams[1];
        return 0;
    case 2435:
        CollectParameters(1);
        CPopulation::m_bOnlyCreateRandomGangMembers = (ScriptParams[0] == 0);
        return 0;
    case 2436:
    {
        CollectParameters(1);
        CObject *pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pObject->m_nModelIndex;
        StoreParameters(1);
    }
        return 0;
    case 2437:
    {
        Int16 NumOfEntities;
        CEntity *pEntityArray[16];
        CEntity *pClosestObj;
        float ClosestDist;
        CVector ObjPos, DiffVector;
        float Radius;
        UInt16 loop;
        float ObjDistance;
        Int32 ArrayIndex;

        CollectParameters(7);

        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];

        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }

        Radius = *(float *)&ScriptParams[3];
        ClosestDist = Radius * 2.0f;
        pClosestObj = NULL;
        ModelIndex = ScriptParams[4];
        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }

        CWorld::FindObjectsOfTypeInRange(ModelIndex, CVector(NewX, NewY, NewZ), Radius, TRUE, &NumOfEntities, 16,
                                         pEntityArray, TRUE, FALSE, FALSE, TRUE, TRUE);

        for (loop = 0; loop < NumOfEntities; loop++)
        {
            ObjPos = pEntityArray[loop]->GetPosition();
            DiffVector = ObjPos - CVector(NewX, NewY, NewZ);
            ObjDistance = DiffVector.Magnitude();

            if (ObjDistance < ClosestDist)
            {
                pClosestObj = pEntityArray[loop];
                ClosestDist = ObjDistance;
            }
        }

        pPed = CPools::GetPedPool().GetAt(ScriptParams[6]);

        if (pClosestObj)
        {
            if (ScriptParams[5])
                pPed->m_pNOCollisionVehicle = NULL;
            else
                pPed->m_pNOCollisionVehicle = pClosestObj;
        }
    }
        return 0;
    case 2438:
        gFireManager.ClearAllScriptFireFlags();
        return 0;
    case 2439:
    {
        CollectParameters(1);
        int nVehicleIndex = -1;
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle->AutoPilot.pObstructingEntity && pVehicle->AutoPilot.pObstructingEntity->GetIsTypeVehicle())
        {
            nVehicleIndex = CPools::GetVehiclePool().GetIndex((CVehicle *)pVehicle->AutoPilot.pObstructingEntity);
        }
        ScriptParams[0] = nVehicleIndex;
        StoreParameters(1);
    }
        return 0;
    case 2440:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pVehicle->GetRemapIndex();
        StoreParameters(1);
        return 0;
    case 2442:
        CollectParameters(1);
        temp_float = *(float *)&ScriptParams[0];
        CEventGunShot::ms_fGunShotSenseRangeForRiot2 = temp_float;
        return 0;
    case 2443:
    case 2444:
        pGlobalVar = GetPointerToScriptVariable(2);
        pGlobalVar2 = GetPointerToScriptVariable(2);

        string_length = strlen((char *)pGlobalVar);
        string_length2 = strlen((char *)pGlobalVar2);

        if (CurrCommand == 2443)
        {
            if (string_length + string_length2 > 15)
            {
                return 0;
            }
        }
        else
        {
            if (string_length + string_length2 > 7)
            {
                return 0;
            }
        }

        pResultString = GetPointerToScriptVariable(2);

        strcpy((char *)pResultString, (char *)pGlobalVar);
        strcat((char *)pResultString, (char *)pGlobalVar2);
        return 0;
    case 2445:
    {
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        float fOffset = ((CAutomobile *)pVehicle)->GetMovingCollisionOffset();
        ScriptParams[0] = *(Int32 *)&fOffset;
        StoreParameters(1);
    }
        return 0;
    case 2446:
        ReadTextLabelFromScript(TextLabel, 8);
        CollectParameters(2);
        CEntryExitManager::SetEntryExitFlag(TextLabel, ScriptParams[0], ScriptParams[1]);
        return 0;
    case 2447:
        return 0;
    case 2448:
        return 0;
    case 2449:
        CollectParameters(1);
        AudioEngine.PauseBeatTrack(ScriptParams[0]);
        return 0;
    case 2450:
        CollectParameters(2);
        if (ScriptParams[1] == 0)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        CPad::GetPad(ScriptParams[0])->bDisablePlayerCycleWeapon = LatestCmpFlagResult;
        return 0;
    case 2451:
        return 0;
    case 2452:
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        ThePaths.MarkRoadNodeAsDontWander(NewX, NewY, NewZ);
        return 0;
    case 2453:
        ThePaths.UnMarkAllRoadNodesAsDontWander();
        return 0;
    case 2454:
        CollectParameters(2);
        NewX = *(float *)&ScriptParams[1];
        ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 3);
        if (ActualIndex >= 0)
        {
            if (CTheScripts::ScriptCheckpointArray[ActualIndex].pCheckpoint)
            {
                CCheckpoints::SetHeading(CTheScripts::ScriptCheckpointArray[ActualIndex].pCheckpoint->m_nIdentifier,
                                         NewX);
            }
        }
        return 0;
    case 2455:
        CollectParameters(1);
        CStats::SetStatValue(228, ScriptParams[0]);
        return 0;
    case 2456:
        CollectParameters(1);
        CStats::IncrementStat(224, ScriptParams[0]);
        return 0;
    case 2457:
        return 0;
    case 2458:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pVehicle->SetUsesCollision(true);
            pVehicle->m_nPhysicalFlags.bDoGravity = TRUE;
        }
        else
        {
            pVehicle->SetUsesCollision(false);
            pVehicle->m_nPhysicalFlags.bDoGravity = FALSE;
        }
        return 0;
    case 2459:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CVehicleRecording::ChangeCarPlaybackToUseAI(pVehicle);
        return 0;
    case 2460:
        CollectParameters(3);
        temp_float = *(float *)&ScriptParams[1];
        temp_float2 = *(float *)&ScriptParams[2];

        TheCamera.AddShakeSimple(temp_float, ScriptParams[0], temp_float2);
        return 0;
    case 2461:
        UpdateCompareFlag(CPostEffects::m_bNightVision);
        return 0;
    case 2462:
        CollectParameters(1);
        CPopulation::m_bDontCreateRandomCops = (ScriptParams[0] == 0);
        return 0;
    case 2463:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        if (iPedID != -1)
        {
            CPools::GetPedPool().GetAt(iPedID)->m_nPedFlags.bIgnoreWeaponRange = ScriptParams[1];
        }
        else
        {
            pTask = new CTaskSimpleSetCharIgnoreWeaponRangeFlag(ScriptParams[1]);
            GivePedScriptedTask(iPedID, pTask, CurrCommand);
        }
    }
        return 0;
    case 2464:
        ScriptTaskPickUpObject(CurrCommand);
        return 0;
    case 2465:
    {
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        bool bAtSpeed = false;
        if (ScriptParams[1])
            bAtSpeed = true;
        if (pPed->GetPedIntelligence()->GetTaskSecondaryAttack())
        {
            if (pPed->GetPedIntelligence()->GetTaskSecondaryAttack()->GetTaskType() ==
                CTaskTypes::TASK_SIMPLE_HOLD_ENTITY)
            {
                CTaskSimpleHoldEntity *pTaskHold =
                    (CTaskSimpleHoldEntity *)pPed->GetPedIntelligence()->GetTaskSecondaryAttack();
                pTaskHold->DropEntity(pPed, bAtSpeed);
                pTaskHold->MakeAbortable(pPed, ABORT_PRIORITY_URGENT, NULL);
            }
        }
    }
        return 0;
    case 2466:
        CollectParameters(1);
        pObject = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        CTheScripts::CleanUpThisObject(pObject);
        if (pObject)
        {
            if (pObject->GetRwObject())
            {
                RpClumpForAllAtomics((RpClump *)pObject->m_pRwObject, CClumpModelInfo::SetAtomicRendererCB,
                                     (void *)CVisibilityPlugins::RenderFadingClumpCB);
            }
            pObject->m_nObjectFlags.bFadeOut = TRUE;
        }
        if (IsThisAMissionScript)
        {
            CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], 3);
        }
        return 0;
    case 2467:
        CollectParameters(1);
        CTheScripts::bDrawCrossHair = (EScriptCrossHair)(ScriptParams[0] != 0);
        return 0;
    case 2468:
    {
        char ThisNode[8], YesNode[8], NoNode[8];
        ReadTextLabelFromScript(ThisNode, 8);
        ReadTextLabelFromScript(YesNode, 8);
        ReadTextLabelFromScript(NoNode, 8);
        CollectParameters(3);
        CConversations::SetUpConversationNode(ThisNode, YesNode, NoNode, ScriptParams[0], ScriptParams[1],
                                              ScriptParams[2]);
    }
        return 0;
    case 2469:
        return 0;
    case 2470:
        CollectParameters(1);
        CTheScripts::RadarShowBlipOnAllLevels = (ScriptParams[0] != 0);
        return 0;
    case 2471:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nPedFlags.bDruggedUp = (ScriptParams[1] != 0);
        return 0;
    case 2472:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pPed)
        {
            if (pPed->m_nPedFlags.bRemoveHead)
            {
                if (pPed->m_nLimbRemoveIndex == 2)
                    LatestCmpFlagResult = TRUE;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2473:
    {
        char ClothesTextureName[15];
        UInt32 HashKey;
        ReadTextLabelFromScript(ClothesTextureName, 15);
        HashKey = CKeyGen::GetUppercaseKey(ClothesTextureName);
        ScriptParams[0] = HashKey;
        StoreParameters(1);
    }
        return 0;
    case 2474:
        ReadTextLabelFromScript(TextLabel, 8);
        CollectParameters(1);
        CConversations::SetUpConversationNode(TextLabel, NULL, NULL, ScriptParams[0], 0, 0);
        return 0;
    case 2475:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pPed = pVehicle->PickRandomPassenger();
        if (pPed)
        {
            pPed->Say(ScriptParams[1], 0, 1.0f, FALSE, FALSE, FALSE);
        }
        return 0;
    case 2476:
        CollectParameters(1);
        CTheScripts::HideAllFrontEndMapBlips = (ScriptParams[0] != 0);
        return 0;
    case 2477:
        CollectParameters(1);
        if (ScriptParams[0] != 4)
        {
            TheCamera.m_nCarZoom = ScriptParams[0];
        }
        return 0;
    case 2478:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pPed->m_nPedFlags.bInVehicle)
        {
            if (pPed->m_pMyVehicle->GetBaseVehicleType() == 6)
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2479:
        CollectParameters(4);
        CentreVec.x = *(float *)&ScriptParams[0];
        CentreVec.y = *(float *)&ScriptParams[1];
        CentreVec.z = *(float *)&ScriptParams[2];

        NewX = *(float *)&ScriptParams[3];

        CGameLogic::SetUpSkip(CentreVec, NewX, TRUE, NULL, FALSE);
        return 0;
    case 2480:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->m_nVehicleFlags.bConsideredByPlayer = (ScriptParams[1] != 0);
        return 0;
    case 2481:
        return 0;
    case 2482:
        CollectParameters(1);
        ScriptParams[0] = CPopulation::m_AppropriateLoadedCars.PickRandomCar(false, ScriptParams[0]);
        if (ScriptParams[0] == -1)
        {
            ScriptParams[1] = -1;
        }
        else
        {
            ScriptParams[1] = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(ScriptParams[0]))->GetVehicleList();
        }
        StoreParameters(2);
        return 0;
    case 2483:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pVehicle->m_eDoorLockState;
        StoreParameters(1);
        return 0;
    case 2484:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        EntryExitID = CEntryExitManager::FindNearestEntryExit(CVector2D(NewX, NewY), *(float *)&ScriptParams[2], -1);
        CEntryExitManager::SetEntryExitFlagWithIndex(EntryExitID, ScriptParams[3], ScriptParams[4]);
        return 0;
    case 2485:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nPedFlags.bSignalAfterKill = (ScriptParams[1] != 0);
        return 0;
    case 2486:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nPedFlags.bWantedByPolice = (ScriptParams[1] != 0);
        return 0;
    case 2487:
    {
        ReadTextLabelFromScript(TextLabel, 8);
        CollectParameters(1);
        Int16 ZoneIndex = CTheZones::FindZoneByLabelAndReturnIndex(TextLabel, ZONE_INFORMATION);
        if (ZoneIndex >= 0)
        {
            CTheZones::ZoneInfoArray[CTheZones::NavigationZoneArray[ZoneIndex].ZoneInfoIndex].bNoCops = ScriptParams[0];
        }
    }
        return 0;
    case 2488:
    {
        CollectParameters(8);
        CentreVec.x = *(float *)&ScriptParams[0];
        CentreVec.y = *(float *)&ScriptParams[1];
        CentreVec.z = *(float *)&ScriptParams[2];
        TempVec.x = *(float *)&ScriptParams[3];
        TempVec.y = *(float *)&ScriptParams[4];
        TempVec.z = *(float *)&ScriptParams[5];
        int32 num = ScriptParams[6];
        g_fx.AddBlood(CentreVec, TempVec, num, CPools::GetPedPool().GetAt(ScriptParams[7])->m_lightingFromCollision);
    }
        return 0;
    case 2489:
        CollectParameters(1);
        CHud::bScriptDontDisplayVehicleName = (ScriptParams[0] == 0);
        return 0;
    case 2490:
        CollectParameters(1);
        CHud::bScriptDontDisplayAreaName = (ScriptParams[0] == 0);
        return 0;
    case 2491:
    {
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        const eDoors iDoor = (eDoors)ScriptParams[1];
        UpdateCompareFlag(((CAutomobile *)pVehicle)->Damage.GetDoorStatus(iDoor) != 0);
    }
        return 0;
    case 2492:
        CollectParameters(4);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        SetCharCoordinates(pPed, NewX, NewY, NewZ, FALSE, FALSE);
        return 0;
    case 2493:
        CollectParameters(1);
        if (ScriptParams[0])
        {
            bIsThisAMiniGameScript = TRUE;
            CTheScripts::bMiniGameInProgress = TRUE;
            CTheScripts::bDisplayNonMiniGameHelpMessages = FALSE;
        }
        else
        {
            bIsThisAMiniGameScript = FALSE;
            CTheScripts::bMiniGameInProgress = FALSE;
            CTheScripts::bDisplayNonMiniGameHelpMessages = TRUE;
        }
        return 0;
    case 2494:
        UpdateCompareFlag(CTheScripts::bMiniGameInProgress);
        return 0;
    case 2495:
        CollectParameters(1);
        CTheScripts::ForceRandomCarModel = ScriptParams[0];
        return 0;
    case 2496:
    {
        CollectParameters(6);
        float fX1 = *(float *)&ScriptParams[0];
        float fY1 = *(float *)&ScriptParams[1];
        float fX2 = *(float *)&ScriptParams[2];
        float fY2 = *(float *)&ScriptParams[3];
        float fDist = *(float *)&ScriptParams[4];

        int32 CarPoolIndex = CPools::GetVehiclePool().GetSize();

        int32 RandomCarIndex = -1;

        while (CarPoolIndex-- && RandomCarIndex == -1)
        {
            pVehicle = CPools::GetVehiclePool().GetSlot(CarPoolIndex);
            if (pVehicle)
            {
                if (pVehicle->GetVehicleAppearance() == APR_CAR || pVehicle->GetVehicleAppearance() == APR_BIKE)
                {
                    if ((pVehicle->GetModelIndex() == ScriptParams[5] || ScriptParams[5] < 0) &&
                        pVehicle->CanBeDeleted())
                    {
                        if (IsVecIn2dAngledArea(pVehicle->GetPosition(), fX1, fY1, fX2, fY2, fDist) == TRUE)
                        {
                            RandomCarIndex = CPools::GetVehiclePool().GetIndex(pVehicle);
                        }
                    }
                }
            }
        }
        ScriptParams[0] = RandomCarIndex;
        StoreParameters(1);
    }
        return 0;
    case 2497:
        CollectParameters(1);
        CTheScripts::bAddNextMessageToPreviousBriefs = ScriptParams[0];
        return 0;
    case 2498:
        CDarkel::FailKillFrenzy();
        return 0;
    case 2499:
    {
        CollectParameters(6);
        float fX1 = *(float *)&ScriptParams[0];
        float fY1 = *(float *)&ScriptParams[1];
        float fZ1 = *(float *)&ScriptParams[2];
        float fX2 = *(float *)&ScriptParams[3];
        float fY2 = *(float *)&ScriptParams[4];
        float fZ2 = *(float *)&ScriptParams[5];

        // Each swap is one line (the line table has the tests two lines apart) and an inline function taking the
        // floats by reference (#1014): their addresses escape until the inliner, so InstCombine first turns the
        // parameter loads, only stored then, into integer copies, and the swaps become integer selects on both
        // builds. Any such inline function gives the same code and DWARF (it leaves no inlined-call entry); a macro
        // or an open-coded body gives float loads.
        if (fX1 > fX2)
            std::swap(fX1, fX2);
        if (fY1 > fY2)
            std::swap(fY1, fY2);
        if (fZ1 > fZ2)
            std::swap(fZ1, fZ2);

        int32 CarPoolIndex = CPools::GetVehiclePool().GetSize();
        // A bool set to true in the loop (an i1 `orr` and a final `and #1`): the DWARF's `DW_AT_const_value(1)` for
        // bFound is what this gives too (the initial false's DBG_VALUE is dropped).
        bool bFound = false;
        CVector VehiclePos;

        for (int32 i = 0; i < CarPoolIndex; i++)
        {
            pVehicle = CPools::GetVehiclePool().GetSlot(i);
            if (pVehicle)
            {
                if (pVehicle->IsLawEnforcementVehicle() && pVehicle->GetModelIndex() != 430)
                {
                    VehiclePos = pVehicle->GetPosition();
                    if (VehiclePos.x >= fX1 && VehiclePos.x <= fX2 && VehiclePos.y >= fY1 && VehiclePos.y <= fY2 &&
                        VehiclePos.z >= fZ1 && VehiclePos.z <= fZ2)
                    {
                        bFound = true;
                    }
                }
            }
        }
        UpdateCompareFlag(bFound);
    }
        return 0;
    }
    return -1;
}

bool IsVecIn2dAngledArea(CVector &vecPos, float TargetX1, float TargetY1, float TargetX2, float TargetY2,
                         float DistanceFrom1To4)
{
    float RadiansBetweenFirstTwoPoints = CGeneral::GetRadianAngleBetweenPoints(TargetX1, TargetY1, TargetX2, TargetY2);
    float RadiansBetweenPoints1and4 = RadiansBetweenFirstTwoPoints + HALFPI;

    while (RadiansBetweenPoints1and4 < 0.0f)
        RadiansBetweenPoints1and4 += TWOPI;

    while (RadiansBetweenPoints1and4 > TWOPI)
        RadiansBetweenPoints1and4 -= TWOPI;

    float TargetX3 = TargetX2 + (DistanceFrom1To4 * CMaths::Sin(RadiansBetweenPoints1and4));
    float TargetY3 = TargetY2 - (DistanceFrom1To4 * CMaths::Cos(RadiansBetweenPoints1and4));

    float TargetX4 = TargetX1 + (DistanceFrom1To4 * CMaths::Sin(RadiansBetweenPoints1and4));
    float TargetY4 = TargetY1 - (DistanceFrom1To4 * CMaths::Cos(RadiansBetweenPoints1and4));

    CVector2D vec1To2(TargetX2 - TargetX1, TargetY2 - TargetY1);
    CVector2D vec1To4(TargetX4 - TargetX1, TargetY4 - TargetY1);

    float DistanceFrom1To2 = vec1To2.Magnitude();
    float DistanceFrom1To4Test = vec1To4.Magnitude();

    CVector2D vec1ToPos(vecPos.x - TargetX1, vecPos.y - TargetY1);

    vec1To2.Normalise();
    float TestDistance = DotProduct(vec1ToPos, vec1To2);

    bool IsWithinRange = false;

    if (TestDistance >= 0.0f && TestDistance <= DistanceFrom1To2)
    {
        vec1To4.Normalise();
        TestDistance = DotProduct(vec1ToPos, vec1To4);

        if (TestDistance >= 0.0f && TestDistance <= DistanceFrom1To4Test)
            IsWithinRange = true;
    }

    if (CTheScripts::DbgFlag)
        CTheScripts::DrawDebugAngledSquare(TargetX1, TargetY1, TargetX2, TargetY2, TargetX3, TargetY3, TargetX4,
                                           TargetY4);

    return IsWithinRange;
}

bool IsVecIn3dAngledArea(CVector &vecPos, float TargetX1, float TargetY1, float TargetZ1, float TargetX2,
                         float TargetY2, float TargetZ2, float DistanceFrom1To4)
{
    if (TargetZ1 > TargetZ2)
    {
        float temp = TargetZ1;
        TargetZ1 = TargetZ2;
        TargetZ2 = temp;
    }

    if (vecPos.z >= TargetZ1 && vecPos.z <= TargetZ2)
        return IsVecIn2dAngledArea(vecPos, TargetX1, TargetY1, TargetX2, TargetY2, DistanceFrom1To4);
    return false;
}
