// Cases 1441/1442/1446/1447 use TempVec, VelocityVector and CurrentObjectSpeed as the DWARF's stack locations say
// (TempVec sp+0x2f8, VelocityVector sp+0x2b8, CurrentObjectSpeed sp+0x30; NewCoors has no location), and only 1481
// declares its own task pointer (the DWARF's only block-level pTask); the others use the function's.
#include "script.h"
#include "Route.h"
#include "pathfind.h"
#include "record.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimBlendHierarchy.h"
#include "../Animation/RpAnimBlend.h"
#include "../Core/Camera.h"
#include "../Core/General.h"
#include "../Core/Pools.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Core/user.h"
#include "../Core/zones.h"
#include "../Effects/fx.h"
#include "../Event/Events.h"
#include "../FrontEnd/hud.h"
#include "../Maths/Maths.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/CivilianPed.h"
#include "../Peds/EmergencyPed.h"
#include "../Peds/Ped.h"
#include "../Peds/PedAttractor.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedTaskRecord.h"
#include "../Peds/copped.h"
#include "../Peds/population.h"
#include "../Ragdoll/IKChain.h"
#include "../Renderer/2DEffect.h"
#include "../Renderer/pointlights.h"
#include "../Renderer/specialfx.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../Task/TaskAnims.h"
#include "../Task/TaskAttack.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskCarUtils.h"
#include "../Task/TaskFlee.h"
#include "../Task/TaskGoTo.h"
#include "../Task/TaskJumpFall.h"
#include "../Task/TaskSecondary.h"
#include "../Task/TaskSeekEntity.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/Vehicle.h"
#include <string.h>

Int8 CRunningScript::ProcessCommands1400To1499(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;

    CPed *pPed;
    CVehicle *pVehicle;
    CObject *pObj;

    CPlayerInfo *pPlayer;

    CVector TempCoors;
    CVector TempVec;
    CVector NewCoors;

    CVector ObjRightVec, ObjUpVec, ObjForwardVec;
    CVector forwardVec, rightVec, upVec;
    CVector VelocityVector;

    Char ZoneLabel[10];

    UInt64 FindZoneInt;
    float XComponent, YComponent, ZComponent;
    float MinX, MinY, MinZ;
    float MaxX, MaxY, MaxZ;
    float temp_float;
    Int16 temp_int;
    Int16 temp_int2;

    float temp_float1, temp_float2, temp_float3, temp_float4;
    float temp_float5, temp_float6, temp_float7, temp_float8;
    float temp_float9, temp_float10;

    float NewX, NewY;

    Int16 CardStackAddresses[312];
    Int16 CardStackSpacesAvailable;
    float fResult;

    float left1, right1, top1, bottom1;
    float left2, right2, top2, bottom2;
    CVector CurrentObjectSpeed;

    Char TextLabel[10];

    Int32 *pGlobalVar;
    Int32 *pLocalVar;

    float m1, m2;
    float c1, c2;
    float a, b, c, d;
    float determinant1, determinant2, determinant3;

    CTask *pTask;
    CTask *pTaskSecond;

    switch (CurrCommand)
    {
    case 1403:
        return 0;
    // An empty label the switch drops (SimplifyCFG's removeCase moves its last case, 1499, into this slot): the
    // original's literal pool has 1499's entries after the lowest cases'. The value is unknowable; the line table
    // has a 127-line gap between the switch (line 291) and the first case with code (419).
    case 1404:
        break;
    case 1405:
        return 0;
    case 1406:
        CollectParameters(1);
        CTheScripts::bPlayerIsOffTheMap = ScriptParams[0] != 0;
        return 0;
    case 1407:
        return 0;
    case 1409:
        CollectParameters(1);
        CHud::bScriptDontDisplayRadar = ScriptParams[0] == 0;
        return 0;
    case 1410:
        CollectParameters(2);
        CStats::RegisterBestPosition(ScriptParams[0], ScriptParams[1]);
        return 0;
    case 1411:
        CollectParameters(1);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        ReadTextLabelFromScript(ZoneLabel, 8);
        FindZoneInt = 0;
        strcpy((Char *)&FindZoneInt, ZoneLabel);
        TempCoors = pPlayer->GetPos();
        UpdateCompareFlag(CTheZones::DoesPointLieWithinZoneWithGivenName(&TempCoors, FindZoneInt, ZONE_INFORMATION) !=
                          FALSE);
        return 0;
    case 1413:
        return 0;
    case 1415:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pVehicle->m_nPhysicalFlags.bDontLoadCollision = false;
            if (IsThisAMissionScript)
            {
                CWorld::Remove(pVehicle);
                pVehicle->m_nFlags.bIsStaticWaitingForCollision = true;
                CWorld::Add(pVehicle);
            }
        }
        else
        {
            pVehicle->m_nPhysicalFlags.bDontLoadCollision = true;
            if (pVehicle->m_nFlags.bIsStaticWaitingForCollision)
            {
                pVehicle->m_nFlags.bIsStaticWaitingForCollision = false;
                if (!pVehicle->GetIsStatic())
                    pVehicle->AddToMovingList();
            }
        }
        return 0;
    case 1416:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pPed->m_nPhysicalFlags.bDontLoadCollision = false;
            if (IsThisAMissionScript)
            {
                CWorld::Remove(pPed);
                pPed->m_nFlags.bIsStaticWaitingForCollision = true;
                CWorld::Add(pPed);
            }
        }
        else
        {
            pPed->m_nPhysicalFlags.bDontLoadCollision = true;
            if (pPed->m_nFlags.bIsStaticWaitingForCollision)
            {
                pPed->m_nFlags.bIsStaticWaitingForCollision = false;
                if (!pPed->GetIsStatic())
                    pPed->AddToMovingList();
            }
        }
        return 0;
    case 1418:
        CollectParameters(6);
        temp_float1 = *(float *)&ScriptParams[0];
        temp_float2 = *(float *)&ScriptParams[1];
        temp_float3 = *(float *)&ScriptParams[2];

        temp_float4 = *(float *)&ScriptParams[3];
        temp_float5 = *(float *)&ScriptParams[4];
        temp_float6 = *(float *)&ScriptParams[5];

        {
            CVector origin(temp_float1, temp_float2, temp_float3);
            CVector target(temp_float4, temp_float5, temp_float6);
            CVector shotDir = target - origin;
            shotDir.Normalise();

            CPointLights::AddLight(0, origin, CVector(0.0f, 0.0f, 0.0f), 5.0f, 1.0f, 0.8f, 0.0f, 0, false, NULL);
            g_fx.TriggerGunshot(NULL, origin, shotDir, true);
        }
        return 0;
    case 1420:
        temp_float = CStats::GetPercentageProgress();
        *(float *)&ScriptParams[0] = temp_float;
        StoreParameters(1);
        return 0;
    case 1421:
        return 0;
    case 1422:
        return 0;
    case 1425:
        return 0;
    case 1426:
        return 0;
    case 1428:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CVisibilityPlugins::SetClumpAlpha((RpClump *)pVehicle->GetRwObject(), ScriptParams[1]);
        return 0;
    case 1429:
        CStats::IncrementStat(147, 1.0f);
        CStats::IncrementStat(177, CStats::GetStatValue(176));
        CStats::SetStatValue(176, 0.0f);
        CTheScripts::LastMissionPassedTime = CTimer::GetTimeInMilliseconds();
        return 0;
    case 1430:
        CollectParameters(1);
        UpdateCompareFlag(FALSE);
        return 0;
    case 1431:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        {
            Bool bDucking = pPed->m_nPedFlags.bIsDucking;
            UpdateCompareFlag(bDucking);
        }
        return 0;
    case 1434:
        UpdateCompareFlag(FALSE);
        return 0;
    case 1435:
        return 0;
    case 1436:
    {
        UInt16 VarIndex;

        VarIndex = GetIndexOfGlobalVariable();
        CollectParameters(1);
        if (ScriptParams[0])
            CUserDisplay::OnscnTimer.SetCounterFlashWhenFirstDisplayed(VarIndex, true);
        else
            CUserDisplay::OnscnTimer.SetCounterFlashWhenFirstDisplayed(VarIndex, false);
        return 0;
    }
    case 1437:
        CollectParameters(1);
        for (int i = 0; i < 312; i++)
            CTheScripts::CardStack[i] = 0;
        for (int i = 0; i < 312; i++)
            CardStackAddresses[i] = i;
        CardStackSpacesAvailable = ScriptParams[0] * 52;
        for (int i = 1; i <= 52; i++)
        {
            for (int n = 0; n < ScriptParams[0]; n++)
            {
                temp_int = CGeneral::GetRandomNumberInRange(0, CardStackSpacesAvailable);
                temp_int2 = CardStackAddresses[temp_int];
                CTheScripts::CardStack[temp_int2] = i;
                for (int j = temp_int; j < CardStackSpacesAvailable; j++)
                {
                    // The zeroing branch first: arm64's original lays it out as the fall-through (armv7 is the same either way)
                    if (j >= 311)
                        CardStackAddresses[j] = 0;
                    else
                        CardStackAddresses[j] = CardStackAddresses[j + 1];
                }
                CardStackSpacesAvailable--;
            }
        }
        CTheScripts::CardStackPosition = 0;
        return 0;
    case 1438:
        if (CTheScripts::CardStack[CTheScripts::CardStackPosition] == 0)
            CTheScripts::CardStackPosition = 0;
        ScriptParams[0] = CTheScripts::CardStack[CTheScripts::CardStackPosition];
        CTheScripts::CardStackPosition++;
        if (CTheScripts::CardStackPosition == 312)
            CTheScripts::CardStackPosition = 0;
        StoreParameters(1);
        return 0;
    case 1439:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        {
            const CVector &TempVel = pObj->GetMoveSpeed();
            XComponent = TempVel.x * 50.0f;
            *(float *)&ScriptParams[0] = XComponent;
            YComponent = TempVel.y * 50.0f;
            *(float *)&ScriptParams[1] = YComponent;
            ZComponent = TempVel.z * 50.0f;
            *(float *)&ScriptParams[2] = ZComponent;
        }
        StoreParameters(3);
        return 0;
    case 1440:
        UpdateCompareFlag(TheCamera.WorldViewerBeingUsed);
        return 0;
    case 1441:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        TempVec = pObj->GetTurnSpeed();
        XComponent = *(float *)&ScriptParams[1];
        YComponent = *(float *)&ScriptParams[2];
        ZComponent = *(float *)&ScriptParams[3];
        XComponent /= 50.0f;
        YComponent /= 50.0f;
        ZComponent /= 50.0f;
        VelocityVector = CVector(XComponent, YComponent, ZComponent);
        VelocityVector = Multiply3x3(pObj->GetMatrix(), VelocityVector);
        TempVec.x += VelocityVector.x;
        TempVec.y += VelocityVector.y;
        TempVec.z += VelocityVector.z;
        if (pObj->m_nFlags.bIsStatic)
        {
            pObj->SetIsStatic(false);
            pObj->AddToMovingList();
        }
        pObj->SetTurnSpeed(TempVec);
        return 0;
    case 1442:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        XComponent = *(float *)&ScriptParams[1];
        YComponent = *(float *)&ScriptParams[2];
        ZComponent = *(float *)&ScriptParams[3];
        XComponent *= CTimer::GetTimeStep();
        YComponent *= CTimer::GetTimeStep();
        ZComponent *= CTimer::GetTimeStep();
        VelocityVector = CVector(XComponent, YComponent, ZComponent);
        VelocityVector = Multiply3x3(pObj->GetMatrix(), VelocityVector);
        if (pObj->m_nFlags.bIsStatic)
        {
            pObj->SetIsStatic(false);
            pObj->AddToMovingList();
        }
        XComponent = VelocityVector.x / 50.0f;
        YComponent = VelocityVector.y / 50.0f;
        ZComponent = VelocityVector.z / 50.0f;
        pObj->SetTurnSpeed(XComponent, YComponent, ZComponent);
        return 0;
    case 1443:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pObj->GetIsStatic());
        return 0;
    case 1444:
        CollectParameters(4);
        temp_float1 = *(float *)&ScriptParams[0];
        temp_float2 = *(float *)&ScriptParams[1];
        temp_float3 = *(float *)&ScriptParams[2];
        temp_float4 = *(float *)&ScriptParams[3];
        fResult = temp_float1 * temp_float3 + temp_float2 * temp_float4;
        fResult = CMaths::ACos(fResult / (CMaths::Sqrt(temp_float1 * temp_float1 + temp_float2 * temp_float2) *
                                          CMaths::Sqrt(temp_float3 * temp_float3 + temp_float4 * temp_float4)));
        fResult = fResult * 180.0f / PI;
        *(float *)&ScriptParams[0] = fResult;
        StoreParameters(1);
        return 0;
    case 1445:
        CollectParameters(8);
        temp_float1 = *(float *)&ScriptParams[0];
        temp_float2 = *(float *)&ScriptParams[1];
        temp_float3 = *(float *)&ScriptParams[2];
        temp_float4 = *(float *)&ScriptParams[3];
        temp_float5 = *(float *)&ScriptParams[4];
        temp_float6 = *(float *)&ScriptParams[5];
        temp_float7 = *(float *)&ScriptParams[6];
        temp_float8 = *(float *)&ScriptParams[7];

        bottom1 = temp_float2 - temp_float4 * 0.5;
        bottom2 = temp_float6 - temp_float8 * 0.5;
        top1 = temp_float2 + temp_float4 * 0.5;
        top2 = temp_float6 + temp_float8 * 0.5;

        left1 = temp_float1 - temp_float3 * 0.5;
        left2 = temp_float5 - temp_float7 * 0.5;
        right1 = temp_float1 + temp_float3 * 0.5;
        right2 = temp_float5 + temp_float7 * 0.5;

        LatestCmpFlagResult = (top1 >= bottom2) & (bottom1 <= top2) &

                              (right1 >= left2) & (left1 <= right2);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1446:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        TempVec = pObj->GetTurnSpeed();
        TempVec = Multiply3x3(TempVec, pObj->GetMatrix());
        XComponent = TempVec.x * 50.0f;
        *(float *)&ScriptParams[0] = XComponent;
        YComponent = TempVec.y * 50.0f;
        *(float *)&ScriptParams[1] = YComponent;
        ZComponent = TempVec.z * 50.0f;
        *(float *)&ScriptParams[2] = ZComponent;
        StoreParameters(3);
        return 0;
    case 1447:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        TempCoors = CTimer::GetTimeStep() *
                    CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]) * 0.02f;
        if (!pObj->m_nFlags.bIsStatic)
        {
            CurrentObjectSpeed = pObj->GetMoveSpeed();
            CurrentObjectSpeed.Normalise();
            ObjForwardVec = CurrentObjectSpeed;
            if (ObjForwardVec.z != 1.0f)
            {
                ObjUpVec = CVector(0.0f, 0.0f, 1.0f);
                ObjRightVec = CrossProduct(CurrentObjectSpeed, ObjUpVec);
                ObjRightVec.Normalise();
                ObjUpVec = CrossProduct(ObjRightVec, ObjForwardVec);
                ObjUpVec.Normalise();

                CurrentObjectSpeed = pObj->GetMoveSpeed();
                CurrentObjectSpeed += TempCoors.x * ObjRightVec;
                CurrentObjectSpeed += TempCoors.y * ObjForwardVec;
                CurrentObjectSpeed += TempCoors.z * ObjUpVec;

                if (pObj->m_nFlags.bIsStatic)
                {
                    pObj->SetIsStatic(false);
                    pObj->AddToMovingList();
                }
                pObj->SetMoveSpeed(CurrentObjectSpeed);
            }
        }
        return 0;
    case 1448:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        fResult = pObj->GetMoveSpeed().Magnitude() * 50.0f;
        *(float *)&ScriptParams[0] = fResult;
        StoreParameters(1);
        return 0;
    case 1449:
        pGlobalVar = GetPointerToScriptVariable(2);
        ReadTextLabelFromScript(TextLabel, 8);
        strncpy((Char *)pGlobalVar, TextLabel, 8);
        return 0;
    case 1450:
        pLocalVar = GetPointerToScriptVariable(1);
        ReadTextLabelFromScript(TextLabel, 8);
        strncpy((Char *)pLocalVar, TextLabel, 8);
        return 0;
    case 1453:
        pGlobalVar = GetPointerToScriptVariable(2);
        ReadTextLabelFromScript(TextLabel, 8);
        UpdateCompareFlag(strncmp((Char *)pGlobalVar, TextLabel, 8) == 0);
        return 0;
    case 1454:
        pLocalVar = GetPointerToScriptVariable(1);
        ReadTextLabelFromScript(TextLabel, 8);
        UpdateCompareFlag(strncmp((Char *)pLocalVar, TextLabel, 8) == 0);
        return 0;
    case 1456:
        CollectParameters(8);
        temp_float1 = *(float *)&ScriptParams[0];
        temp_float2 = *(float *)&ScriptParams[1];
        temp_float3 = *(float *)&ScriptParams[2];
        temp_float4 = *(float *)&ScriptParams[3];
        temp_float5 = *(float *)&ScriptParams[4];
        temp_float6 = *(float *)&ScriptParams[5];
        temp_float7 = *(float *)&ScriptParams[6];
        temp_float8 = *(float *)&ScriptParams[7];

        temp_float9 = temp_float1 - temp_float3;
        if (temp_float9 == 0.0f)
            temp_float9 = 0.000001f;

        temp_float10 = temp_float5 - temp_float7;
        if (temp_float10 == 0.0f)
            temp_float10 = 0.000001f;

        m1 = (temp_float2 - temp_float4) / temp_float9;
        m2 = (temp_float6 - temp_float8) / temp_float10;

        c1 = temp_float2 - temp_float1 * m1;
        c2 = temp_float6 - temp_float5 * m2;

        determinant1 = m2 - m1;
        determinant2 = c1 - c2;
        determinant3 = c1 * m2 - m1 * c2;

        LatestCmpFlagResult = TRUE;
        if (determinant1 != 0.0f)
        {
            if (temp_float1 - temp_float3 == 0.0f)
                NewX = temp_float1;
            else
                NewX = determinant2 / determinant1;

            if (temp_float2 - temp_float4 == 0.0f)
                NewY = temp_float2;
            else
                NewY = determinant3 / determinant1;

            if (temp_float1 > temp_float3)
            {
                temp_float = temp_float1;
                temp_float1 = temp_float3;
                temp_float3 = temp_float;
            }
            if (temp_float2 > temp_float4)
            {
                temp_float = temp_float2;
                temp_float2 = temp_float4;
                temp_float4 = temp_float;
            }
            if (temp_float5 > temp_float7)
            {
                temp_float = temp_float5;
                temp_float5 = temp_float7;
                temp_float7 = temp_float;
            }
            if (temp_float6 > temp_float8)
            {
                temp_float = temp_float6;
                temp_float6 = temp_float8;
                temp_float8 = temp_float;
            }

            temp_float1 -= 0.01;
            temp_float2 -= 0.01;
            temp_float3 += 0.01;
            temp_float4 += 0.01;
            temp_float5 -= 0.01;
            temp_float6 -= 0.01;
            temp_float7 += 0.01;
            temp_float8 += 0.01;

            // FAKEMATCH: the original's first test keeps the success block as its branch's first successor (an `fcmp
            // uge`, not InstCombine's canonical `ult` towards the fail block), which MachineBlockPlacement needs to lay
            // the test chain out inline. Only a negation evaluated as a value gives that; the line table's column 31
            // for the first `&&` fits `if ((NewX >= temp_float1) && ...` (or `!(NewX < temp_float1)`) without the cast
            // (cleanup issue #1015). arm64's original has the plain form's layout (fail block inline), which the
            // cast breaks there, so the original's IR is the canonical `ult` branch; on armv7 the layout is an exact
            // tie in MachineBlockPlacement (hasBetterLayoutPredecessor: 0.125 * 0.8 against 0.5 * 0.2) that block
            // frequency rounding decides, and the source of the original's rounding is unknown. Block frequencies are
            // scaled from the function's least frequent block, so a branch probability anywhere in it can decide the
            // tie (arm64 shows other layout differences in case 1466). Columns: the 0.01 adjustments (17) and this
            // test (31) fit one tab deeper than the swaps (8), so both sit in a block the draft lacks. Trace: block
            // ints are floor(freq * 8 / min); the min is case 1415/1416's AddToMovingList block (3/32 of a case), so
            // the test block is 53 and the chain's first block 26 here: 6 * 0.8 < 26 * 0.2 in BlockFrequency's
            // truncating arithmetic. No single heuristic flip (20:12, 12:20, 1:1) on any of the function's other 78
            // branches turns it; only case 1456's own do. The plain form keeps this test as its own 50/50 IR branch
            // because the first InstCombine sinks `temp_float3 += 0.01` (fpext/fadd/fptrunc) into the second `&&`
            // block, which then has 3 bonus instructions and SimplifyCFG's FoldBranchToCommonDest (threshold 1) won't
            // merge it into this one; the other seven merge into one `or`. If all eight were one `or`, ISel's split
            // would give this test 1:3 (fail:chain), which is a `!prof` that gives the original's bytes.
            if ((bool)!(NewX < temp_float1) && (NewX <= temp_float3) && (NewX >= temp_float5) &&
                (NewX <= temp_float7) && (NewY >= temp_float2) && (NewY <= temp_float4) && (NewY >= temp_float6) &&
                (NewY <= temp_float8))
            {
                LatestCmpFlagResult = TRUE;
            }
            else
            {
                NewX = -1000000.0f;
                NewY = -1000000.0f;
                LatestCmpFlagResult = FALSE;
            }
        }
        else
        {
            NewX = -1000000.0f;
            NewY = -1000000.0f;
            LatestCmpFlagResult = FALSE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        ScriptParams[0] = *(Int32 *)&NewX;
        ScriptParams[1] = *(Int32 *)&NewY;
        StoreParameters(2);
        return 0;
    case 1457:
        return 0;
    case 1458:
        return 0;
    case 1459:
        return 0;
    case 1461:
        return 0;
    case 1462:
        for (UInt16 CharLoop = 0; CharLoop < 128; CharLoop++)
            CTheScripts::ReadInt8FromScript(PCPointer);
        return 0;
    case 1463:
        return 0;
    case 1464:
        return 0;
    case 1465:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iPauseTime = ScriptParams[1];

        pTask = new CTaskSimplePause(iPauseTime);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1466:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iStandStillTime = ScriptParams[1];

        if (iStandStillTime == -1)
            pTask = new CTaskSimpleStandStill(CTaskSimpleStandStill::ms_iStandStillTime, false, false, 8.0f);
        else if (iStandStillTime == -2)
            pTask = new CTaskSimpleStandStill(999999, true, false, 8.0f);
        else
            pTask = new CTaskSimpleStandStill(iStandStillTime, false, false, 8.0f);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1467:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iDirection = ScriptParams[1];
        const int iPauseTime = ScriptParams[2];

        pTask = new CTaskComplexFallAndGetUp(iDirection, iPauseTime);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1468:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int useplayerlaunchforce = ScriptParams[1];

        pTask = new CTaskComplexJump(0);
        ((CTaskComplexJump *)pTask)->SetUsePlayerLaunchForce(useplayerlaunchforce);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1469:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iTiredTime = ScriptParams[1];

        pTask = new CTaskSimpleTired(iTiredTime);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1470:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];

        pTask = new CTaskComplexDie(WEAPONTYPE_UNARMED, ANIM_STD_PED, ANIM_STD_KO_FRONT, 4.0f, 0.0f, false, false, 0,
                                    false);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1471:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        int iTime = ScriptParams[2];

        if (iTime == -1)
            iTime = 20000;
        else if (iTime == -2)
            iTime = -1;

        CPed *pOtherPed = CPools::GetPedPool().GetAt(iOtherPedID);

        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            g_ikChainMan.LookAt("COMMAND_TASK_LOOK_AT_CHAR", pPed, pOtherPed, iTime, 5, NULL, false, 0.25f, 500, 6,
                                true);
        }
        else
        {
            RwV3d offset = {0.0f, 0.0f, 0.0f};
            pTask = new CTaskSimpleTriggerLookAt(pOtherPed, iTime, 5, offset, true, 0.25f, 1000, 3);
            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTask);
        }
        return 0;
    }
    case 1472:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];
        int iTime = ScriptParams[2];

        if (iTime == -1)
            iTime = 20000;
        else if (iTime == -2)
            iTime = 999999;

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);

        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            g_ikChainMan.LookAt("COMMAND_TASK_LOOK_AT_VEHICLE", pPed, pVehicle, iTime, -1, NULL, false, 0.25f, 500, 6,
                                true);
        }
        else
        {
            RwV3d offset = {0.0f, 0.0f, 0.0f};
            pTask = new CTaskSimpleTriggerLookAt(pVehicle, iTime, -1, offset, true, 0.25f, 1000, 3);
            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTask);
        }
        return 0;
    }
    case 1473:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iSay = ScriptParams[1];

        pTask = new CTaskSimpleSay(iSay, -1);
        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            pPed->GetPedIntelligence()->AddTaskSecondarySay(pTask);
        }
        else
        {
            pTaskSecond = new CTaskSimpleAffectSecondaryBehaviour(true, TASK_SECONDARY_SAY, pTask);
            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTaskSecond);
        }
        return 0;
    }
    case 1474:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];

        CTask *pTaskSecond = new CTaskSimpleShakeFist();
        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            pPed->GetPedIntelligence()->AddTaskSecondaryPartialAnim(pTaskSecond);
        }
        else
        {
            pTask = new CTaskSimpleAffectSecondaryBehaviour(true, TASK_SECONDARY_PARTIAL_ANIM, pTaskSecond);
            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTask);
        }
        return 0;
    }
    case 1475:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];

        pTask = new CTaskSimpleCower();
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1476:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        int iTime = ScriptParams[1];

        if (iTime == -1)
            iTime = 20000;
        else if (iTime == -2)
            iTime = 999999;

        pTask = new CTaskSimpleHandsUp(iTime);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1477:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iTime = ScriptParams[1];

        if (iTime == -2)
            pTask = new CTaskSimpleDuck(DUCK_STANDALONE, 0, -1);
        else if (iTime == -1)
            pTask = new CTaskSimpleDuck(DUCK_STANDALONE, CTaskSimpleDuck::ms_nLengthOfDuck, -1);
        else
            pTask = new CTaskSimpleDuck(DUCK_STANDALONE, iTime, -1);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1478:
        return 0;
    case 1479:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];

        pTask = new CTaskSimpleUseAtm();
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1480:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];

        pTask = new CTaskSimpleScratchHead();
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1481:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        int iTime = ScriptParams[1];

        if (iTime == -1)
            iTime = 20000;
        else if (iTime == -2)
            iTime = 999999;

        CTask *pTask = new CTaskSimpleLookAbout(iTime);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1482:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];
        const int iTime = ScriptParams[2];
        const int iSeat = ScriptParams[3];

        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);

        int iTargetDoor = 0;
        if (iSeat != -1)
            iTargetDoor = CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(*pVehicle, iSeat);

        if (iTime == -2)
            pTask = new CTaskComplexEnterCarAsPassengerTimed(pVehicle, iTargetDoor, -1, true);
        else if (iTime == -1)
            pTask = new CTaskComplexEnterCarAsPassengerTimed(pVehicle, iTargetDoor,
                                                             CTaskComplexEnterCarAsPassengerTimed::ms_iTime, true);
        else
            pTask = new CTaskComplexEnterCarAsPassengerTimed(pVehicle, iTargetDoor, iTime, true);
        ((CTaskComplexEnterCarAsPassengerTimed *)pTask)->SetMoveState(CPedIntelligence::ms_iDesiredMoveState);
        CPedIntelligence::ms_iDesiredMoveState = PEDMOVE_RUN;
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1483:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];
        const int iTime = ScriptParams[2];

        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);

        if (iTime == -2)
            pTask = new CTaskComplexEnterCarAsDriverTimed(pVehicle, -1);
        else if (iTime == -1)
            pTask = new CTaskComplexEnterCarAsDriverTimed(pVehicle, CTaskComplexEnterCarAsDriverTimed::ms_iTime);
        else
            pTask = new CTaskComplexEnterCarAsDriverTimed(pVehicle, iTime);
        ((CTaskComplexEnterCarAsDriverTimed *)pTask)->SetMoveState(CPedIntelligence::ms_iDesiredMoveState);
        CPedIntelligence::ms_iDesiredMoveState = PEDMOVE_RUN;
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1484:
        return 0;
    case 1485:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];

        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
        pTask = new CTaskComplexLeaveCar(pVehicle, 0, 0, true, false);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1486:
        return 0;
    case 1487:
    {
        CollectParameters(5);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];

        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);

        const float x = *(float *)&ScriptParams[2];
        const float y = *(float *)&ScriptParams[3];
        const float z = *(float *)&ScriptParams[4];

        pTask = new CTaskComplexLeaveCarAndFlee(pVehicle, CVector(x, y, z), 0, 0, false);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1488:
        return 0;
    case 1489:
    {
        CollectParameters(9);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];

        pVehicle = NULL;
        if (iVehicleID >= 0)
            pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);

        const float x = *(float *)&ScriptParams[2];
        const float y = *(float *)&ScriptParams[3];
        float z = *(float *)&ScriptParams[4];
        if (z <= -100.0f)
            z = CWorld::FindGroundZForCoord(x, y);

        CVector vTarget(x, y, z);

        const float fCruiseSpeed = *(float *)&ScriptParams[5];
        const int iMode = ScriptParams[6];
        int iDesiredCarModel = ScriptParams[7];

        if (iDesiredCarModel == 0)
            iDesiredCarModel = -1;
        else if (iDesiredCarModel == 1)
            iDesiredCarModel = 415;

        const int iDrivingStyle = ScriptParams[8];

        pTask = new CTaskComplexDriveToPoint(pVehicle, vTarget, fCruiseSpeed, iMode, iDesiredCarModel, -1.0f,
                                             iDrivingStyle);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1490:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];
        const float fSpeed = *(float *)&ScriptParams[2];
        const int iDrivingStyle = ScriptParams[3];

        pVehicle = NULL;
        if (iVehicleID >= 0)
            pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);

        pTask = new CTaskComplexCarDriveWander(pVehicle, iDrivingStyle, fSpeed);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1491:
    {
        CollectParameters(6);
        const int iPedID = ScriptParams[0];
        const float x = *(float *)&ScriptParams[1];
        const float y = *(float *)&ScriptParams[2];
        const float z = *(float *)&ScriptParams[3];
        CVector vTarget(x, y, z);
        const int iMoveState = ScriptParams[4];
        const int iTime = ScriptParams[5];

        const float fTargetRadius = CTaskComplexGoToPointAndStandStill::ms_fTargetRadius;
        const float fSlowDownDistance = CTaskComplexGoToPointAndStandStill::ms_fSlowDownDistance;

        if (iTime == -2)
            pTask = new CTaskComplexGoToPointAndStandStill(iMoveState, vTarget, fTargetRadius, fSlowDownDistance, false,
                                                           true);
        else if (iTime == -1)
            pTask = new CTaskComplexGoToPointAndStandStillTimed(iMoveState, vTarget, fTargetRadius, fSlowDownDistance,
                                                                CTaskComplexGoToPointAndStandStillTimed::ms_iTime);
        else
            pTask = new CTaskComplexGoToPointAndStandStillTimed(iMoveState, vTarget, fTargetRadius, fSlowDownDistance,
                                                                iTime);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1492:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const float fHeadingDegrees = *(float *)&ScriptParams[1];
        const float fHeadingRadians = fHeadingDegrees * PI / 180.0f;

        pTask = new CTaskSimpleAchieveHeading(fHeadingRadians, CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac,
                                              CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1493:
        return 0;
    case 1494:
        CTaskComplexFollowPointRoute::ms_pointRoute.Clear();
        return 0;
    case 1495:
    {
        CollectParameters(3);
        const float x = *(float *)&ScriptParams[0];
        const float y = *(float *)&ScriptParams[1];
        const float z = *(float *)&ScriptParams[2];
        CVector vTarget(x, y, z);
        CTaskComplexFollowPointRoute::ms_pointRoute.Add(vTarget);
        return 0;
    }
    case 1496:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iMoveState = ScriptParams[1];
        const int iMode = ScriptParams[2];

        pTask = new CTaskComplexFollowPointRoute(iMoveState, CTaskComplexFollowPointRoute::ms_pointRoute, iMode,
                                                 CTaskComplexFollowPointRoute::ms_fTargetRadius,
                                                 CTaskComplexFollowPointRoute::ms_fSlowDownDistance, false, true, true);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1497:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        int iMaxSeekTime = ScriptParams[2];
        const float fSeekRadius = *(float *)&ScriptParams[3];

        CPed *pOtherPed = CPools::GetPedPool().GetAt(iOtherPedID);

        if (iMaxSeekTime == -2)
            iMaxSeekTime = -1;
        else if (iMaxSeekTime == -1)
            iMaxSeekTime = 50000;

        pTask = new CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>(pOtherPed, iMaxSeekTime, 1000, fSeekRadius,
                                                                             2.0f, 2.0f, true, true);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1498:
    {
        CollectParameters(6);
        const int iPedID = ScriptParams[0];
        const float x = *(float *)&ScriptParams[1];
        const float y = *(float *)&ScriptParams[2];
        const float z = *(float *)&ScriptParams[3];
        const float fSafeDistance = *(float *)&ScriptParams[4];
        const int iFleeTime = ScriptParams[5];

        CVector vTarget(x, y, z);

        pTask = new CTaskComplexFleePoint(vTarget, true, fSafeDistance, iFleeTime);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1499:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        const float fSafeDistance = ScriptParams[2];
        const int iFleeTime = ScriptParams[3];

        CPed *pOtherPed = CPools::GetPedPool().GetAt(iOtherPedID);

        pTask = new CTaskComplexFleeEntity(pOtherPed, true, fSafeDistance, iFleeTime,
                                           CTaskComplexFleeEntity::ms_iEntityPosCheckPeriod,
                                           CTaskComplexFleeEntity::ms_fEntityPosChangeThreshold);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands1500To1599(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CPed *pPed, *pSecondPed;
    CVehicle *pVehicle, *pSecondVehicle;
    CVector TempCoors;
    CVector TempVec;
    CVector NewCoors;
    CVector ObjRightVec, ObjUpVec, ObjForwardVec;
    CVector rightVec, upVec, forwardVec;
    float MinX, MinY;
    float MaxX, MaxY;
    float temp_float;
    CVector CurrentObjectSpeed;
    CRGBA tempRGBA;
    Char AnimName[24];
    CAnimBlendAssociation *pAnim;
    CTask *pTask;
    Int32 TempID, SequenceTaskID, UniqueID, ActualIndex;

    switch (CurrCommand)
    {
    case 1500:
    {
        CollectParameters(6);
        const int iPedID = ScriptParams[0];
        const float x = *(float *)&ScriptParams[1];
        const float y = *(float *)&ScriptParams[2];
        const float z = *(float *)&ScriptParams[3];
        CVector vTarget(x, y, z);
        const float fSafeDistance = *(float *)&ScriptParams[4];
        const int iFleeTime = ScriptParams[5];
        pTask = new CTaskComplexSmartFleePoint(vTarget, true, fSafeDistance, iFleeTime);
        GivePedScriptedTask(iPedID, pTask, 1500);
        return 0;
    }
    case 1501:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        const float fSafeDistance = ScriptParams[2];
        const int iFleeTime = ScriptParams[3];
        CPed *pOtherPed = CPools::GetPedPool().GetAt(iOtherPedID);
        pTask = new CTaskComplexSmartFleeEntity(pOtherPed, true, fSafeDistance, iFleeTime,
                                                CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                                                CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
        GivePedScriptedTask(iPedID, pTask, 1501);
        return 0;
    }
    case 1502:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];
        pTask = new CTaskComplexWanderStandard(4, CGeneral::GetRandomNumberInRange(0, 8));
        GivePedScriptedTask(iPedID, pTask, 1502);
        return 0;
    }
    case 1506:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        pSecondPed = CPools::GetPedPool().GetAt(iOtherPedID);
        pTask = new CTaskComplexKillPedOnFoot(pSecondPed, -1, 0, 0, 0, 1);
        GivePedScriptedTask(iPedID, pTask, 1506);
        return 0;
    }
    case 1513:
        CollectParameters(2);
        return 0;
    case 1515:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CVehicleRecording::StartPlaybackRecordedCar(pVehicle, ScriptParams[1], false, false);
        return 0;
    case 1516:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle)
            CVehicleRecording::StopPlaybackRecordedCar(pVehicle);
        return 0;
    case 1517:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CVehicleRecording::PausePlaybackRecordedCar(pVehicle);
        return 0;
    case 1518:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CVehicleRecording::UnpausePlaybackRecordedCar(pVehicle);
        return 0;
    case 1521:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pSecondVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        pVehicle->AutoPilot.pTargetEntity = pSecondVehicle;
        pVehicle->AutoPilot.pTargetEntity->RegisterReference(&pVehicle->AutoPilot.pTargetEntity);
        pVehicle->AutoPilot.SetMission(29);
        return 0;
    case 1522:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pSecondVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        pVehicle->AutoPilot.pTargetEntity = pSecondVehicle;
        pVehicle->AutoPilot.pTargetEntity->RegisterReference(&pVehicle->AutoPilot.pTargetEntity);
        pVehicle->AutoPilot.SetMission(30);
        return 0;
    case 1523:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pSecondVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        pVehicle->AutoPilot.pTargetEntity = pSecondVehicle;
        pVehicle->AutoPilot.pTargetEntity->RegisterReference(&pVehicle->AutoPilot.pTargetEntity);
        pVehicle->AutoPilot.SetMission(31);
        return 0;
    case 1524:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pSecondVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        pVehicle->AutoPilot.pTargetEntity = pSecondVehicle;
        pVehicle->AutoPilot.pTargetEntity->RegisterReference(&pVehicle->AutoPilot.pTargetEntity);
        pVehicle->AutoPilot.SetMission(32);
        return 0;
    case 1525:
    {
        CollectParameters(6);
        const int iPedID = ScriptParams[0];
        const float x = *(float *)&ScriptParams[1];
        const float y = *(float *)&ScriptParams[2];
        const float z = *(float *)&ScriptParams[3];
        CVector vTarget(x, y, z);
        const int iMoveState = ScriptParams[4];
        int iTime = ScriptParams[5];
        if (iTime == -2)
            iTime = -1;
        else if (iTime == -1)
            iTime = CTaskComplexFollowNodeRoute::ms_iDefaultTime;
        pTask = new CTaskComplexFollowNodeRoute(iMoveState, vTarget, CTaskComplexFollowNodeRoute::ms_fTargetRadius,
                                                CTaskComplexFollowNodeRoute::ms_fSlowDownDistance,
                                                CTaskComplexFollowNodeRoute::ms_fFollowNodeThresholdHeightChange, true,
                                                iTime, true);
        GivePedScriptedTask(iPedID, pTask, 1525);
        return 0;
    }
    case 1526:
    case 1527:
    case 1528:
    case 1529:
    case 1530:
    case 1531:
    case 1532:
    case 1533:
    case 1534:
    case 1535:
    case 1536:
    case 1537:
        CharInAngledAreaCheckCommand(CurrCommand);
        return 0;
    case 1538:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = false;
        if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
        {
            TempID = pPed->m_pMyVehicle->GetModelIndex();
            if (TempID == 438 || TempID == 420)
                LatestCmpFlagResult = true;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1539:
    {
        CollectParameters(6);
        const int iPedID = ScriptParams[0];
        const float x = *(float *)&ScriptParams[1];
        const float y = *(float *)&ScriptParams[2];
        const float z = *(float *)&ScriptParams[3];
        CVector vTarget(x, y, z);
        const int iMoveState = ScriptParams[4];
        const int iVehicleID = ScriptParams[5];
        pVehicle = NULL;
        if (iVehicleID >= 0)
            pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
        pTask = new CTaskComplexGoToPointAnyMeans(iMoveState, vTarget, pVehicle,
                                                  CTaskComplexGoToPointAnyMeans::ms_fTargetRadius, -1);
        GivePedScriptedTask(iPedID, pTask, 1539);
        return 0;
    }
    case 1540:
        CollectParameters(2);
        temp_float = CGeneral::GetATanOfXY(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1]);
        temp_float = temp_float * 180.0f / PI;
        temp_float = temp_float - 90.0f;
        while (temp_float < 0.0f)
            temp_float += 360.0f;
        *(float *)&ScriptParams[0] = temp_float;
        StoreParameters(1);
        return 0;
    case 1541:
        PlayAnimScriptCommand(1541);
        return 0;
    case 1542:
        CollectParameters(4);
        MinX = *(float *)&ScriptParams[0];
        MinY = *(float *)&ScriptParams[1];
        MaxX = *(float *)&ScriptParams[2];
        MaxY = *(float *)&ScriptParams[3];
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
        ThePaths.MakeRequestForNodesToBeLoaded(MinX, MaxX, MinY, MaxY);
        return 0;
    case 1543:
        ThePaths.ReleaseRequestedNodes();
        return 0;
    case 1546:
    {
        CollectParameters(1);
        const int index = ScriptParams[0];
        char dmName[256];
        CDecisionMakerTypesFileLoader::GetPedDMName(index, dmName);
        UniqueID = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CTheScripts::GetActualScriptThingIndex(UniqueID, 7);
        const int dm = CDecisionMakerTypesFileLoader::LoadDecisionMaker(dmName, 0, IsThisAMissionScript, -1);
        ScriptParams[0] = CTheScripts::GetNewUniqueScriptThingIndex(dm, 7);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 9);
        return 0;
    }
    case 1547:
    {
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        int iDecisionMakerIndex;
        if (ScriptParams[1] != -1)
        {
            iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[1], 7);
            if (iDecisionMakerIndex == -1)
                return 0;
        }
        else
            iDecisionMakerIndex = -1;
        pPed->GetPedIntelligence()->SetPedDecisionMakerType(iDecisionMakerIndex);
        return 0;
    }
    case 1549:
        CollectParameters(5);
        tempRGBA = CRGBA(ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4]);
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextDropShadowColour = tempRGBA;
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextDropShadow =
            ScriptParams[0];
        return 0;
    case 1550:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = CVehicleRecording::IsPlaybackGoingOnForCar(pVehicle);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1551:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const float fRange = *(float *)&ScriptParams[1];
        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            pPed->GetPedIntelligence()->SetSeeingRange(fRange);
            pPed->GetPedIntelligence()->SetHearingRange(fRange);
        }
        else
        {
            CPtrNode *pNode = CWorld::ms_listMovingEntityPtrs.GetHeadPtr();
            while (pNode)
            {
                CEntity *pEntity = (CEntity *)pNode->GetPtr();
                pNode = pNode->GetNextPtr();
                if (pEntity->GetType() == ENTITY_TYPE_PED)
                {
                    pPed = (CPed *)pEntity;
                    if (pPed->GetCharCreatedBy() == MISSION_CHAR)
                    {
                        pPed->GetPedIntelligence()->SetSeeingRange(fRange);
                        pPed->GetPedIntelligence()->SetHearingRange(fRange);
                    }
                }
            }
        }
        return 0;
    }
    case 1553:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ReadTextLabelFromScript(AnimName, 24);
        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, AnimName);
        UpdateCompareFlag(pAnim != NULL);
        return 0;
    case 1554:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ReadTextLabelFromScript(AnimName, 24);
        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, AnimName);
        CollectParameters(1);
        if (pAnim)
        {
            if (ScriptParams[0])
                pAnim->SetFlag(1);
            else
                pAnim->ClearFlag(1);
        }
        return 0;
    case 1555:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ReadTextLabelFromScript(AnimName, 24);
        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, AnimName);
        if (pAnim)
            temp_float = pAnim->GetCurrentTime() / pAnim->GetTotalTime();
        else
            temp_float = 0.0f;
        ScriptParams[0] = *(Int32 *)&temp_float;
        StoreParameters(1);
        return 0;
    case 1556:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ReadTextLabelFromScript(AnimName, 24);
        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, AnimName);
        CollectParameters(1);
        temp_float = *(float *)&ScriptParams[0];
        if (pAnim)
        {
            temp_float = temp_float * pAnim->GetTotalTime();
            pAnim->SetCurrentTime(temp_float);
        }
        return 0;
    case 1557:
    {
        UniqueID = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CTheScripts::GetActualScriptThingIndex(UniqueID, 4);
        const int iTaskID = CTaskSequences::GetAvailableSlot(IsThisAMissionScript);
        if (iTaskID >= 0 && iTaskID < 64)
        {
            CTaskSequences::ms_bIsOpened[iTaskID] = true;
            CTaskSequences::ms_taskSequence[iTaskID].Flush();
            CTaskSequences::ms_iActiveSequence = iTaskID;
            ScriptParams[0] = CTheScripts::GetNewUniqueScriptThingIndex(iTaskID, 4);
            if (IsThisAMissionScript)
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 8);
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
        return 0;
    }
    case 1558:
    {
        CollectParameters(1);
        const int iTaskID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 4);
        if (iTaskID >= 0 && iTaskID < 64)
        {
            CTaskSequences::ms_bIsOpened[iTaskID] = false;
            CTaskSequences::ms_iActiveSequence = -1;
        }
        return 0;
    }
    case 1560:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iTaskID = CTheScripts::GetActualScriptThingIndex(ScriptParams[1], 4);
        if (iTaskID >= 0 && iTaskID < 64)
        {
            CTask *pTask = new CTaskComplexUseSequence(iTaskID);
            GivePedScriptedTask(iPedID, pTask, 1560);
        }
        return 0;
    }
    case 1561:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->SetUsesCollision(true);
        else
            pPed->SetUsesCollision(false);
        return 0;
    case 1562:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ReadTextLabelFromScript(AnimName, 24);
        pAnim = RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, AnimName);
        if (pAnim)
            temp_float = pAnim->GetTotalTime() * 1000.0f;
        else
            temp_float = 0.0f;
        ScriptParams[0] = *(Int32 *)&temp_float;
        StoreParameters(1);
        return 0;
    case 1563:
        CollectParameters(1);
        UniqueID = ScriptParams[0];
        SequenceTaskID = CTheScripts::GetActualScriptThingIndex(UniqueID, 4);
        if (SequenceTaskID >= 0 && SequenceTaskID < 64)
        {
            CTaskSequences::ms_bIsOpened[SequenceTaskID] = false;
            CTaskSequences::ms_taskSequence[SequenceTaskID].SetCanBeEmptied(true);
            CTheScripts::ScriptSequenceTaskArray[SequenceTaskID].bUsed = false;
        }
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(UniqueID, 8);
        return 0;
    case 1565:
    {
        CollectParameters(6);
        UniqueID = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CTheScripts::GetActualScriptThingIndex(UniqueID, 6);
        const int iAttractorID = CScripted2dEffects::AddScripted2DEffect(-1.0f);
        const int iSequenceTaskID = CTheScripts::GetActualScriptThingIndex(ScriptParams[5], 4);
        if (iAttractorID >= 0 && iAttractorID < 64 && iSequenceTaskID >= 0 && iSequenceTaskID < 64)
        {
            CVector vPos(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);
            CVector vUse;
            float fUse = *(float *)&ScriptParams[3];
            fUse = fUse * PI / 180.0f;
            vUse.x = -CMaths::Sin(fUse);
            vUse.y = CMaths::Cos(fUse);
            vUse.z = 0.0f;
            vUse.Normalise();
            CVector vForward;
            float fForward = *(float *)&ScriptParams[4];
            fForward = fForward * PI / 180.0f;
            vForward.x = -CMaths::Sin(fForward);
            vForward.y = CMaths::Cos(fForward);
            vForward.z = 0.0f;
            vForward.Normalise();
            CScripted2dEffects::ms_effectSequenceTaskIDs[iAttractorID] = iSequenceTaskID;
            C2dEffect &effect = CScripted2dEffects::ms_effects[iAttractorID];
            effect.m_type = ET_PEDQUEUE;
            effect.m_posn = vPos;
            effect.attr.q.m_queueDir = vUse;
            effect.attr.q.m_useDir = vUse;
            effect.attr.q.m_forwardDir = vForward;
            effect.attr.q.m_type = QT_SCRIPTED;
            ScriptParams[0] = CTheScripts::GetNewUniqueScriptThingIndex(iAttractorID, 6);
            if (IsThisAMissionScript)
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 7);
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
        return 0;
    }
    case 1566:
        CollectParameters(1);
        UniqueID = ScriptParams[0];
        ActualIndex = CTheScripts::GetActualScriptThingIndex(UniqueID, 6);
        if (ActualIndex >= 0 && ActualIndex < 64)
            CScripted2dEffects::ms_activated[ActualIndex] = false;
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(UniqueID, 7);
        return 0;
    case 1569:
    {
        CollectParameters(4);
        const int iAttractorID = CTheScripts::GetActualScriptThingIndex(ScriptParams[2], 6);
        if (iAttractorID >= 0 && iAttractorID < 64)
        {
            GetCorrectPedModelIndexForEmergencyServiceType(ScriptParams[0], &ScriptParams[1]);
            if (ScriptParams[0] == PEDTYPE_COP)
                pPed = new CCopPed((eCopType)ScriptParams[1]);
            else if (ScriptParams[0] == PEDTYPE_MEDIC || ScriptParams[0] == PEDTYPE_FIRE)
                pPed = new CEmergencyPed(ScriptParams[0], ScriptParams[1]);
            else
                pPed = new CCivilianPed((ePedType)ScriptParams[0], ScriptParams[1]);
            pPed->SetCharCreatedBy(MISSION_CHAR);
            pPed->m_nPedFlags.bAllowMedicsToReviveMe = false;
            const C2dEffect &effect = CScripted2dEffects::ms_effects[iAttractorID];
            CPedAttractorPedPlacer::PlacePedAtEffect(effect, NULL, pPed, 0.01f);
            TempCoors = pPed->GetPosition();
            CTheScripts::ClearSpaceForMissionEntity(TempCoors, pPed);
            if (IsThisAMissionScript)
                pPed->m_nFlags.bIsStaticWaitingForCollision = true;
            CWorld::Add(pPed);
            const int iDefaultTaskType = ScriptParams[3];
            switch (iDefaultTaskType)
            {
            case 1502:
                pPed->GetPedIntelligence()->AddTaskDefault(
                    new CTaskComplexWanderStandard(4, CGeneral::GetRandomNumberInRange(0, 8)), false);
                break;
            case 1503:
                break;
            case 1504:
                pPed->GetPedIntelligence()->AddTaskDefault(
                    new CTaskComplexWanderCriminal(4, CGeneral::GetRandomNumberInRange(0, 8)), false);
                break;
            case 1466:
                pPed->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(0, true, false, 8.0f), false);
                break;
            default:
                pPed->GetPedIntelligence()->AddTaskDefault(
                    new CTaskComplexWanderStandard(4, CGeneral::GetRandomNumberInRange(0, 8)), false);
                break;
            }
            CTask *pTask = new CTaskComplexUseEffect((C2dEffect *)&effect, NULL);
            CEventScriptCommand event(TASK_PRIMARY_PRIMARY, pTask, false);
            CEvent *pEvent = pPed->GetPedIntelligence()->AddEvent(event, false);
            const int iVacantSlot = CPedScriptedTaskRecord::GetVacantSlot();
            CPedScriptedTaskRecord::ms_scriptedTasks[iVacantSlot].Set(pPed, 1569, (CEventScriptCommand *)pEvent);
            CPopulation::ms_nTotalMissionPeds++;
            ScriptParams[0] = CPools::GetPedPool().GetIndex(pPed);
            if (IsThisAMissionScript)
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
        return 0;
    }
    case 1570:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];
        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
        pTask = new CTaskComplexLeaveCar(pVehicle, 0, 0, false, false);
        GivePedScriptedTask(iPedID, pTask, 1570);
        return 0;
    }
    case 1571:
        CollectParameters(2);
        CStats::IncrementStat(ScriptParams[0], ScriptParams[1]);
        CStats::DisplayScriptStatUpdateMessage(1, ScriptParams[0], ScriptParams[1]);
        return 0;
    case 1572:
        CollectParameters(2);
        CStats::IncrementStat(ScriptParams[0], *(float *)&ScriptParams[1]);
        CStats::DisplayScriptStatUpdateMessage(1, ScriptParams[0], *(float *)&ScriptParams[1]);
        return 0;
    case 1573:
        CollectParameters(2);
        CStats::DecrementStat(ScriptParams[0], ScriptParams[1]);
        CStats::DisplayScriptStatUpdateMessage(0, ScriptParams[0], ScriptParams[1]);
        return 0;
    case 1574:
        CollectParameters(2);
        CStats::DecrementStat(ScriptParams[0], *(float *)&ScriptParams[1]);
        CStats::DisplayScriptStatUpdateMessage(0, ScriptParams[0], *(float *)&ScriptParams[1]);
        return 0;
    case 1575:
        CollectParameters(2);
        CStats::SetNewRecordStat(ScriptParams[0], ScriptParams[1]);
        CStats::DisplayScriptStatUpdateMessage(1, ScriptParams[0], ScriptParams[1]);
        return 0;
    case 1576:
        CollectParameters(2);
        CStats::SetNewRecordStat(ScriptParams[0], *(float *)&ScriptParams[1]);
        CStats::DisplayScriptStatUpdateMessage(1, ScriptParams[0], *(float *)&ScriptParams[1]);
        return 0;
    case 1577:
        CollectParameters(2);
        CStats::SetStatValue(ScriptParams[0], ScriptParams[1]);
        CStats::DisplayScriptStatUpdateMessage(1, ScriptParams[0], ScriptParams[1]);
        return 0;
    case 1578:
        CollectParameters(2);
        CStats::SetStatValue(ScriptParams[0], *(float *)&ScriptParams[1]);
        CStats::DisplayScriptStatUpdateMessage(1, ScriptParams[0], *(float *)&ScriptParams[1]);
        return 0;
    case 1582:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        pPed = CPools::GetPedPool().GetAt(iPedID);
        const int iCommandType = ScriptParams[1];
        const int iTaskStatus = CPedScriptedTaskRecord::GetStatus(pPed, iCommandType);
        ScriptParams[0] = iTaskStatus == -1 ? 7 : iTaskStatus;
        StoreParameters(1);
        return 0;
    }
    case 1583:
    {
        CollectParameters(1);
        const int iDefaultTaskType = ScriptParams[0];
        UniqueID = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CTheScripts::GetActualScriptThingIndex(UniqueID, 8);
        const int iGroupID = CPedGroups::AddGroup();
        CPedGroups::ms_groups[iGroupID].GetGroupIntelligence()->SetDefaultTaskAllocatorType(iDefaultTaskType);
        CPedGroups::ms_groups[iGroupID].SetGroupCreatedBy(1);
        ScriptParams[0] = CTheScripts::GetNewUniqueScriptThingIndex(iGroupID, 8);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 5);
        return 0;
    }
    case 1584:
    {
        CollectParameters(2);
        const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 8);
        const int iPedID = ScriptParams[1];
        pPed = CPools::GetPedPool().GetAt(iPedID);
        if (iGroupID >= 0 && iGroupID < 8)
        {
            if (!pPed->IsPlayer())
            {
                CEventScriptCommand event(TASK_PRIMARY_PRIMARY, new CTaskComplexBeInGroup(iGroupID, true), false);
                pPed->GetPedIntelligence()->AddEvent(event, false);
            }
            CPedGroups::ms_groups[iGroupID].GetGroupMembership()->SetLeader(pPed);
            CPedGroups::ms_groups[iGroupID].Process();
        }
        return 0;
    }
    case 1585:
    {
        CollectParameters(2);
        const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 8);
        const int iPedID = ScriptParams[1];
        pPed = CPools::GetPedPool().GetAt(iPedID);
        if (iGroupID >= 0 && iGroupID < 8)
        {
            CEventScriptCommand event(TASK_PRIMARY_PRIMARY, new CTaskComplexBeInGroup(iGroupID, false), false);
            pPed->GetPedIntelligence()->AddEvent(event, false);
            if (CPedGroups::ms_groups[iGroupID].GetGroupMembership()->CountMembersExcludingLeader() >= 7 &&
                CPedGroups::ms_groups[iGroupID].GetGroupMembership()->GetLeader() &&
                CPedGroups::ms_groups[iGroupID].GetGroupMembership()->GetLeader()->IsPlayer())
            {
                CPedGroups::ms_groups[iGroupID].GetGroupMembership()->RemoveNFollowers(1);
            }
            CPedGroups::ms_groups[iGroupID].GetGroupMembership()->AddFollower(pPed);
            CPedGroups::ms_groups[iGroupID].Process();
            CPed *pLeader = CPedGroups::ms_groups[iGroupID].GetGroupMembership()->GetLeader();
            if (pLeader)
            {
                CVehicle *pVeh = NULL;
                if (pLeader->m_nPedFlags.bInVehicle && pLeader->m_pMyVehicle)
                {
                    pVeh = pLeader->m_pMyVehicle;
                }
                else
                {
                    CTaskComplexEnterCarAsDriver *pTaskEnterCar =
                        (CTaskComplexEnterCarAsDriver *)pLeader->GetPedIntelligence()->FindTaskByType(
                            CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
                    if (pTaskEnterCar)
                        pVeh = pTaskEnterCar->GetTargetVehicle();
                }
                if (pVeh)
                {
                    bool bHasSpareSeat = false;
                    for (int i = 0; i < pVeh->m_nMaxPassengers; i++)
                    {
                        if (pVeh->pPassengers[i] == NULL)
                        {
                            bHasSpareSeat = true;
                            break;
                        }
                    }
                    if (bHasSpareSeat)
                    {
                        CEventLeaderEnteredCarAsDriver eventLeaderEnteredCar(pVeh);
                        eventLeaderEnteredCar.ComputeResponseTaskType(&CPedGroups::ms_groups[iGroupID]);
                        const int iTaskType = eventLeaderEnteredCar.GetResponseTaskType();
                        // The DWARF has both task type compares on the switch's line (6225) and ten lines without
                        // code before the first case's body: an empty label there (its value is unknowable, any
                        // unhandled one gives the same code) makes SimplifyCFG move the last case first (#463;
                        // docs/symptoms/case-out-of-line-order-needs-an-empty-label.md)
                        switch (iTaskType)
                        {
                        case CTaskTypes::TASK_GROUP_EXIT_CAR:
                            break;
                        case CTaskTypes::TASK_GROUP_ENTER_CAR:
                        {
                            CTaskComplexEnterCarAsPassenger task(pVeh, 0, true);
                            CPedGroups::ms_groups[iGroupID].GetGroupIntelligence()->SetScriptCommandTask(pPed, task);
                            if (!pPed->m_nPedFlags.bHasGroupDriveTask)
                            {
                                pPed->m_nPedFlags.bHasGroupDriveTask = true;
                                CTaskComplexSequence taskSequence;
                                taskSequence.AddTask(new CTaskSimpleCarDrive(pVeh, NULL, true));
                                const CTask *pTaskDefault =
                                    CPedGroups::ms_groups[iGroupID].GetGroupIntelligence()->GetTaskDefault(pPed);
                                if (pTaskDefault)
                                    taskSequence.AddTask(pTaskDefault->Clone());
                                CPedGroups::ms_groups[iGroupID].GetGroupIntelligence()->SetDefaultTask(pPed,
                                                                                                       taskSequence);
                            }
                            break;
                        }
                        case CTaskTypes::TASK_GROUP_ENTER_CAR_AND_PERFORM_SEQUENCE:
                        {
                            CEventLeaderEnteredCarAsDriver *pEvent = new CEventLeaderEnteredCarAsDriver(pVeh);
                            CEventGroupEvent groupEvent(pLeader, pEvent);
                            CPedGroups::ms_groups[iGroupID].GetGroupIntelligence()->AddEvent(groupEvent);
                            break;
                        }
                        }
                    }
                }
            }
        }
        return 0;
    }
    case 1586:
    {
        CollectParameters(1);
        const int UniqueID = ScriptParams[0];
        const int iGroupID = CTheScripts::GetActualScriptThingIndex(UniqueID, 8);
        bool bRemoveFromCleanup = true;
        if (iGroupID >= 0 && iGroupID < 8)
        {
            if (CPedGroups::ms_activeGroups[iGroupID] &&
                CPedGroups::ms_groups[iGroupID].GetGroupMembership()->GetLeader() &&
                CPedGroups::ms_groups[iGroupID].GetGroupMembership()->GetLeader()->IsPlayer())
            {
                CPedGroups::RemoveAllFollowersFromGroup(iGroupID);
                bRemoveFromCleanup = false;
            }
            else
            {
                CPedGroups::RemoveGroup(iGroupID);
            }
        }
        if (bRemoveFromCleanup && IsThisAMissionScript)
            CTheScripts::MissionCleanUp.RemoveEntityFromList(UniqueID, 5);
        return 0;
    }
    case 1587:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];
        pTask = new CTaskComplexLeaveAnyCar(0, true, false);
        GivePedScriptedTask(iPedID, pTask, 1587);
        return 0;
    }
    case 1588:
    {
        CollectParameters(5);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        pSecondPed = CPools::GetPedPool().GetAt(iOtherPedID);
        pTask = new CTaskComplexKillPedOnFoot(pSecondPed, -1, ScriptParams[2], ScriptParams[3], ScriptParams[4], 1);
        GivePedScriptedTask(iPedID, pTask, 1588);
        return 0;
    }
    case 1589:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iTargetPedID = ScriptParams[1];
        pSecondPed = CPools::GetPedPool().GetAt(iTargetPedID);
        pTask = new CTaskSimpleGunControl(pSecondPed, NULL, NULL, 0, 1, ScriptParams[2]);
        GivePedScriptedTask(iPedID, pTask, 1589);
        return 0;
    }
    case 1590:
        CollectParameters(9);
        return 0;
    case 1591:
    {
        CollectParameters(8);
        const int iPedID = ScriptParams[0];
        const float TargetRadius = *(float *)&ScriptParams[5];
        const float SlowDistance = *(float *)&ScriptParams[6];
        const int iOtherPedID = ScriptParams[7];
        pSecondPed = CPools::GetPedPool().GetAt(iOtherPedID);
        TempCoors = CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]);
        pTask = new CTaskComplexGoToPointShooting(ScriptParams[4], TempCoors, pSecondPed, CVector(0.0f, 0.0f, 0.0f),
                                                  TargetRadius, SlowDistance);
        GivePedScriptedTask(iPedID, pTask, 1591);
        return 0;
    }
    case 1592:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            CTaskSimpleSetStayInSamePlace task(ScriptParams[1] != 0);
            task.ProcessPed(pPed);
        }
        else
        {
            pTask = new CTaskSimpleSetStayInSamePlace(ScriptParams[1] != 0);
            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTask);
        }
        return 0;
    }
    case 1593:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        CPed *pOtherPed = CPools::GetPedPool().GetAt(iOtherPedID);
        pTask = new CTaskComplexTurnToFaceEntityOrCoord(pOtherPed, CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac,
                                                        CTaskSimpleAchieveHeading::ms_fHeadingTolerance);
        GivePedScriptedTask(iPedID, pTask, 1593);
        return 0;
    }
    case 1503:
    case 1504:
    case 1505:
    case 1507:
    case 1508:
    case 1509:
    case 1510:
    case 1511:
    case 1512:
    case 1514:
    case 1519:
    case 1520:
    case 1544:
    case 1545:
    case 1548:
    case 1552:
    case 1559:
    case 1564:
    case 1567:
    case 1568:
    case 1579:
    case 1580:
    case 1581:
        return 0;
    }
    return -1;
}
