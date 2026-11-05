#include "script.h"
#include "carctrl.h"
#include "pathfind.h"
#include "restart.h"
#include "../Animation/CutsceneMgr.h"
#include "../Audio/AudioEngine.h"
#include "../Core/Camera.h"
#include "../Core/Pad.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/Wanted.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Core/user.h"
#include "../Core/zones.h"
#include "../FrontEnd/Radar.h"
#include "../Maths/Maths.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/CivilianPed.h"
#include "../Peds/EmergencyPed.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/copped.h"
#include "../Peds/population.h"
#include "../Renderer/Shadows.h"
#include "../Renderer/weather.h"
#include "../Task/TaskCarAccessories.h"
#include "../Task/TaskCarUtils.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/cargen.h"
#include "../Weapons/WeaponInfo.h"
#include <string.h>

Int8 CRunningScript::ProcessCommands300To399(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CVehicle *pVehicle;
    CPed *pPed;
    CVector TempCoors;
    CObject *pObj;
    Char ZoneLabel[10];
    UInt64 FindZoneInt;
    Int32 BlipIndex;
    Int32 ActualIndex;
    float NewX, NewY, NewZ;
    float CosOfRot, SinOfRot;
    float fHeading;
    float NewHeading;

    switch (CurrCommand)
    {
    case 311:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(ScriptParams[1] == pVehicle->GetModelIndex());
        return 0;
    case 331:
    {
        Int32 CarGeneratorIndex;

        CollectParameters(12);
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ > -100.0f)
            NewZ += 0.015f;
        CarGeneratorIndex = CTheCarGenerators::CreateCarGenerator(
            *(float *)&ScriptParams[0], *(float *)&ScriptParams[1], NewZ, *(float *)&ScriptParams[3], ScriptParams[4],
            ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9], ScriptParams[10],
            ScriptParams[11], 0, true);
        ScriptParams[0] = CarGeneratorIndex;
        StoreParameters(1);
        return 0;
    }
    case 332:
    {
        CCarGenerator *CurrCarGen;

        CollectParameters(2);
        CurrCarGen = CTheCarGenerators::GetCarGenerator(ScriptParams[0]);
        if (ScriptParams[1] == 0)
            CurrCarGen->SwitchOff();
        else if (ScriptParams[1] > 100)
            CurrCarGen->SwitchOn();
        else
            CurrCarGen->GenerateNumber(ScriptParams[1]);
        return 0;
    }
    case 334:
    {
        UInt16 VarIndex;

        VarIndex = GetIndexOfGlobalVariable();
        CollectParameters(1);
        if (ScriptParams[0])
            CUserDisplay::OnscnTimer.AddClock(VarIndex, NULL, true);
        else
            CUserDisplay::OnscnTimer.AddClock(VarIndex, NULL, false);
        return 0;
    }
    case 335:
    {
        UInt16 VarIndex;

        VarIndex = GetIndexOfGlobalVariable();
        CUserDisplay::OnscnTimer.ClearClock(VarIndex);
        return 0;
    }
    // an empty case (lines 977-1010 are free between 335 and 337): SimplifyCFG drops it and moves the last case (399)
    // into its slot, which gives the original's literal pool order; unconfirmed which value it was
    case 336:
        break;
    case 337:
    {
        UInt16 VarIndex;

        VarIndex = GetIndexOfGlobalVariable();
        CUserDisplay::OnscnTimer.ClearCounter(VarIndex);
        return 0;
    }
    case 340:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ReadTextLabelFromScript(ZoneLabel, 8);
        FindZoneInt = 0;
        strcpy((Char *)&FindZoneInt, ZoneLabel);
        if (pPed->IsPlayer())
        {
        }
        if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
            TempCoors = pPed->m_pMyVehicle->GetPosition();
        else
            TempCoors = pPed->GetPosition();
        UpdateCompareFlag(CTheZones::DoesPointLieWithinZoneWithGivenName(&TempCoors, FindZoneInt, ZONE_NAVIGATION) !=
                          FALSE);
        return 0;
    case 344:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle)
            TheCamera.TakeControl(pVehicle, ScriptParams[1], ScriptParams[2], 1);
        return 0;
    case 345:
        CollectParameters(3);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed)
        {
            if (pPed->IsPlayer())
                TheCamera.TakeControl(NULL, ScriptParams[1], ScriptParams[2], 1);
            else
                TheCamera.TakeControl(pPed, ScriptParams[1], ScriptParams[2], 1);
        }
        return 0;
    case 346:
        TheCamera.Restore();
        return 0;
    case 347:
        CollectParameters(3);
        CPad::GetPad(ScriptParams[0])->StartShake(ScriptParams[1], ScriptParams[2], 0);
        return 0;
    case 349:
        CollectParameters(1);
        CTimer::SetTimeScale(*(float *)&ScriptParams[0]);
        return 0;
    case 351:
        CollectParameters(6);
        TheCamera.SetCamPositionForFixedMode(
            CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]),
            CVector(*(float *)&ScriptParams[3], *(float *)&ScriptParams[4], *(float *)&ScriptParams[5]));
        return 0;
    case 352:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        TheCamera.TakeControlNoEntity(CVector(NewX, NewY, NewZ), ScriptParams[3], 1);
        return 0;
    case 353:
        CollectParameters(3);
        BlipIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CRadar::GetActualBlipArrayIndex(BlipIndex);
        ScriptParams[0] = CRadar::SetEntityBlip(BLIPTYPE_CAR, ScriptParams[0], ScriptParams[1],
                                                (eBlipDisplay)ScriptParams[2], ScriptName);
        StoreParameters(1);
        return 0;
    case 354:
        return 0;
    case 356:
        CollectParameters(1);
        CRadar::ClearBlip(ScriptParams[0]);
        return 0;
    case 357:
        CollectParameters(2);
        CRadar::ChangeBlipColour(ScriptParams[0], ScriptParams[1]);
        return 0;
    case 358:
        return 0;
    case 359:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        BlipIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CRadar::GetActualBlipArrayIndex(BlipIndex);
        ScriptParams[0] = CRadar::SetCoordBlip(BLIPTYPE_COORDS, CVector(NewX, NewY, NewZ), ScriptParams[3],
                                               (eBlipDisplay)ScriptParams[4], ScriptName);
        StoreParameters(1);
        return 0;
    case 360:
        CollectParameters(2);
        CRadar::ChangeBlipScale(ScriptParams[0], ScriptParams[1]);
        return 0;
    case 361:
        CollectParameters(3);
        TheCamera.SetFadeColour(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
        return 0;
    case 362:
        CollectParameters(2);
        TheCamera.Fade(ScriptParams[0] / 1000.0f, ScriptParams[1]);
        if (ScriptParams[1] == 1)
        {
            if (IsThisAMissionScript)
                CTheScripts::bScriptHasFadedOut = false;
        }
        else
        {
            if (IsThisAMissionScript)
                CTheScripts::bScriptHasFadedOut = true;
        }
        return 0;
    case 363:
        UpdateCompareFlag(TheCamera.GetFading() != FALSE);
        return 0;
    case 364:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        NewHeading = *(float *)&ScriptParams[3];
        BlipIndex = ScriptParams[4];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        CRestart::AddHospitalRestartPoint(CVector(NewX, NewY, NewZ), NewHeading, BlipIndex);
        return 0;
    case 365:
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        NewHeading = *(float *)&ScriptParams[3];
        BlipIndex = ScriptParams[4];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        CRestart::AddPoliceRestartPoint(CVector(NewX, NewY, NewZ), NewHeading, BlipIndex);
        return 0;
    case 366:
        CollectParameters(4);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        NewHeading = *(float *)&ScriptParams[3];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        CRestart::OverrideNextRestart(CVector(NewX, NewY, NewZ), NewHeading);
        return 0;
    case 367:
        CollectParameters(10);
        TempCoors.x = *(float *)&ScriptParams[1];
        TempCoors.y = *(float *)&ScriptParams[2];
        TempCoors.z = *(float *)&ScriptParams[3];

        if (*(float *)&ScriptParams[4] == 0.0f)
        {
            CosOfRot = *(float *)&ScriptParams[5];
            SinOfRot = 0.0f;
        }
        else
        {
            CosOfRot = CMaths::Cos(*(float *)&ScriptParams[4]);
            SinOfRot = CMaths::Sin(*(float *)&ScriptParams[4]);
            CosOfRot = CosOfRot * *(float *)&ScriptParams[5];
            SinOfRot = SinOfRot * *(float *)&ScriptParams[5];
        }
        CShadows::StoreShadowToBeRendered(ScriptParams[0], &TempCoors, -SinOfRot, CosOfRot, CosOfRot, SinOfRot,
                                          ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9]);
        return 0;
    case 370:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bInVehicle)
            pVehicle = pPed->m_pMyVehicle;
        else
            pVehicle = NULL;
        if (pVehicle)
            fHeading = pVehicle->GetHeading();
        else
            fHeading = pPed->GetHeading();
        fHeading = fHeading * 180.0f / PI;
        if (fHeading < 0.0f)
            fHeading += 360.0f;
        if (fHeading > 360.0f)
            fHeading -= 360.0f;
        *(float *)&ScriptParams[0] = fHeading;
        StoreParameters(1);
        return 0;
    case 371:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        NewHeading = *(float *)&ScriptParams[1];
        if (NewHeading < 0.0f)
            NewHeading += 360.0f;
        if (NewHeading > 360.0f)
            NewHeading -= 360.0f;
        if (pPed->m_nPedFlags.bInVehicle)
            pVehicle = pPed->m_pMyVehicle;
        else
            pVehicle = NULL;
        if (!pVehicle)
        {
            pPed->m_fCurrentHeading = NewHeading * PI / 180.0f;
            pPed->m_fDesiredHeading = NewHeading * PI / 180.0f;
            pPed->SetHeading(NewHeading * PI / 180.0f);
            pPed->UpdateRwMatrix();
        }
        return 0;
    case 372:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        fHeading = pVehicle->GetHeading();
        fHeading = fHeading * 180.0f / PI;
        if (fHeading < 0.0f)
            fHeading += 360.0f;
        if (fHeading > 360.0f)
            fHeading -= 360.0f;
        *(float *)&ScriptParams[0] = fHeading;
        StoreParameters(1);
        return 0;
    case 373:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        NewHeading = *(float *)&ScriptParams[1];
        if (NewHeading < 0.0f)
            NewHeading += 360.0f;
        if (NewHeading > 360.0f)
            NewHeading -= 360.0f;
        pVehicle->SetHeading(NewHeading * PI / 180.0f);
        pVehicle->UpdateRwMatrix();
        return 0;
    case 374:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        fHeading = pObj->GetHeading();
        fHeading = fHeading * 180.0f / PI;
        if (fHeading < 0.0f)
            fHeading += 360.0f;
        if (fHeading > 360.0f)
            fHeading -= 360.0f;
        *(float *)&ScriptParams[0] = fHeading;
        StoreParameters(1);
        return 0;
    case 375:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        CWorld::Remove(pObj);
        NewHeading = *(float *)&ScriptParams[1];
        if (NewHeading < 0.0f)
            NewHeading += 360.0f;
        if (NewHeading > 360.0f)
            NewHeading -= 360.0f;
        pObj->SetHeading(NewHeading * PI / 180.0f);
        pObj->UpdateRwMatrix();
        pObj->UpdateRwFrame();
        CWorld::Add(pObj);
        return 0;
    case 377:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        if (pPed->m_nPedFlags.bInVehicle)
            pVehicle = pPed->m_pMyVehicle;
        else
            pVehicle = NULL;
        if (pVehicle)
            LatestCmpFlagResult = pVehicle->GetHasCollidedWith(pObj);
        else
            LatestCmpFlagResult = pPed->GetHasCollidedWith(pObj);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 379:
        CollectParameters(3);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->SetAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
        return 0;
    case 384:
    {
        Int8 ArgType;
        UInt16 VarIndex;

        ArgType = CTheScripts::ReadInt8FromScript(PCPointer);
        VarIndex = CTheScripts::ReadUInt16FromScript(PCPointer);
        CTheScripts::OnAMissionFlag = VarIndex;
        return 0;
    }
    case 385:
        return 0;
    case 388:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pPed->m_nHealth > ScriptParams[1]);
        return 0;
    case 389:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pVehicle->m_nHealth > ScriptParams[1]);
        return 0;
    case 390:
        CollectParameters(1);
        BlipIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CRadar::GetActualBlipArrayIndex(BlipIndex);
        BlipIndex = CRadar::SetEntityBlip(BLIPTYPE_CAR, ScriptParams[0], 0, BLIPDISPLAY_BOTH, ScriptName);
        CRadar::ChangeBlipScale(BlipIndex, 3);
        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    case 391:
        CollectParameters(1);
        BlipIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CRadar::GetActualBlipArrayIndex(BlipIndex);
        BlipIndex = CRadar::SetEntityBlip(BLIPTYPE_CHAR, ScriptParams[0], 1, BLIPDISPLAY_BOTH, ScriptName);
        CRadar::ChangeBlipScale(BlipIndex, 3);
        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    case 392:
        CollectParameters(1);
        BlipIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CRadar::GetActualBlipArrayIndex(BlipIndex);
        BlipIndex = CRadar::SetEntityBlip(BLIPTYPE_OBJECT, ScriptParams[0], 6, BLIPDISPLAY_BOTH, ScriptName);
        CRadar::ChangeBlipScale(BlipIndex, 3);
        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    case 393:
        return 0;
    case 394:
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        BlipIndex = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CRadar::GetActualBlipArrayIndex(BlipIndex);
        BlipIndex = CRadar::SetCoordBlip(BLIPTYPE_COORDS, CVector(NewX, NewY, NewZ), 5, BLIPDISPLAY_BOTH, ScriptName);
        CRadar::ChangeBlipScale(BlipIndex, 3);
        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    case 395:
        CollectParameters(2);
        CRadar::ChangeBlipDisplay(ScriptParams[0], (eBlipDisplay)ScriptParams[1]);
        return 0;
    case 396:
    {
        CVector vPosition;

        CollectParameters(4);
        vPosition.x = *(float *)&ScriptParams[0];
        vPosition.y = *(float *)&ScriptParams[1];
        vPosition.z = *(float *)&ScriptParams[2];
        AudioEngine.ReportMissionAudioEvent(ScriptParams[3], vPosition);
        return 0;
    }
    case 397:
        CollectParameters(4);
        StoreParameters(1);
        return 0;
    case 398:
        CollectParameters(1);
        return 0;
    case 399:
        CollectParameters(1);
        UpdateCompareFlag(CTheScripts::UpsideDownCars.HasCarBeenUpsideDownForAWhile(ScriptParams[0]) != FALSE);
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands400To499(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CVehicle *pVehicle;
    CPed *pPed;
    CObject *pObj;
    CPlayerInfo *pPlayer;
    CVector TempCoors;
    GxtChar *pString;
    Char TextLabel[10];
    float NewX, NewY, NewZ;
    float MinX, MaxX, MinY, MaxY, MinZ, MaxZ;
    UInt32 loop;
    Int32 WeaponSlot;

    switch (CurrCommand)
    {
    case 400:
        CollectParameters(1);
        CTheScripts::UpsideDownCars.AddCarToCheck(ScriptParams[0]);
        return 0;
    case 401:
        CollectParameters(1);
        CTheScripts::UpsideDownCars.RemoveCarFromCheck(ScriptParams[0]);
        return 0;
    case 417:
    case 418:
    case 419:
    case 420:
    case 421:
    case 422:
    case 423:
    case 424:
    case 425:
    case 426:
        CharInAreaCheckCommand(CurrCommand);
        return 0;
    case 427:
    case 428:
        CarInAreaCheckCommand(CurrCommand);
        return 0;
    case 429:
    case 430:
    case 431:
    case 432:
        LocateCarCommand(CurrCommand);
        return 0;
    case 434:
        CollectParameters(3);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        WeaponSlot = pPed->GiveWeapon((eWeaponType)ScriptParams[1], ScriptParams[2], true);
        if (pPed->IsPlayer())
        {
            pPed->GetPlayerData()->m_nChosenWeapon = WeaponSlot;
        }
        else
        {
            pPed->SetCurrentWeapon(WeaponSlot);
            if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
                pPed->RemoveWeaponModel(
                    CWeaponInfo::GetWeaponInfo(pPed->GetWeapon()->GetWeaponType(), WEAPONSKILL_STD)->GetModelId());
        }
        return 0;
    case 436:
        CollectParameters(2);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        if (ScriptParams[1])
        {
            if (CCutsceneMgr::IntroTextIsActiveHack)
                CCutsceneMgr::IntroTextIsActiveHack = false;
            pPlayer->MakePlayerSafe(false, 10.0f);
        }
        else
        {
            pPlayer->MakePlayerSafe(true, 10.0f);
        }
        return 0;
    case 437:
        CollectParameters(1);
        CWeather::ForceWeather(ScriptParams[0]);
        return 0;
    case 438:
        CollectParameters(1);
        CWeather::ForceWeatherNow(ScriptParams[0]);
        return 0;
    case 439:
        CWeather::ReleaseWeather();
        return 0;
    case 441:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1] == 0)
        {
            if (pPed->IsPlayer())
                pPed->GetPlayerData()->m_nChosenWeapon = 0;
            else
                pPed->SetCurrentWeapon(0);
        }
        else
        {
            for (WeaponSlot = 0; WeaponSlot < 13; WeaponSlot++)
            {
                if (pPed->m_WeaponSlots[WeaponSlot].m_eWeaponType == ScriptParams[1])
                {
                    if (pPed->IsPlayer())
                        pPed->GetPlayerData()->m_nChosenWeapon = WeaponSlot;
                    else
                        pPed->SetCurrentWeapon(WeaponSlot);
                }
            }
        }
        return 0;
    case 443:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        TempCoors = pObj->GetPosition();
        *(float *)&ScriptParams[0] = TempCoors.x;
        *(float *)&ScriptParams[1] = TempCoors.y;
        *(float *)&ScriptParams[2] = TempCoors.z;
        StoreParameters(3);
        return 0;
    case 444:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (pObj)
        {
            NewX = *(float *)&ScriptParams[1];
            NewY = *(float *)&ScriptParams[2];
            NewZ = *(float *)&ScriptParams[3];
            if (NewZ <= -100.0f)
                NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
            pObj->Teleport(CVector(NewX, NewY, NewZ), false);
            CTheScripts::ClearSpaceForMissionEntity(CVector(NewX, NewY, NewZ), pObj);
        }
        return 0;
    case 445:
        ScriptParams[0] = CTimer::GetTimeInMilliseconds();
        StoreParameters(1);
        return 0;
    case 448:
        CollectParameters(1);
        ScriptParams[0] = CWorld::Players[ScriptParams[0]].pPed->GetWantedLevel();
        StoreParameters(1);
        return 0;
    case 449:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(CTheScripts::IsVehicleStopped(pVehicle) != FALSE);
        return 0;
    case 450:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        CTheScripts::CleanUpThisPed(pPed);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    case 451:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CTheScripts::CleanUpThisVehicle(pVehicle);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR);
        return 0;
    case 452:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        CTheScripts::CleanUpThisObject(pObj);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
        return 0;
    case 453:
        CollectParameters(1);
        CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    case 455:
        CollectParameters(1);
        CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
        return 0;
    case 456:
        CollectParameters(4);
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
        if (pVehicle->m_nVehicleFlags.bIsBus)
            pPed->m_nPedFlags.bRenderPedInCar = false;
        {
            int iTargetDoor;
            const int iSeat = ScriptParams[3];

            if (iSeat >= 0)
                iTargetDoor = CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(*pVehicle, iSeat);
            else
                iTargetDoor = 0;
            CTaskSimpleCarSetPedInAsPassenger task(pVehicle, iTargetDoor, NULL);
            task.SetIsWarpingPedIntoCar();
            task.ProcessPed(pPed);
        }
        CPopulation::ms_nTotalMissionPeds++;
        CWorld::Add(pPed);
        ScriptParams[0] = CPools::GetPedPool().GetIndex(pPed);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
        return 0;
    case 483:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(3);
        CMessages::AddBigMessageWithNumber(pString, ScriptParams[1], ScriptParams[2] - 1, ScriptParams[0], -1, -1, -1,
                                           -1, -1);
        return 0;
    case 484:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(3);
        CMessages::AddMessageWithNumber(TextLabel, pString, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1,
                                        -1, -1, -1, CTheScripts::bAddNextMessageToPreviousBriefs);
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 485:
        ReadTextLabelFromScript(TextLabel, 8);
        pString = TheText.Get(TextLabel);
        CollectParameters(3);
        CMessages::AddMessageJumpQWithNumber(pString, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1,
                                             -1, CTheScripts::bAddNextMessageToPreviousBriefs);
        CTheScripts::bAddNextMessageToPreviousBriefs = true;
        return 0;
    case 487:
    {
        float X1, Y1, Z1, X2, Y2, Z2;

        CollectParameters(6);
        X1 = *(float *)&ScriptParams[0];
        Y1 = *(float *)&ScriptParams[1];
        Z1 = *(float *)&ScriptParams[2];
        X2 = *(float *)&ScriptParams[3];
        Y2 = *(float *)&ScriptParams[4];
        Z2 = *(float *)&ScriptParams[5];
        MinX = MIN(X1, X2);
        MaxX = MAX(X1, X2);
        MinY = MIN(Y1, Y2);
        MaxY = MAX(Y1, Y2);
        MinZ = MIN(Z1, Z2);
        MaxZ = MAX(Z1, Z2);
        ThePaths.SwitchRoadsOffInArea(MinX, MaxX, MinY, MaxY, MinZ, MaxZ, false, true, false);
        return 0;
    }
    case 488:
    {
        float X1, Y1, Z1, X2, Y2, Z2;

        CollectParameters(6);
        X1 = *(float *)&ScriptParams[0];
        Y1 = *(float *)&ScriptParams[1];
        Z1 = *(float *)&ScriptParams[2];
        X2 = *(float *)&ScriptParams[3];
        Y2 = *(float *)&ScriptParams[4];
        Z2 = *(float *)&ScriptParams[5];
        MinX = MIN(X1, X2);
        MaxX = MAX(X1, X2);
        MinY = MIN(Y1, Y2);
        MaxY = MAX(Y1, Y2);
        MinZ = MIN(Z1, Z2);
        MaxZ = MAX(Z1, Z2);
        ThePaths.SwitchRoadsOffInArea(MinX, MaxX, MinY, MaxY, MinZ, MaxZ, true, true, false);
        return 0;
    }
    case 489:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pVehicle->m_nNumPassengers;
        StoreParameters(1);
        return 0;
    case 490:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pVehicle->m_nMaxPassengers;
        StoreParameters(1);
        return 0;
    case 491:
        CollectParameters(1);
        CCarCtrl::CarDensityMultiplier = *(float *)&ScriptParams[0];
        return 0;
    case 492:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle)
        {
            if (ScriptParams[1])
            {
                pVehicle->m_nPhysicalFlags.bExtraHeavy = true;
                pVehicle->m_fMass = pVehicle->pHandling->fMass * 3.0f;
                pVehicle->m_fTurnMass = pVehicle->pHandling->fTurnMass * 5.0f;
                pVehicle->m_fBuoyancyConstant = pVehicle->pHandling->fBuoyancyConstant * 2.0f;
            }
            else
            {
                pVehicle->m_nPhysicalFlags.bExtraHeavy = false;
                pVehicle->m_fMass = pVehicle->pHandling->fMass;
                pVehicle->m_fTurnMass = pVehicle->pHandling->fTurnMass;
                pVehicle->m_fBuoyancyConstant = pVehicle->pHandling->fBuoyancyConstant;
            }
        }
        return 0;
    case 496:
        CollectParameters(1);
        CWanted::SetMaximumWantedLevel(ScriptParams[0]);
        return 0;
    case 499:
        CollectParameters(1);
        LatestCmpFlagResult = TRUE;
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        for (loop = 0; loop < pVehicle->m_nNoOfCollisionRecords; loop++)
        {
            if (pVehicle->m_aCollisionRecordPtrs[loop])
            {
                if (pVehicle->m_aCollisionRecordPtrs[loop]->GetIsTypeBuilding() ||
                    pVehicle->m_aCollisionRecordPtrs[loop]->GetIsTypeVehicle())
                    LatestCmpFlagResult = FALSE;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    }
    return -1;
}
