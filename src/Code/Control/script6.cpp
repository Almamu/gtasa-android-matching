#include "script.h"
#include "cheat.h"
#include "gamelogic.h"
#include "pickups.h"
#include "remote.h"
#include "../Animation/CutsceneMgr.h"
#include "../Audio/AudioEngine.h"
#include "../Audio/RadioStations.h"
#include "../Core/Camera.h"
#include "../Core/Debug.h"
#include "../Core/Game.h"
#include "../Core/General.h"
#include "../Core/ModelIndices.h"
#include "../Core/Pad.h"
#include "../Core/Pools.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/fileMgr.h"
#include "../Core/localisation.h"
#include "../Core/player.h"
#include "../FrontEnd/Frontend.h"
#include "../FrontEnd/HID.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Peds/copped.h"
#include "../Peds/PedGeometryAnalyser.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/credits.h"
#include "../Renderer/specialfx.h"
#include "../Task/TaskCarAccessories.h"
#include "../Task/TaskCarUtils.h"
#include "../Task/TaskTypes.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/Vehicle.h"
#include "../skeleton/skeleton.h"
#include <stdio.h>
#include <string.h>

// defined in GameState.cpp (no header declares it)
extern "C" int missionReplaySetting;

void LoadMissionScript(int scriptIndex)
{
    const char *ScriptName;
    CRunningScript *pNewOne;
    Int32 SeekPosition;

    if (CTheScripts::NumberOfExclusiveMissionScripts > 0)
    {
        if (scriptIndex >= 65533)
            scriptIndex = 65535 - scriptIndex;
        else
            return;
    }

    CTimer::Suspend();

    SeekPosition = CTheScripts::MultiScriptArray[scriptIndex].StartOfScriptIndex;

    CFileMgr::ChangeDir("\\");

    CFileMgr::SetDir("");

    if (!CGame::bMissionPackGame)
    {
        u_native id = CFileMgr::OpenFile("data\\script\\mainV1.scm", "rb");
        CFileMgr::Seek(id, SeekPosition, 0);
        CFileMgr::ReadBytes(id, (char *)&CTheScripts::ScriptSpace[270000], 69000);
        CFileMgr::CloseFile(id);

        CTheScripts::WipeLocalVariableMemoryForMissionScript();
        pNewOne = CTheScripts::StartNewScript(&CTheScripts::ScriptSpace[270000]);

        pNewOne->IsThisAMissionScript = TRUE;
        pNewOne->ThisMustBeTheOnlyMissionRunning = TRUE;
        pNewOne->BaseAddressOfThisScript = &CTheScripts::ScriptSpace[270000];

        CTheScripts::bAlreadyRunningAMissionScript = TRUE;

        CGameLogic::ClearSkip(false);
    }

    CTimer::Resume();
}

bool CRunningScript::ThisIsAValidRandomCop(uint32 PedModelIndex, Int32 CopFlag, Int32 SwatFlag, Int32 FBIFlag,
                                           Int32 ArmyFlag, Int32 MiamiViceFlag)
{
    switch (PedModelIndex)
    {
    case 280:
    case 281:
    case 282:
    case 284:
        if (CopFlag)
            return true;
        break;
    case 285:
        if (SwatFlag)
            return true;
        break;
    case 286:
        if (FBIFlag)
            return true;
        break;
    case 287:
        if (ArmyFlag)
            return true;
        break;
    }
    return false;
}

bool CRunningScript::ThisIsAValidRandomPed(uint32 PedType, Int32 CivilianFlag, Int32 GangFlag, Int32 CriminalFlag)
{
    switch (PedType)
    {
    case PEDTYPE_CIVMALE:
    case PEDTYPE_CIVFEMALE:
        if (CivilianFlag)
            return true;
        break;
    case PEDTYPE_GANG1:
    case PEDTYPE_GANG2:
    case PEDTYPE_GANG3:
    case PEDTYPE_GANG4:
    case PEDTYPE_GANG5:
    case PEDTYPE_GANG6:
    case PEDTYPE_GANG7:
    case PEDTYPE_GANG8:
    case PEDTYPE_GANG9:
        if (GangFlag)
            return true;
        break;
    case PEDTYPE_CRIMINAL:
    case PEDTYPE_PROSTITUTE:
        if (CriminalFlag)
            return true;
        break;
    }
    return false;
}

Int8 CRunningScript::ProcessCommands1000To1099(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CPed *pPed;
    CVehicle *pVehicle;
    CObject *pObj;
    CPlayerInfo *pPlayer;
    CVector TempCoors, NewCoors;
    CVector TempVec;
    float MinX, MinY, MinZ;
    float MaxX, MaxY, MaxZ;
    float temp_float;
    float NewX, NewY, NewZ;
    int loop;
    float NewTraction;
    float Distance;
    Int32 IntegerDistance;

    switch (CurrCommand)
    {
    case 1000:
        return 0;
    case 1002:
        return 0;
    case 1003:
        CMessages::ClearSmallMessagesOnly();
        return 0;
    case 1005:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            ((CAutomobile *)pVehicle)->m_nAutomobileFlags.bDoesNotGetDamagedUpsideDown = true;
        else
            ((CAutomobile *)pVehicle)->m_nAutomobileFlags.bDoesNotGetDamagedUpsideDown = false;
        return 0;
    case 1006:
        CollectParameters(1);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        UpdateCompareFlag(pPlayer->pPed->CanPlayerStartMission() != FALSE);
        return 0;
    case 1007:
        CollectParameters(1);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        CPad::GetPad(ScriptParams[0])->DisableControlsCutscenes();
        pPlayer->MakePlayerSafe(true, 10000.0f);
        CCutsceneMgr::SetProcessingCutscene();
        return 0;
    case 1008:
        CollectParameters(1);
        if (ScriptParams[0])
            CTheScripts::UseTextCommands = 2;
        else
            CTheScripts::UseTextCommands = 1;
        return 0;
    case 1011:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pVehicle->m_colour1;
        ScriptParams[1] = pVehicle->m_colour2;
        StoreParameters(2);
        return 0;
    case 1012:
        CollectParameters(1);
        if (ScriptParams[0])
            CWorld::SetAllCarsCanBeDamaged(true);
        else
        {
            CWorld::SetAllCarsCanBeDamaged(false);
            CWorld::ExtinguishAllCarFiresInArea(FindPlayerCoors(-1), 4000.0f);
        }
        return 0;
    case 1013:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->SetCanBeDamaged(true);
        else
        {
            pVehicle->ExtinguishCarFire();
            pVehicle->SetCanBeDamaged(false);
        }
        return 0;
    case 1021:
        CollectParameters(2);
        CPad::GetPad(ScriptParams[0])->SetDrunkInputDelay(ScriptParams[1]);
        return 0;
    case 1022:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_MoneyCarried = ScriptParams[1];
        pPed->m_nPedFlags.bMoneyHasBeenGivenByScript = true;
        return 0;
    case 1024:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        TempVec = CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]);
        TempCoors = Multiply3x3(pObj->GetMatrix(), TempVec);
        TempCoors += pObj->GetPosition();
        *(CVector *)&ScriptParams[0] = TempCoors;
        StoreParameters(3);
        return 0;
    case 1031:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        TempVec = CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]);
        TempCoors = Multiply3x3(pVehicle->GetMatrix(), TempVec);
        TempCoors += pVehicle->GetPosition();
        *(CVector *)&ScriptParams[0] = TempCoors;
        StoreParameters(3);
        return 0;
    case 1033:
        return 0;
    case 1035:
        return 0;
    case 1036:
        UpdateCompareFlag(CLocalisation::GermanGame() != FALSE);
        return 0;
    case 1037:
        CollectParameters(1);
        AudioEngine.ClearMissionAudio(ScriptParams[0] - 1);
        return 0;
    case 1044:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        pPlayer->bFreeHealthCare = ScriptParams[1] != 0;
        return 0;
    case 1046:
        return 0;
    case 1047:
    {
        CRunningScript *pNewOne;
        Int32 SeekPosition;

        CollectParameters(1);

        if (CTheScripts::NumberOfExclusiveMissionScripts > 0)
        {
            if (ScriptParams[0] < 65533)
                return 0;
            ScriptParams[0] = 65535 - ScriptParams[0];
        }

        CTimer::Suspend();

        SeekPosition = CTheScripts::MultiScriptArray[ScriptParams[0]].StartOfScriptIndex;

        CFileMgr::ChangeDir("\\");

        if (CGame::bMissionPackGame)
        {
            Int32 SizeRead = 0;

            while (SizeRead < 1 && FrontEndMenuManager.CheckMissionPackValidMenu())
            {
                CFileMgr::SetDirMyDocuments();

                sprintf(gString, "MPACK//MPACK%d//SCR.SCM", CGame::bMissionPackGame);
                u_native id = CFileMgr::OpenFile(gString, "rb");

                if (id)
                {
                    CFileMgr::Seek(id, SeekPosition, 0);
                    SizeRead = CFileMgr::ReadBytes(id, (char *)&CTheScripts::ScriptSpace[270000], 69000);
                    CFileMgr::CloseFile(id);
                }
            }

            if (SizeRead >= 1)
            {
                CTheScripts::WipeLocalVariableMemoryForMissionScript();
                pNewOne = CTheScripts::StartNewScript(&CTheScripts::ScriptSpace[270000]);

                pNewOne->IsThisAMissionScript = TRUE;
                pNewOne->ThisMustBeTheOnlyMissionRunning = TRUE;
                pNewOne->BaseAddressOfThisScript = &CTheScripts::ScriptSpace[270000];

                CTheScripts::bAlreadyRunningAMissionScript = TRUE;

                CGameLogic::ClearSkip(false);
            }
        }

        CFileMgr::SetDir("");

        if (!CGame::bMissionPackGame)
        {
            u_native id = CFileMgr::OpenFile("data\\script\\mainV1.scm", "rb");
            CFileMgr::Seek(id, SeekPosition, 0);
            CFileMgr::ReadBytes(id, (char *)&CTheScripts::ScriptSpace[270000], 69000);
            CFileMgr::CloseFile(id);

            CTheScripts::WipeLocalVariableMemoryForMissionScript();
            pNewOne = CTheScripts::StartNewScript(&CTheScripts::ScriptSpace[270000]);

            pNewOne->IsThisAMissionScript = TRUE;
            pNewOne->ThisMustBeTheOnlyMissionRunning = TRUE;
            pNewOne->BaseAddressOfThisScript = &CTheScripts::ScriptSpace[270000];

            CTheScripts::bAlreadyRunningAMissionScript = TRUE;

            CGameLogic::ClearSkip(false);
        }

        CTimer::Resume();

        missionReplaySetting = 0;
        return 0;
    }
    case 1048:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pObj->m_nFlags.bDrawLast = true;
        else
            pObj->m_nFlags.bDrawLast = false;
        return 0;
    case 1050:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = 0;
        for (loop = 0; loop < 13; loop++)
        {
            if (pPed->m_WeaponSlots[loop].m_eWeaponType == ScriptParams[1])
                ScriptParams[0] = pPed->m_WeaponSlots[loop].m_nAmmoTotal;
        }
        StoreParameters(1);
        return 0;
    case 1053:
        CollectParameters(1);
        TheCamera.SetNearClipScript(*(float *)&ScriptParams[0]);
        return 0;
    case 1054:
        CollectParameters(1);
        if (ScriptParams[0] != -1)
        {
            // the script's channels are eRadioStations less one (no police band): the user track player becomes
            // radio off (spelling ours: the DWARF only says the unit names an eRadioStations value)
            if (ScriptParams[0] == RS_MP3 - 1)
                ScriptParams[0] = RS_OFF - 1;
            AudioEngine.RetuneRadio(ScriptParams[0] + 1);
        }
        return 0;
    case 1059:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        NewTraction = *(float *)&ScriptParams[1];
        if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
            ((CAutomobile *)pVehicle)->m_fExtraTractionMult = NewTraction;
        else
            ((CBike *)pVehicle)->m_fExtraTractionMult = NewTraction;
        return 0;
    case 1060:
        if (CLocalisation::Metric())
            UpdateCompareFlag(TRUE);
        else
            UpdateCompareFlag(FALSE);
        return 0;
    case 1061:
        CollectParameters(1);
        Distance = *(float *)&ScriptParams[0];
        *(float *)&ScriptParams[0] = Distance / 0.3f;
        StoreParameters(1);
        return 0;
    case 1064:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->AutoPilot.AvoidLevelTransitions = true;
        else
            pVehicle->AutoPilot.AvoidLevelTransitions = false;
        return 0;
    case 1067:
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

        CWorld::ClearPedsFromArea(MinX, MinY, MinZ, MaxX, MaxY, MaxZ);
        return 0;
    case 1068:
        CollectParameters(1);
        CStats::SetStatValue(TOTAL_MISSIONS, ScriptParams[0]);
        return 0;
    case 1069:
        CollectParameters(1);
        IntegerDistance = ScriptParams[0];
        Distance = IntegerDistance / 0.3f;
        ScriptParams[0] = Distance;
        StoreParameters(1);
        return 0;
    case 1070:
        CollectParameters(2);
        CStats::RegisterFastestTime(ScriptParams[0], ScriptParams[1]);
        return 0;
    case 1071:
        return 0;
    case 1072:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];
        pPed = CPools::GetPedPool().GetAt(iPedID);
        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
        int iTargetDoor = 0;
        const int iSeat = ScriptParams[2];
        if (iSeat >= 0)
            iTargetDoor = CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(*pVehicle, iSeat);
        pPed->GetPedIntelligence()->FlushImmediately(false);
        CTaskSimpleCarSetPedInAsPassenger task(pVehicle, iTargetDoor, NULL);
        task.SetIsWarpingPedIntoCar();
        task.ProcessPed(pPed);
        return 0;
    }
    case 1073:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (ScriptParams[1] < pVehicle->m_nMaxPassengers)
        {
            if (pVehicle->pPassengers[ScriptParams[1]] == NULL)
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1074:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ScriptParams[0] = CPools::GetPedPool().GetIndex(pVehicle->pPassengers[ScriptParams[1]]);
        StoreParameters(1);
        return 0;
    case 1075:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bChrisCriminal = true;
        else
            pPed->m_nPedFlags.bChrisCriminal = false;
        return 0;
    case 1076:
        CCredits::Start();
        return 0;
    case 1077:
        CCredits::Stop();
        return 0;
    case 1078:
        UpdateCompareFlag(CCredits::AreCreditsDone());
        return 0;
    case 1084:
        CollectParameters(1);
        if (ScriptParams[0])
            TheCamera.SetIgnoreFadingForMusic(false);
        else
            TheCamera.SetIgnoreFadingForMusic(true);
        return 0;
    case 1086:
        return 0;
    case 1087:
        return 0;
    case 1088:
        return 0;
    case 1089:
        CollectParameters(1);
        ScriptParams[0] = CPools::GetVehiclePool().GetAt(ScriptParams[0])->GetModelIndex();
        StoreParameters(1);
        return 0;
    case 1093:
        UpdateCompareFlag(CCheat::IsCheatActive(CCheat::STRONGGRIP_CHEAT) ||
                          CCheat::IsCheatActive(CCheat::BACKTOTHEFUTURE_CHEAT) ||
                          CCheat::IsCheatActive(CCheat::FLYINGFISH_CHEAT));
        return 0;
    case 1094:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bNoCriticalHits = false;
        else
            pPed->m_nPedFlags.bNoCriticalHits = true;
        return 0;
    case 1096:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        LatestCmpFlagResult = FALSE;
        if (pPed->m_nPedFlags.bInVehicle)
        {
            if (pPed->m_pMyVehicle == pVehicle)
            {
                CTask *pTask = pPed->GetPedIntelligence()->GetTaskActiveSimplest();
                if (pTask && (pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_CAR_DRIVE ||
                              pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY))
                    LatestCmpFlagResult = TRUE;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1097:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pPed->m_nPedFlags.bInVehicle)
        {
            CTask *pTask = pPed->GetPedIntelligence()->GetTaskActiveSimplest();
            if (pTask && (pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_CAR_DRIVE ||
                          pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY))
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1099:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (!pPed->m_nPedFlags.bInVehicle)
        {
            if (pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER) ==
                    NULL &&
                pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) == NULL)
                LatestCmpFlagResult = TRUE;
            else
                LatestCmpFlagResult = FALSE;
        }
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands1100To1199(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CPed *pPed;
    CVehicle *pVehicle;
    CObject *pObj;
    CPlayerInfo *pPlayer;
    CVector TempCoors;
    CVector TempVec;
    float temp_float;
    float NewX, NewY, NewZ;
    Char FileName[50];
    UInt8 CharLoop;
    GxtChar *pString;
    Char TextLabel[10];
    UInt32 loop;
    float HeadingLimit;
    CRunningScript *pCurrent, *pNextOne;
    float PercentageToStopMoving, PercentageToCatchUp;
    UInt8 NumberOfFollowers;
    CBaseModelInfo *pBaseInfo;
    Bool8 bPickupFound;
    CPad *pPad;
    Int32 *pGlobalVar, *pLocalVar;
    Int32 ActualIndex, PickupIndex;
    float fLowestFlightHeight, fMinHeightAboveTerrain;

    switch (CurrCommand)
    {
    case 1101:
        return 0;
    case 1104:
        return 0;
    case 1105:
        return 0;
    case 1107:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        CWorld::Remove(pObj);
        pObj->SetOrientation(*(float *)&ScriptParams[1] * PI / 180.0f, *(float *)&ScriptParams[2] * PI / 180.0f,
                             *(float *)&ScriptParams[3] * PI / 180.0f);
        pObj->UpdateRwMatrix();
        pObj->UpdateRwFrame();
        CWorld::Add(pObj);
        return 0;
    case 1108:
        *(float *)&ScriptParams[0] = TheCamera.Cams[2].Source.x;
        *(float *)&ScriptParams[1] = TheCamera.Cams[2].Source.y;
        *(float *)&ScriptParams[2] = TheCamera.Cams[2].Source.z;
        StoreParameters(3);
        return 0;
    case 1111:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        pPed = CPools::GetPedPool().GetAt(ScriptParams[1]);
        LatestCmpFlagResult = FALSE;
        if (pPlayer->pPed->GetWeaponLockOnTarget())
        {
            if (pPlayer->pPed->GetWeaponLockOnTarget()->GetIsTypePed())
            {
                if (pPlayer->pPed->GetWeaponLockOnTarget() == pPed)
                    LatestCmpFlagResult = TRUE;
            }
        }
        if (CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD &&
            pPlayer->pPed->GetPadFromPlayer()->GetTarget(false) == true)
        {
            if (pPlayer->pPed->m_pMouseLockOnRecruitPed && pPlayer->pPed->m_pMouseLockOnRecruitPed == pPed)
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1112:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        LatestCmpFlagResult = FALSE;
        if (pPlayer->pPed->GetWeaponLockOnTarget())
        {
            if (pPlayer->pPed->GetWeaponLockOnTarget()->GetIsTypeObject())
            {
                if (pPlayer->pPed->GetWeaponLockOnTarget() == pObj)
                    LatestCmpFlagResult = TRUE;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1113:
        ReadTextLabelFromScript(FileName, 8);
        for (CharLoop = 0; CharLoop < 8; CharLoop++)
        {
            if (FileName[CharLoop] >= 'A' && FileName[CharLoop] <= 'Z')
                FileName[CharLoop] = FileName[CharLoop] - 'A' + 'a';
        }
        pCurrent = CTheScripts::pActiveScripts;
        while (pCurrent)
        {
            pNextOne = pCurrent->pNext;
            if (strcmp(pCurrent->ScriptName, FileName) == 0)
            {
                pCurrent->RemoveScriptFromList(&CTheScripts::pActiveScripts);
                pCurrent->AddScriptToList(&CTheScripts::pIdleScripts);
                pCurrent->ShutdownThisScript();
            }
            pCurrent = pNextOne;
        }
        return 0;
    case 1114:
        if (CTheScripts::NumberOfIntroTextLinesThisFrame < 96)
        {
            CollectParameters(2);
            ReadTextLabelFromScript(TextLabel, 8);
            pString = TheText.Get(TextLabel);
            {
                float x = *(float *)&ScriptParams[0];
                float y = *(float *)&ScriptParams[1];
                float width = 1.0f, height = 1.0f;

                CorrectAspect(x, y, width, height);

                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtX =
                    x / (RsGlobal.screenWidth / 640.0f);
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtY =
                    y / (RsGlobal.screenHeight / 448.0f);
            }
            CollectParameters(1);

            strncpy(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextLabel,
                    TextLabel, 8);
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert1 = ScriptParams[0];
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert2 = -1;
            CTheScripts::NumberOfIntroTextLinesThisFrame++;
        }
        return 0;
    case 1115:
        if (CTheScripts::NumberOfIntroTextLinesThisFrame < 96)
        {
            CollectParameters(2);
            ReadTextLabelFromScript(TextLabel, 8);
            pString = TheText.Get(TextLabel);
            {
                float x = *(float *)&ScriptParams[0];
                float y = *(float *)&ScriptParams[1];
                float width = 1.0f, height = 1.0f;

                CorrectAspect(x, y, width, height);

                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtX =
                    x / (RsGlobal.screenWidth / 640.0f);
                CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextAtY =
                    y / (RsGlobal.screenHeight / 448.0f);
            }
            CollectParameters(2);

            strncpy(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextLabel,
                    TextLabel, 8);
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert1 = ScriptParams[0];
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert2 = ScriptParams[1];
            CTheScripts::NumberOfIntroTextLinesThisFrame++;
        }
        return 0;
    case 1116:
        CTheScripts::FailCurrentMission = 2;
        return 0;
    case 1117:
        return 0;
    case 1120:
        CollectParameters(2);
        PercentageToStopMoving = *(float *)&ScriptParams[0];
        PercentageToCatchUp = 100.0f - PercentageToStopMoving;
        TheCamera.SetParametersForScriptInterpolation(PercentageToStopMoving, PercentageToCatchUp, ScriptParams[1]);
        return 0;
    case 1123:
        TempCoors.x = TheCamera.Cams[2].Source.x + TheCamera.Cams[2].Front.x;
        *(float *)&ScriptParams[0] = TempCoors.x;
        TempCoors.y = TheCamera.Cams[2].Source.y + TheCamera.Cams[2].Front.y;
        *(float *)&ScriptParams[1] = TempCoors.y;
        TempCoors.z = TheCamera.Cams[2].Source.z + TheCamera.Cams[2].Front.z;
        *(float *)&ScriptParams[2] = TempCoors.z;
        StoreParameters(3);
        return 0;
    case 1124:
        CollectParameters(8);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        NewX = *(float *)&ScriptParams[2];
        NewY = *(float *)&ScriptParams[3];
        NewZ = *(float *)&ScriptParams[4];
        HeadingLimit = *(float *)&ScriptParams[6] * PI / 180.0f;
        pPed->AttachPedToEntity(pVehicle, CVector(NewX, NewY, NewZ), ScriptParams[5], HeadingLimit,
                                (eWeaponType)ScriptParams[7]);
        return 0;
    case 1125:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed)
        {
            if (pPed->m_pAttachToEntity)
                pPed->DettachPedFromEntity();
        }
        return 0;
    case 1126:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->AutoPilot.bAlwaysInFastLane = true;
        else
            pVehicle->AutoPilot.bAlwaysInFastLane = false;
        return 0;
    case 1127:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed)
            pPed->LastDamagedWeaponType = -1;
        return 0;
    case 1128:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle)
            pVehicle->LastDamagedWeaponType = -1;
        return 0;
    case 1129:
        return 0;
    case 1132:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle->pDriver)
            ScriptParams[0] = CPools::GetPedPool().GetIndex(pVehicle->pDriver);
        else
            ScriptParams[0] = -1;
        StoreParameters(1);
        return 0;
    case 1133:
    {
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(pPed);
        if (pPedGroup && pPedGroup->GetGroupMembership()->IsLeader(pPed) == true)
            NumberOfFollowers = pPedGroup->GetGroupMembership()->CountMembersExcludingLeader();
        else
            NumberOfFollowers = 0;
        ScriptParams[0] = NumberOfFollowers;
        StoreParameters(1);
        return 0;
    }
    case 1134:
        CollectParameters(6);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        CRemote::GivePlayerRemoteControlledCar(NewX, NewY, NewZ, *(float *)&ScriptParams[4] * PI / 180.0f,
                                               ScriptParams[5]);
        return 0;
    case 1136:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pPed->GetWeapon()->m_eWeaponType;
        StoreParameters(1);
        return 0;
    case 1137:
    case 1138:
    case 1139:
    case 1140:
    case 1141:
    case 1142:
        LocateCharObjectCommand(CurrCommand);
        return 0;
    case 1143:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->AutoPilot.TempAction = ScriptParams[1];
        pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + ScriptParams[2];
        return 0;
    case 1146:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
        {
            if (pPed->m_pMyVehicle->GetVehicleAppearance() == APR_BIKE)
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1152:
    {
        ePedType PedType;
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        PedType = (ePedType)ScriptParams[1];
        const int N = CEntityScanner::MAX_NUM_ENTITIES;
        CEntity **ppNearbyEntities = pPed->GetPedIntelligence()->GetNearbyPeds();
        LatestCmpFlagResult = FALSE;
        for (loop = 0; loop < N; loop++)
        {
            CEntity *pNearbyEntity = ppNearbyEntities[loop];
            if (pNearbyEntity)
            {
                CPed *pNearbyPed = (CPed *)pNearbyEntity;
                if (!pNearbyPed->IsAlive() && CPedGeometryAnalyser::CanPedTargetPed(*pPed, *pNearbyPed, true))
                {
                    LatestCmpFlagResult = TRUE;
                    break;
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    }
    case 1153:
        return 0;
    case 1154:
        return 0;
    case 1156:
        CollectParameters(1);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        if (pPlayer->pRemoteVehicle)
            ScriptParams[0] = CPools::GetVehiclePool().GetIndex(pPlayer->pRemoteVehicle);
        else
            ScriptParams[0] = -1;
        StoreParameters(1);
        return 0;
    case 1157:
        UpdateCompareFlag(TRUE);
        return 0;
    case 1160:
        CollectParameters(1);
        pBaseInfo = CModelInfo::GetModelInfo(ScriptParams[0]);
        if (pBaseInfo)
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1161:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            if (pPed)
                pPed->DisablePedSpeech(false);
        }
        else
        {
            if (pPed)
                pPed->EnablePedSpeech();
        }
        return 0;
    case 1162:
        CollectParameters(1);
        if (ScriptParams[0])
            CVehicle::bDisableRemoteDetonation = false;
        else
            CVehicle::bDisableRemoteDetonation = true;
        return 0;
    case 1163:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->ForcedRandomSeed = ScriptParams[1];
        return 0;
    case 1164:
    {
        CVector vecFirst, vecDiff;
        UInt32 PickupIndex;

        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];

        vecFirst = CVector(NewX, NewY, NewZ);

        bPickupFound = FALSE;
        for (PickupIndex = 0; PickupIndex < NUMPICKUPS; PickupIndex++)
        {
            if (CPickups::aPickUps[PickupIndex].Type != PICKUP_NONE)
            {
                vecDiff = CPickups::aPickUps[PickupIndex].GetCoors() - vecFirst;
                if (vecDiff.Magnitude() < 0.5f)
                {
                    bPickupFound = TRUE;
                    break;
                }
            }
        }
        UpdateCompareFlag(bPickupFound);
        return 0;
    }
    case 1167:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->ClearWeapons();
        return 0;
    case 1169:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        for (loop = 0; loop < 13; loop++)
        {
            if (pPed->m_WeaponSlots[loop].m_eWeaponType == ScriptParams[1])
            {
                LatestCmpFlagResult = TRUE;
                break;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1171:
        return 0;
    case 1172:
        CollectParameters(1);
        pPad = CPad::GetPad(ScriptParams[0]);
        {
            CVector2D vec(0.0f, 0.0f);
            pPad->GetLeftAnalogue(&vec);
            ScriptParams[0] = vec.x;
            ScriptParams[1] = vec.y;
            pPad->GetRightAnalogue(&vec);
            ScriptParams[2] = vec.x;
            ScriptParams[3] = vec.y;
        }
        StoreParameters(4);
        return 0;
    case 1173:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = pVehicle->m_pFire != NULL;
        if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
            LatestCmpFlagResult |= ((CAutomobile *)pVehicle)->Damage.GetEngineStatus() > 224;
        LatestCmpFlagResult |= pVehicle->m_nHealth < 250.0f;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1174:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
        {
            if (ScriptParams[1] == 4)
            {
                LatestCmpFlagResult = FALSE;
                for (loop = 0; loop < 2; loop++)
                {
                    if (((CBike *)pVehicle)->m_nWheelStatus[loop] == DT_WHEEL_BURST)
                        LatestCmpFlagResult = TRUE;
                }
            }
            else
            {
                if (ScriptParams[1] == 2)
                    ScriptParams[1] = 0;
                else if (ScriptParams[1] == 3)
                    ScriptParams[1] = 1;
                LatestCmpFlagResult = ((CBike *)pVehicle)->m_nWheelStatus[ScriptParams[1]] == DT_WHEEL_BURST;
            }
        }
        else
        {
            if (ScriptParams[1] == 4)
            {
                LatestCmpFlagResult = FALSE;
                for (loop = 0; loop < 4; loop++)
                {
                    if (((CAutomobile *)pVehicle)->Damage.GetWheelStatus(loop) == DT_WHEEL_BURST)
                        LatestCmpFlagResult = TRUE;
                }
            }
            else
                LatestCmpFlagResult =
                    ((CAutomobile *)pVehicle)->Damage.GetWheelStatus(ScriptParams[1]) == DT_WHEEL_BURST;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1180:
        return 0;
    case 1182:
        return 0;
    case 1183:
        return 0;
    case 1185:
        return 0;
    case 1186:
        CollectParameters(6);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        fMinHeightAboveTerrain = *(float *)&ScriptParams[4];
        fLowestFlightHeight = *(float *)&ScriptParams[5];
        ((CAutomobile *)pVehicle)->TellHeliToGoToCoors(NewX, NewY, NewZ, fMinHeightAboveTerrain, fLowestFlightHeight);
        return 0;
    case 1187:
        pGlobalVar = GetPointerToScriptVariable(SCOPE_GLOBAL);
        CollectParameters(1);
        if (*pGlobalVar == ScriptParams[0])
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1188:
        pLocalVar = GetPointerToScriptVariable(SCOPE_LOCAL);
        CollectParameters(1);
        if (*pLocalVar == ScriptParams[0])
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1189:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->CreateDeadPedPickupCoors(&NewX, &NewY, &NewZ);
        *(float *)&ScriptParams[0] = NewX;
        *(float *)&ScriptParams[1] = NewY;
        *(float *)&ScriptParams[2] = NewZ;
        StoreParameters(3);
        return 0;
    case 1190:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
            NewZ += 0.5f;
        }
        PickupIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CPickups::GetActualPickupIndex(PickupIndex);
        ScriptParams[0] = CPickups::GenerateNewOne(CVector(NewX, NewY, NewZ), MI_PICKUP_REVENUE, PICKUP_ASSET_REVENUE,
                                                   ScriptParams[3], ScriptParams[4], false, NULL);
        StoreParameters(1);
        return 0;
    case 1191:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pPed->m_nPedFlags.bInVehicle)
        {
            if (pPed->m_pMyVehicle->GetVehicleAppearance() == APR_BOAT)
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1193:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pPed->m_nPedFlags.bInVehicle)
        {
            if (pPed->m_pMyVehicle->GetVehicleAppearance() == APR_HELI)
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1195:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pPed->m_nPedFlags.bInVehicle)
        {
            if (pPed->m_pMyVehicle->GetVehicleAppearance() == APR_PLANE)
                LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1197:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pPed)
            LatestCmpFlagResult = pPed->m_nPhysicalFlags.bIsInWater;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1198:
        pGlobalVar = GetPointerToScriptVariable(SCOPE_GLOBAL);
        CollectParameters(1);
        *pGlobalVar = ScriptParams[0];
        return 0;
    case 1199:
        pLocalVar = GetPointerToScriptVariable(SCOPE_LOCAL);
        CollectParameters(1);
        *pLocalVar = ScriptParams[0];
        return 0;
    }
    return -1;
}
