#include "script.h"
#include "pathfind.h"
#include "pickups.h"
#include "roadblocks.h"
#include "setpieces.h"
#include "cheat.h"
#include "../Animation/AnimManager.h"
#include "../Weapons/explosion.h"
#include "../Weapons/Weapon.h"
#include "../Renderer/mblur.h"
#include "../Core/ModelIndices.h"
#include "../Core/Timer.h"
#include "../Audio/AudioEngine.h"
#include "../Audio/PC/GameAudioEvents.h"
#include "../Animation/CutsceneMgr.h"
#include "../Audio/AEPedSpeechAudioEntity.h"
#include "../Clothes/clothes.h"
#include "../Collision/ColStore.h"
#include "../Core/Game.h"
#include "../Core/KeyGen.h"
#include "../Core/Pools.h"
#include "../Core/TimeCycle.h"
#include "../Core/Wanted.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Core/ropes.h"
#include "../Core/user.h"
#include "../FrontEnd/Radar.h"
#include "../FrontEnd/hud.h"
#include "../Maths/Maths.h"
#include "../Maths/Vector2D.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Peds/copped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedTaskRecord.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/population.h"
#include "../Renderer/Coronas.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/specialfx.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskEmergencyServices.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/Vehicle.h"

Int8 CRunningScript::ProcessCommands1200To1299(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CPed *pPed;
    CVehicle *pVehicle;
    CObject *pObj;
    CPlayerInfo *pPlayer;
    CVector TempCoors, NewCoors;
    float MinX, MinY;
    float MaxX, MaxY;
    float temp_float;
    float NewX, NewY, NewZ;
    float FirstX, FirstY, FirstZ;
    float SecondX, SecondY, SecondZ;
    float Generate1X, Generate1Y;
    float Generate2X, Generate2Y;
    GxtChar *pString;
    Char TextLabel[10];
    float HeadingLimit;
    float CarSpeed;
    Char AnimBlockName[16];
    CBaseModelInfo *pBaseInfo;
    Int32 *pGlobalVar, *pLocalVar;
    Int32 BlipIndex, ActualIndex;
    CNodeAddress Node1, Node2;
    float Orientation;
    Int32 AmmoTotal;
    CNodeAddress ResultNode;
    CAnimBlock *pAnimBlock;
    int32 AnimBlockIndex;
    float fMinHeightAboveTerrain, fLowestFlightHeight;

    switch (CurrCommand)
    {
    case 1200:
        pGlobalVar = GetPointerToScriptVariable(SCOPE_GLOBAL);
        CollectParameters(1);
        if (*pGlobalVar > ScriptParams[0])
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1201:
        pLocalVar = GetPointerToScriptVariable(SCOPE_LOCAL);
        CollectParameters(1);
        if (*pLocalVar > ScriptParams[0])
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1202:
        CollectParameters(1);
        pGlobalVar = GetPointerToScriptVariable(SCOPE_GLOBAL);
        if (ScriptParams[0] > *pGlobalVar)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1203:
        CollectParameters(1);
        pLocalVar = GetPointerToScriptVariable(SCOPE_LOCAL);
        if (ScriptParams[0] > *pLocalVar)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1204:
        pGlobalVar = GetPointerToScriptVariable(SCOPE_GLOBAL);
        CollectParameters(1);
        if (*pGlobalVar >= ScriptParams[0])
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1205:
        pLocalVar = GetPointerToScriptVariable(SCOPE_LOCAL);
        CollectParameters(1);
        if (*pLocalVar >= ScriptParams[0])
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1206:
        CollectParameters(1);
        pGlobalVar = GetPointerToScriptVariable(SCOPE_GLOBAL);
        if (ScriptParams[0] >= *pGlobalVar)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1207:
        CollectParameters(1);
        pLocalVar = GetPointerToScriptVariable(SCOPE_LOCAL);
        if (ScriptParams[0] >= *pLocalVar)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1208:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pPed->m_WeaponSlots[ScriptParams[1] - 1].m_eWeaponType;
        ScriptParams[1] = pPed->m_WeaponSlots[ScriptParams[1] - 1].m_nAmmoTotal;
        ScriptParams[2] = CPickups::ModelForWeapon((eWeaponType)ScriptParams[0]);
        StoreParameters(3);
        return 0;
    case 1209:
        CollectParameters(5);
        ThePaths.FindNodePairClosestToCoors(
            CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]), 0, &Node1,
            &Node2, &Orientation, *(float *)&ScriptParams[3], *(float *)&ScriptParams[4], true, true, false);
        if (Node1.IsEmpty())
        {
            ScriptParams[0] = 0;
            ScriptParams[1] = 0;
            ScriptParams[2] = 0;
            ScriptParams[3] = 0;
            ScriptParams[4] = 0;
            ScriptParams[5] = 0;
            ScriptParams[6] = 0;
            LatestCmpFlagResult = false;
        }
        else
        {
            CVector Temp = ThePaths.FindNodeCoorsForScript(Node1, NULL);
            *(float *)&ScriptParams[0] = Temp.x;
            *(float *)&ScriptParams[1] = Temp.y;
            *(float *)&ScriptParams[2] = Temp.z;
            bool bSuccess;
            Temp = ThePaths.FindNodeCoorsForScript(Node2, &bSuccess);
            if (bSuccess)
            {
                *(float *)&ScriptParams[3] = Temp.x;
                *(float *)&ScriptParams[4] = Temp.y;
                *(float *)&ScriptParams[5] = Temp.z;
                *(float *)&ScriptParams[6] = Orientation;
                LatestCmpFlagResult = true;
            }
            else
            {
                ScriptParams[0] = 0;
                ScriptParams[1] = 0;
                ScriptParams[2] = 0;
                ScriptParams[3] = 0;
                ScriptParams[4] = 0;
                ScriptParams[5] = 0;
                ScriptParams[6] = 0;
                LatestCmpFlagResult = false;
            }
        }
        StoreParameters(7);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1210:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CarSpeed = *(float *)&ScriptParams[1];
        pVehicle->m_vecMoveSpeed = pVehicle->GetMatrix().GetForward() * (CarSpeed / 60.0f);
        if ((pVehicle->pHandling->mFlags & MF_IS_HELI) && pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
            ((CAutomobile *)pVehicle)->m_aWheelAngularVelocity[1] = 0.22f;
        return 0;
    case 1211:
        CollectParameters(1);
        CGame::currArea = (eVisibleArea)ScriptParams[0];
        CStreaming::RemoveBuildingsNotInArea(ScriptParams[0]);
        return 0;
    case 1212:
        return 0;
    case 1213:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nVehicleFlags.bPartOfConvoy = true;
        else
            pVehicle->m_nVehicleFlags.bPartOfConvoy = false;
        return 0;
    case 1214:
    case 1215:
        return 0;
    case 1216:
    {
        CollectParameters(7);
        CVector Corner1(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);
        CVector Corner2(*(float *)&ScriptParams[3], *(float *)&ScriptParams[4], *(float *)&ScriptParams[5]);
        bool bGangRoadBlock = ScriptParams[6] != 0;
        CRoadBlocks::RegisterScriptRoadBlock(Corner1, Corner2, bGangRoadBlock);
        return 0;
    }
    case 1217:
        CRoadBlocks::ClearScriptRoadBlocks();
        return 0;
    case 1220:
        CollectParameters(4);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        TempCoors = CVector(NewX, NewY, NewZ);
        NewCoors = Multiply3x3(pPed->GetMatrix(), TempCoors);
        NewCoors += pPed->GetPosition();
        *(float *)&ScriptParams[0] = NewCoors.x;
        *(float *)&ScriptParams[1] = NewCoors.y;
        *(float *)&ScriptParams[2] = NewCoors.z;
        StoreParameters(3);
        return 0;
    case 1221:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = false;
        if (pPed)
        {
            if (pPed->m_nPedFlags.bHasBeenPhotographed)
            {
                pPed->m_nPedFlags.bHasBeenPhotographed = false;
                LatestCmpFlagResult = true;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1223:
        return 0;
    case 1224:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = false;
        if (pPed->m_nPedFlags.bInVehicle)
        {
            if (pPed->m_pMyVehicle->GetVehicleAppearance() == APR_PLANE ||
                pPed->m_pMyVehicle->GetVehicleAppearance() == APR_HELI)
                LatestCmpFlagResult = true;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1230:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        ActualIndex = CollectNextParameterWithoutIncreasingPC();
        CRadar::GetActualBlipArrayIndex(ActualIndex);
        BlipIndex =
            CRadar::SetShortRangeCoordBlip(BLIPTYPE_COORDS, CVector(NewX, NewY, NewZ), 5, BLIPDISPLAY_BOTH, ScriptName);
        CRadar::SetBlipSprite(BlipIndex, ScriptParams[3]);
        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    case 1232:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        Orientation = *(float *)&ScriptParams[1];
        Orientation = Orientation + 90.0f;
        Orientation = Orientation * PI / 180.0f;
        while (Orientation < 0.0f)
            Orientation += TWOPI;
        while (Orientation > TWOPI)
            Orientation -= TWOPI;
        ((CAutomobile *)pVehicle)->SetHeliOrientation(Orientation);
        return 0;
    case 1233:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ((CAutomobile *)pVehicle)->ClearHeliOrientation();
        return 0;
    case 1234:
        CollectParameters(6);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        fMinHeightAboveTerrain = *(float *)&ScriptParams[4];
        fLowestFlightHeight = *(float *)&ScriptParams[5];
        ((CAutomobile *)pVehicle)->TellPlaneToGoToCoors(NewX, NewY, NewZ, fMinHeightAboveTerrain, fLowestFlightHeight);
        return 0;
    case 1235:
    {
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        ResultNode = ThePaths.FindNthNodeClosestToCoors(CVector(NewX, NewY, NewZ), 0, 999999.9f, false, true,
                                                        ScriptParams[3] - 1, false, false, NULL);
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
    case 1237:
        CollectParameters(9);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        CCoronas::RegisterCorona((u_native)this + (u_native)PCPointer, NULL, ScriptParams[6], ScriptParams[7],
                                 ScriptParams[8], 255, CVector(NewX, NewY, NewZ), *(float *)&ScriptParams[3], 150.0f,
                                 ScriptParams[4], ScriptParams[5], CCoronas::CORREFL_SIMPLE, CCoronas::LOSCHECK_OFF,
                                 CCoronas::TRAIL_OFF, 0.0f, false, 0.2f, false, 15.0f, false, false);
        return 0;
    case 1238:
        CollectParameters(1);
        if (ScriptParams[0])
            CVehicle::bDisableRemoteDetonationOnContact = false;
        else
            CVehicle::bDisableRemoteDetonationOnContact = true;
        return 0;
    case 1239:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPhysicalFlags.bCoorsFrozenByScript = true;
        else
            pPed->m_nPhysicalFlags.bCoorsFrozenByScript = false;
        return 0;
    case 1240:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bDrownsInWater = true;
        else
            pPed->m_nPedFlags.bDrownsInWater = false;
        return 0;
    case 1241:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pObj->SetUsesCollisionRecords(true);
        else
            pObj->SetUsesCollisionRecords(false);
        return 0;
    case 1242:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (pObj->m_nNoOfCollisionRecords)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1243:
        CWorld::Players[CWorld::PlayerInFocus].BlowUpRCBuggy(false);
        return 0;
    case 1245:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = (Int32)pPed->m_nArmour;
        StoreParameters(1);
        return 0;
    case 1247:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nVehicleFlags.bHeliMinimumTilt = true;
        else
            pVehicle->m_nVehicleFlags.bHeliMinimumTilt = false;
        return 0;
    case 1248:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->AutoPilot.AISwitchToStraightLineDistance = ScriptParams[1];
        return 0;
    case 1249:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ((CAutomobile *)pVehicle)->PopBoot();
        return 0;
    case 1250:
        CollectParameters(2);
        return 0;
    case 1251:
        CollectParameters(3);
        CAEPedSpeechAudioEntity::SetCJMood(ScriptParams[1], ScriptParams[2], -1, -1, -1);
        return 0;
    case 1252:
        CollectParameters(2);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        CColStore::RequestCollision(CVector(NewX, NewY, 0.0f), CGame::currArea);
        return 0;
    case 1253:
    case 1254:
        LocateObjectCommand(CurrCommand);
        return 0;
    case 1255:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = false;
        if (pObj)
            LatestCmpFlagResult = pObj->m_nPhysicalFlags.bIsInWater;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1257:
    case 1258:
        ObjectInAreaCheckCommand(CurrCommand);
        return 0;
    case 1259:
    {
        CollectParameters(2);
        CTask *pTask = new CTaskSimpleDuckToggle(ScriptParams[1]);
        GivePedScriptedTask(ScriptParams[0], pTask, 1259);
        return 0;
    }
    case 1261:
        ReadTextLabelFromScript(AnimBlockName, 16);
        AnimBlockIndex = CAnimManager::GetAnimationBlockIndex(AnimBlockName);
        CStreaming::RequestAnimations(AnimBlockIndex, 4);
        CTheScripts::ScriptResourceManager.AddToResourceManager(AnimBlockIndex, 1, this);
        return 0;
    case 1262:
        ReadTextLabelFromScript(AnimBlockName, 16);
        pAnimBlock = CAnimManager::GetAnimationBlock(AnimBlockName);
        UpdateCompareFlag(pAnimBlock->m_loaded);
        return 0;
    case 1263:
        ReadTextLabelFromScript(AnimBlockName, 16);
        AnimBlockIndex = CAnimManager::GetAnimationBlockIndex(AnimBlockName);
        if (AnimBlockIndex != -1)
        {
            if (CTheScripts::ScriptResourceManager.RemoveFromResourceManager(AnimBlockIndex, 1, this))
                CStreaming::SetMissionDoesntRequireAnimations(AnimBlockIndex);
        }
        return 0;
    case 1264:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pPed->m_nFlags.bIsStaticWaitingForCollision);
        return 0;
    case 1265:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pVehicle->m_nFlags.bIsStaticWaitingForCollision);
        return 0;
    case 1268:
        CollectParameters(8);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        NewCoors = CVector(*(float *)&ScriptParams[2], *(float *)&ScriptParams[3], *(float *)&ScriptParams[4]);
        HeadingLimit = *(float *)&ScriptParams[6] * PI / 180.0f;
        pPed->AttachPedToEntity(pObj, NewCoors, ScriptParams[5], HeadingLimit, (eWeaponType)ScriptParams[7]);
        return 0;
    case 1269:
        return 0;
    case 1271:
    {
        UInt16 VarIndex = GetIndexOfGlobalVariable();
        CollectParameters(2);
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CUserDisplay::OnscnTimer.AddCounter(VarIndex, ScriptParams[0], TextLabel, ScriptParams[1] - 1);
        return 0;
    }
    case 1272:
        CollectParameters(13);
        MinX = *(float *)&ScriptParams[1];
        MinY = *(float *)&ScriptParams[2];
        MaxX = *(float *)&ScriptParams[3];
        MaxY = *(float *)&ScriptParams[4];
        Generate1X = *(float *)&ScriptParams[5];
        Generate1Y = *(float *)&ScriptParams[6];
        Generate2X = *(float *)&ScriptParams[7];
        Generate2Y = *(float *)&ScriptParams[8];
        FirstX = *(float *)&ScriptParams[9];
        FirstY = *(float *)&ScriptParams[10];
        SecondX = *(float *)&ScriptParams[11];
        SecondY = *(float *)&ScriptParams[12];
        CSetPieces::AddOne(ScriptParams[0], CVector2D(MinX, MinY), CVector2D(MaxX, MaxY),
                           CVector2D(Generate1X, Generate1Y), CVector2D(Generate2X, Generate2Y),
                           CVector2D(FirstX, FirstY), CVector2D(SecondX, SecondY));
        return 0;
    case 1273:
        CollectParameters(2);
        if (ScriptParams[1])
            CTimeCycle::StartExtraColour(ScriptParams[0] - 1, true);
        else
            CTimeCycle::StartExtraColour(ScriptParams[0] - 1, false);
        return 0;
    case 1274:
        CollectParameters(1);
        if (ScriptParams[0])
            CTimeCycle::StopExtraColour(true);
        else
            CTimeCycle::StopExtraColour(false);
        return 0;
    case 1276:
        CollectParameters(1);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        ScriptParams[0] = pPlayer->nBestCarTwoWheelsTimeMs;
        *(float *)&ScriptParams[1] = pPlayer->fBestCarTwoWheelsDistM;
        ScriptParams[2] = pPlayer->nBestBikeWheelieTimeMs;
        *(float *)&ScriptParams[3] = pPlayer->fBestBikeWheelieDistM;
        ScriptParams[4] = pPlayer->nBestBikeStoppieTimeMs;
        *(float *)&ScriptParams[5] = pPlayer->fBestBikeStoppieDistM;
        StoreParameters(6);
        pPlayer->nBestCarTwoWheelsTimeMs = 0;
        pPlayer->fBestCarTwoWheelsDistM = 0.0f;
        pPlayer->nBestBikeWheelieTimeMs = 0;
        pPlayer->fBestBikeWheelieDistM = 0.0f;
        pPlayer->nBestBikeStoppieTimeMs = 0;
        pPlayer->fBestBikeStoppieDistM = 0.0f;
        return 0;
    case 1278:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
        {
            if (ScriptParams[1] == 2)
                ScriptParams[1] = 0;
            else if (ScriptParams[1] == 3)
                ScriptParams[1] = 1;
            pVehicle->BurstTyre(ScriptParams[1], true);
        }
        else
            pVehicle->BurstTyre(ScriptParams[1], true);
        return 0;
    case 1280:
    {
        Char TextureName[16];
        CollectParameters(2);
        const int32 clothesId = ScriptParams[1];
        uint32 texKey = CWorld::Players[ScriptParams[0]].PlayerPedData.m_pClothes->GetTexture(clothesId);
        ReadTextLabelFromScript(TextureName, 16);
        if (texKey == CKeyGen::GetUppercaseKey(TextureName))
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    }
    case 1281:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        if (ScriptParams[1])
            pPlayer->bCanDoDriveBy = true;
        else
            pPlayer->bCanDoDriveBy = false;
        return 0;
    case 1283:
    {
        CollectParameters(5);
        const int iPedType = ScriptParams[0];
        const int iModelIndex = ScriptParams[1];
        NewX = *(float *)&ScriptParams[2];
        NewY = *(float *)&ScriptParams[3];
        NewZ = *(float *)&ScriptParams[4];
        CVector vRopePos(NewX, NewY, NewZ);
        const int iRopeID = CRopes::CreateRopeForSwatPed(vRopePos);
        pPed = CPopulation::AddPed((ePedType)iPedType, iModelIndex, vRopePos, true);
        CTask *pTask = new CTaskComplexUseSwatRope(iRopeID);
        pPed->GetPedIntelligence()->AddTaskPrimary(pTask, false);
        const int iVacantSlot = CPedScriptedTaskRecord::GetVacantSlot();
        CPedScriptedTaskRecord::ms_scriptedTasks[iVacantSlot].Set(pPed, 1283, pTask);
        pPed->SetCharCreatedBy(MISSION_CHAR);
        pPed->m_nPedFlags.bAllowMedicsToReviveMe = false;
        pPed->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
        TempCoors = pPed->GetPosition();
        CTheScripts::ClearSpaceForMissionEntity(TempCoors, pPed);
        if (IsThisAMissionScript)
            pPed->m_nFlags.bIsStaticWaitingForCollision = true;
        CPopulation::ms_nTotalMissionPeds++;
        ScriptParams[0] = CPools::GetPedPool().GetIndex(pPed);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    }
    case 1286:
        CollectParameters(3);
        CVehicleModelInfo::SetComponentsToUse(ScriptParams[1], ScriptParams[2]);
        return 0;
    case 1287:
        return 0;
    case 1288:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ((CAutomobile *)pVehicle)->CloseAllDoors();
        return 0;
    case 1289:
    {
        CVector2D vecFirst2D, vecSecond2D, vecDiff2D;
        CollectParameters(4);
        vecFirst2D.x = *(float *)&ScriptParams[0];
        vecFirst2D.y = *(float *)&ScriptParams[1];
        vecSecond2D.x = *(float *)&ScriptParams[2];
        vecSecond2D.y = *(float *)&ScriptParams[3];
        vecDiff2D = vecFirst2D - vecSecond2D;
        *(float *)&ScriptParams[0] = vecDiff2D.Magnitude();
        StoreParameters(1);
        return 0;
    }
    case 1290:
    {
        CVector vecFirst3D, vecSecond3D, vecDiff3D;
        CollectParameters(6);
        vecFirst3D.x = *(float *)&ScriptParams[0];
        vecFirst3D.y = *(float *)&ScriptParams[1];
        vecFirst3D.z = *(float *)&ScriptParams[2];
        vecSecond3D.x = *(float *)&ScriptParams[3];
        vecSecond3D.y = *(float *)&ScriptParams[4];
        vecSecond3D.z = *(float *)&ScriptParams[5];
        vecDiff3D = vecFirst3D - vecSecond3D;
        *(float *)&ScriptParams[0] = vecDiff3D.Magnitude();
        StoreParameters(1);
        return 0;
    }
    case 1291:
        return 0;
    case 1294:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        pObj->m_pNOCollisionVehicle = pVehicle;
        return 0;
    case 1295:
        ScriptParams[0] = CWanted::MaximumWantedLevel;
        StoreParameters(1);
        return 0;
    case 1298:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        if (CTheScripts::bDisplayNonMiniGameHelpMessages || bIsThisAMiniGameScript || !CTheScripts::bMiniGameInProgress)
        {
            CHud::SetHelpMessage(TextLabel, pString, false, true, false, 0);
            if (CTheScripts::bAddNextMessageToPreviousBriefs)
                CMessages::AddToPreviousBriefArray(TextLabel, pString, -1, -1, -1, -1, -1, -1, NULL);
        }
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 1299:
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands1300To1399(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CPed *pPed, *pSecondPed;
    CVehicle *pVehicle, *pSecondVehicle;
    CObject *pObj;
    CPlayerInfo *pPlayer;
    float NewX, NewY, NewZ;
    Char TextLabel[10];
    Int32 PickupIndex, BlipIndex, ActualIndex;
    CVector TempCoors;
    GxtChar *pString;
    Int32 CarPoolIndex, RandomCarIndex;
    CVector PlayerPos;

    switch (CurrCommand)
    {
    case 1301:
        return 0;
    case 1303:
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY) + 0.5f;
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        PickupIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CPickups::GetActualPickupIndex(PickupIndex);
        PickupIndex = CPickups::GenerateNewOne(CVector(NewX, NewY, NewZ), MI_PICKUP_PROPERTY, PICKUP_PROPERTY_LOCKED, 0,
                                               0, false, TextLabel);
        ScriptParams[0] = PickupIndex;
        StoreParameters(1);
        return 0;
    case 1304:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY) + 0.5f;
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        PickupIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CPickups::GetActualPickupIndex(PickupIndex);
        ScriptParams[0] = CPickups::GenerateNewOne(CVector(NewX, NewY, NewZ), MI_PICKUP_PROPERTY_FORSALE,
                                                   PICKUP_PROPERTY_FORSALE, ScriptParams[3], 0, false, TextLabel);
        StoreParameters(1);
        return 0;
    case 1305:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pVehicle->m_nPhysicalFlags.bInfiniteMass = true;
            pVehicle->m_nPhysicalFlags.bInfiniteMassFixed = true;
            pVehicle->m_nPhysicalFlags.bCoorsFrozenByScript = true;
            pVehicle->SkipPhysics();
            pVehicle->SetMoveSpeed(0.0f, 0.0f, 0.0f);
            pVehicle->SetTurnSpeed(0.0f, 0.0f, 0.0f);
        }
        else
        {
            pVehicle->m_nPhysicalFlags.bInfiniteMass = false;
            pVehicle->m_nPhysicalFlags.bInfiniteMassFixed = false;
            pVehicle->m_nPhysicalFlags.bCoorsFrozenByScript = false;
        }
        return 0;
    case 1306:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pSecondPed = CPools::GetPedPool().GetAt(ScriptParams[1]);
        LatestCmpFlagResult = false;
        if (pPed)
        {
            if (pPed->pLastDamageEntity)
            {
                if (pPed->pLastDamageEntity == pSecondPed)
                    LatestCmpFlagResult = true;
                if (pSecondPed->m_nPedFlags.bInVehicle)
                {
                    if (pPed->pLastDamageEntity == pSecondPed->m_pMyVehicle)
                        LatestCmpFlagResult = true;
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1307:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        LatestCmpFlagResult = false;
        if (pPed)
        {
            if (pPed->pLastDamageEntity)
            {
                if (pPed->pLastDamageEntity == pVehicle)
                    LatestCmpFlagResult = true;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1308:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1] != -1)
            pSecondPed = CPools::GetPedPool().GetAt(ScriptParams[1]);
        else
            pSecondPed = NULL;
        LatestCmpFlagResult = false;
        if (pVehicle)
        {
            if (pVehicle->pLastDamageEntity)
            {
                if (ScriptParams[1] == -1)
                {
                    if (pVehicle->pLastDamageEntity->GetIsTypePed())
                        LatestCmpFlagResult = true;
                }
                else
                {
                    if (pVehicle->pLastDamageEntity == pSecondPed)
                        LatestCmpFlagResult = true;
                    if (pSecondPed->m_nPedFlags.bInVehicle)
                    {
                        if (pVehicle->pLastDamageEntity == pSecondPed->m_pMyVehicle)
                            LatestCmpFlagResult = true;
                    }
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1309:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pSecondVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        LatestCmpFlagResult = false;
        if (pVehicle)
        {
            if (pVehicle->pLastDamageEntity)
            {
                if (ScriptParams[1] == -1)
                {
                    if (pVehicle->pLastDamageEntity->GetIsTypeVehicle())
                        LatestCmpFlagResult = true;
                }
                else
                {
                    if (pVehicle->pLastDamageEntity == pSecondVehicle)
                        LatestCmpFlagResult = true;
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1310:
        ScriptParams[0] = AudioEngine.GetCurrentRadioStationID() - 1;
        StoreParameters(1);
        return 0;
    case 1313:
    case 1314:
    case 1315:
    case 1316:
    case 1317:
        return 0;
    case 1318:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bStayInCarOnJack = true;
        else
            pPed->m_nPedFlags.bStayInCarOnJack = false;
        return 0;
    case 1324:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        pPlayer->PlayerPedData.m_nDrunkenness = ScriptParams[1];
        pPlayer->PlayerPedData.m_bFadeDrunkenness = false;
        if (pPlayer->PlayerPedData.m_nDrunkenness == 0)
            CMBlur::ClearDrunkBlur();
        return 0;
    case 1342:
        CollectParameters(5);
        CarPoolIndex = CPools::GetVehiclePool().GetSize();
        RandomCarIndex = -1;
        while (CarPoolIndex-- && RandomCarIndex == -1)
        {
            pVehicle = CPools::GetVehiclePool().GetSlot(CarPoolIndex);
            if (pVehicle)
            {
                if (pVehicle->GetVehicleAppearance() == APR_CAR || pVehicle->GetVehicleAppearance() == APR_BIKE)
                {
                    if ((pVehicle->GetModelIndex() == ScriptParams[4] || ScriptParams[4] < 0) &&
                        pVehicle->CanBeDeleted())
                    {
                        if (pVehicle->IsWithinArea(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1],
                                                   *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]))
                        {
                            RandomCarIndex = CPools::GetVehiclePool().GetIndex(pVehicle);
                            pVehicle->m_nVehicleFlags.bHasBeenOwnedByPlayer = true;
                        }
                    }
                }
            }
        }
        ScriptParams[0] = RandomCarIndex;
        StoreParameters(1);
        return 0;
    case 1343:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->m_nVehicleFlags.bTyresDontBurst = false;
        else
            pVehicle->m_nVehicleFlags.bTyresDontBurst = true;
        return 0;
    case 1344:
        return 0;
    case 1345:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (CTimer::GetTimeInMilliseconds() > pVehicle->TimeOfLastShotFired + 150)
        {
            CWeapon tempWeapon(WEAPONTYPE_MINIGUN, 5000);
            CVector vecFirePos = CAutomobile::vecHunterGunPos;
            vecFirePos = pVehicle->GetMatrix() * vecFirePos + pVehicle->m_vecMoveSpeed * CTimer::GetTimeStep();
            tempWeapon.FireInstantHit(pVehicle, &vecFirePos, &vecFirePos, NULL, NULL, NULL, false, true);
            tempWeapon.AddGunshell(pVehicle, vecFirePos, CVector2D(0.0f, 0.1f), 0.025f);
            AudioEngine.ReportWeaponEvent(AUDIO_EVENT_WEAPON_FIRE_PLANE, WEAPONTYPE_MINIGUN, pVehicle);
            pVehicle->TimeOfLastShotFired = CTimer::GetTimeInMilliseconds();
        }
        return 0;
    case 1349:
        return 0;
    case 1351:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        if (pPed->m_nPedFlags.bInVehicle)
            LatestCmpFlagResult = pPed->m_pMyVehicle->GetHasCollidedWith(pVehicle);
        else
            LatestCmpFlagResult = pPed->GetHasCollidedWith(pVehicle);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1352:
        return 0;
    case 1354:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bCanBeShotInVehicle = true;
        else
            pPed->m_nPedFlags.bCanBeShotInVehicle = false;
        return 0;
    case 1355:
        return 0;
    case 1356:
        ReadTextLabelFromScript(TextLabel, 8);
        TheText.LoadMissionText(TextLabel);
        return 0;
    case 1357:
        return 0;
    case 1358:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed)
            pPed->pLastDamageEntity = NULL;
        return 0;
    case 1359:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle)
            pVehicle->pLastDamageEntity = NULL;
        return 0;
    case 1360:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pObj->m_nPhysicalFlags.bInfiniteMass = true;
            pObj->m_nPhysicalFlags.bCoorsFrozenByScript = true;
        }
        else
        {
            pObj->m_nPhysicalFlags.bInfiniteMass = false;
            pObj->m_nPhysicalFlags.bCoorsFrozenByScript = false;
        }
        return 0;
    case 1361:
    case 1362:
        return 0;
    case 1365:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->ClearWeapon((eWeaponType)ScriptParams[1]);
        return 0;
    case 1366:
    case 1367:
        return 0;
    case 1371:
        return 0;
    case 1373:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        if (ScriptParams[1])
            pPlayer->FireProof = true;
        else
            pPlayer->FireProof = false;
        return 0;
    case 1374:
        CollectParameters(2);
        CWorld::Players[ScriptParams[0]].MaxHealth += ScriptParams[1];
        CWorld::Players[ScriptParams[0]].pPed->m_nHealth = CWorld::Players[ScriptParams[0]].MaxHealth;
        return 0;
    case 1375:
        CollectParameters(2);
        CWorld::Players[ScriptParams[0]].MaxArmour += ScriptParams[1];
        CWorld::Players[ScriptParams[0]].pPed->m_nArmour = CWorld::Players[ScriptParams[0]].MaxArmour;
        return 0;
    case 1376:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pPed = CPopulation::AddPedInCar(pVehicle, true, -1, 0, false, false);
        pPed->SetCharCreatedBy(MISSION_CHAR);
        pPed->GetPedIntelligence()->AddTaskPrimary(NULL, false);
        pPed->m_nPedFlags.bAllowMedicsToReviveMe = false;
        CPopulation::ms_nTotalMissionPeds++;
        ScriptParams[0] = CPools::GetPedPool().GetIndex(pPed);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    case 1377:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pPed = CPopulation::AddPedInCar(pVehicle, false, -1, ScriptParams[1], false, false);
        pPed->SetCharCreatedBy(MISSION_CHAR);
        pPed->m_nPedFlags.bAllowMedicsToReviveMe = false;
        CPopulation::ms_nTotalMissionPeds++;
        ScriptParams[0] = CPools::GetPedPool().GetIndex(pPed);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    case 1379:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        if (pPlayer->pPed->m_nPedFlags.bInVehicle)
        {
            if (pPlayer->pPed->m_WeaponSlots[WEAPONSLOT_TYPE_SMG].m_eWeaponType)
            {
                if (pPlayer->pPed->m_WeaponSlots[WEAPONSLOT_TYPE_SMG].m_nAmmoTotal < ScriptParams[1])
                    pPlayer->pPed->SetAmmo(pPlayer->pPed->m_WeaponSlots[WEAPONSLOT_TYPE_SMG].m_eWeaponType,
                                           ScriptParams[1]);
            }
            else
            {
                pPlayer->pPed->GiveWeapon(WEAPONTYPE_MICRO_UZI, ScriptParams[1], true);
                if (pPlayer->pPed->m_eStoredWeapon == WEAPONTYPE_UNIDENTIFIED)
                    pPlayer->pPed->m_eStoredWeapon = pPlayer->pPed->GetWeapon()->m_eWeaponType;
                pPlayer->pPed->SetCurrentWeapon(WEAPONTYPE_MICRO_UZI);
            }
        }
        return 0;
    case 1380:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->AutoPilot.SetMission(MISSION_HELI_CRASH_AND_BURN);
        return 0;
    case 1381:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        CExplosion::AddExplosion(NULL, NULL, (eExplosionType)ScriptParams[3], CVector(NewX, NewY, NewZ), 0, false,
                                 -1.0f, false);
        return 0;
    case 1382:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pObj->SetAreaCode(ScriptParams[1]);
        return 0;
    case 1384:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bNeverEverTargetThisPed = true;
        else
            pPed->m_nPedFlags.bNeverEverTargetThisPed = false;
        return 0;
    case 1385:
        return 0;
    case 1386:
        UpdateCompareFlag(CCutsceneMgr::WasCutsceneSkipped());
        return 0;
    case 1388:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = false;
        if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
        {
            if (pPed->m_pMyVehicle->IsLawEnforcementVehicle() && pPed->m_pMyVehicle->GetModelIndex() != 430)
                LatestCmpFlagResult = true;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1389:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1390:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1392:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        ActualIndex = CollectNextParameterWithoutIncreasingPC();
        CRadar::GetActualBlipArrayIndex(ActualIndex);
        BlipIndex = CRadar::SetShortRangeCoordBlip(BLIPTYPE_CONTACT, CVector(NewX, NewY, NewZ), 2, BLIPDISPLAY_BOTH,
                                                   ScriptName);
        CRadar::SetBlipSprite(BlipIndex, ScriptParams[3]);
        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    case 1394:
        CollectParameters(1);
        if (ScriptParams[0])
            CCheat::ActivateCheat(99);
        else
            CCheat::ClearCheat(99);
        return 0;
    case 1396:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pVehicle->m_nPhysicalFlags.bInfiniteMass = true;
            pVehicle->m_nPhysicalFlags.bCoorsFrozenByScript = true;
        }
        else
        {
            pVehicle->m_nPhysicalFlags.bInfiniteMass = false;
            pVehicle->m_nPhysicalFlags.bCoorsFrozenByScript = false;
            pVehicle->m_nNoOfStaticFrames = 0;
        }
        return 0;
    case 1397:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPhysicalFlags.bCoorsFrozenByScript = true;
        else
            pPed->m_nPhysicalFlags.bCoorsFrozenByScript = false;
        return 0;
    }
    return -1;
}
