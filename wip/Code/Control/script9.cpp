// Work in progress (#106): every function and case is drafted; 25 of the 26 function symbols in the compiled draft
// match: the 15 CTheScripts searchlight/checkpoint/effect helpers, the static initializer, ProcessCommands1700To1799
// and 8 weak copies from headers (CTaskComplexSeekEntity destructors and the like, not this unit's).
// Left: ProcessCommands1600To1699, 9,852 bytes against 9,844; every case but three matches case by case.
// - 1666/1668 (detach object/car): the original jump-threads GetAt's two failure edges straight to the end; ours
//   keeps a `movs r0, #0; cmp; beq` block and merges the two cases' detach tails. The TempVec computations (lines
//   3972-3974, before `if (pObj)` at 3978 in the line table) sit in GetAt's phi block, over JumpThreading's limit of
//   6 instructions. Moving them inside `if (pObj)` gives the control flow (and 9,840 bytes) but contradicts the line
//   table and still allocates the float registers differently; float locals, other GetAt forms and a single call
//   with a bool argument don't help.
// - 1651: the z store of vecDive merges into `stm r2!, {r0, r1, r6}` where the original has `strd` plus a later
//   `str r6, [sp, #0x6c]` (SelectionDAG store order; no construction variant changed it).
// Once it matches, check `make` for the unit's sections: the piece has AddScriptEffectSystem in a .text of its own.
// Moving the unit to src/ also needs CTaskComplexSeekEntity<CEntitySeekPosCalculatorRadiusAngleOffset>'s
// ControlSubTask (TaskSeekEntity.h's template body: same size, the AttachPedToEntity argument stores pair differently;
// CreateNextSubTask matches since #181's dangling-dbg.value fix) to match: script9 is the first object that defines
// them, so its copies are the linked ones (`make` showed it).
// Computing TempVec before GetAt in case 1666 alone gives that case the original's control flow and the function the
// original's size (9,844), but contradicts the line table (2026-10-31 journal).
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
#include "pathfind.h"
#include "../Effects/fxManager.h"
#include "../Effects/fxSystem.h"
#include "../Task/TaskSeekEntity.h"
#include "../Effects/fx.h"
#include "../Peds/PedTaskRecord.h"
#include "../Ragdoll/IKChain.h"
#include "../Renderer/2DEffect.h"
#include "../Task/TaskAttack.h"
#include "../Task/TaskPartner.h"
#include "../Vehicles/DamageMgr.h"
#include "../Weapons/WeaponInfo.h"
#include "carctrl.h"
#include "../FrontEnd/Radar.h"
#include "record.h"
#include "../Core/Fire.h"
#include "../Animation/CutsceneMgr.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskCollisionResponse.h"
#include "tag.h"
#include "../Maths/Rect.h"
#include "../ModelInfo/AtomicModelInfo.h"
#include "../Renderer/HierarchyIds.h"
#include "../Task/TaskAnims.h"
#include "../Task/TaskPolice.h"
#include <stdio.h>
#include <string.h>

// Globals.cpp
extern bool gbLARiots;

// [HELPERS BEGIN]
int32 CTheScripts::AddScriptEffectSystem(FxSystem_c *pNewFXSystem)
{
    UInt32 Index = 0;

    // the slot search has no found test: a full array writes past its end
    while ((ScriptEffectSystemArray[Index].bUsed) && (Index < 32))
    {
        Index++;
    }

    ScriptEffectSystemArray[Index].bUsed = TRUE;
    ScriptEffectSystemArray[Index].pFXSystem = pNewFXSystem;

    return GetNewUniqueScriptThingIndex(Index, 1);
}

void CTheScripts::RemoveScriptEffectSystem(int32 ScriptEffectSystemIndex)
{
    int32 ActualIndex;

    ActualIndex = GetActualScriptThingIndex(ScriptEffectSystemIndex, 1);

    if (ActualIndex != -1)
    {
        ScriptEffectSystemArray[ActualIndex].bUsed = FALSE;
        ScriptEffectSystemArray[ActualIndex].pFXSystem = NULL;
    }
}

int32 CTheScripts::AddScriptSearchLight(float NewSourceX, float NewSourceY, float NewSourceZ, CEntity *pSourceEntity,
                                        float NewPointAtX, float NewPointAtY, float NewPointAtZ, float NewRadius,
                                        float NewSourceRadius)
{
    UInt32 Index = 0;

    while ((ScriptSearchLightArray[Index].bUsed) && (Index < 8))
    {
        Index++;
    }

    ScriptSearchLightArray[Index].bUsed = TRUE;
    ScriptSearchLightArray[Index].bClipIfColliding = FALSE;
    ScriptSearchLightArray[Index].bRenderGroundLight = TRUE;
    ScriptSearchLightArray[Index].SearchLightState = 0x80;
    ScriptSearchLightArray[Index].SearchLightSource.Set(NewSourceX, NewSourceY, NewSourceZ);
    ScriptSearchLightArray[Index].SearchLightPointAt.Set(NewPointAtX, NewPointAtY, NewPointAtZ);
    ScriptSearchLightArray[Index].Radius = NewRadius;
    ScriptSearchLightArray[Index].SourceRadius = NewSourceRadius;
    ScriptSearchLightArray[Index].SearchLightPoint1.Set(0.0f, 0.0f, 0.0f);
    ScriptSearchLightArray[Index].SearchLightPoint2.Set(0.0f, 0.0f, 0.0f);
    ScriptSearchLightArray[Index].MoveSpeed = 0.0f;

    if (ScriptSearchLightArray[Index].pSearchLightTargetEntity)
    {
        ScriptSearchLightArray[Index].pSearchLightTargetEntity->CleanUpOldReference(
            &ScriptSearchLightArray[Index].pSearchLightTargetEntity);
    }
    ScriptSearchLightArray[Index].pSearchLightTargetEntity = NULL;

    if (ScriptSearchLightArray[Index].pSearchLightSourceEntity)
    {
        ScriptSearchLightArray[Index].pSearchLightSourceEntity->CleanUpOldReference(
            &ScriptSearchLightArray[Index].pSearchLightSourceEntity);
    }
    ScriptSearchLightArray[Index].pSearchLightSourceEntity = pSourceEntity;
    if (pSourceEntity)
    {
        pSourceEntity->RegisterReference(&ScriptSearchLightArray[Index].pSearchLightSourceEntity);
    }

    if (ScriptSearchLightArray[Index].pSearchLightBase)
    {
        ScriptSearchLightArray[Index].pSearchLightBase->CleanUpOldReference(
            (CEntity **)&ScriptSearchLightArray[Index].pSearchLightBase);
    }
    ScriptSearchLightArray[Index].pSearchLightBase = NULL;
    if (ScriptSearchLightArray[Index].pSearchLightHousing)
    {
        ScriptSearchLightArray[Index].pSearchLightHousing->CleanUpOldReference(
            (CEntity **)&ScriptSearchLightArray[Index].pSearchLightHousing);
    }
    ScriptSearchLightArray[Index].pSearchLightHousing = NULL;
    if (ScriptSearchLightArray[Index].pSearchLightBulb)
    {
        ScriptSearchLightArray[Index].pSearchLightBulb->CleanUpOldReference(
            (CEntity **)&ScriptSearchLightArray[Index].pSearchLightBulb);
    }
    ScriptSearchLightArray[Index].pSearchLightBulb = NULL;

    NumberOfScriptSearchLights++;

    return GetNewUniqueScriptThingIndex(Index, 2);
}

void CTheScripts::RemoveScriptSearchLight(int32 ScriptSearchLightIndex)
{
    int32 ActualIndex;

    ActualIndex = GetActualScriptThingIndex(ScriptSearchLightIndex, 2);

    if (ActualIndex != -1)
    {
        ScriptSearchLightArray[ActualIndex].bUsed = FALSE;
        ScriptSearchLightArray[ActualIndex].bClipIfColliding = FALSE;
        ScriptSearchLightArray[ActualIndex].bRenderGroundLight = TRUE;
        ScriptSearchLightArray[ActualIndex].SearchLightState = 0;
        ScriptSearchLightArray[ActualIndex].SearchLightSource.Set(0.0f, 0.0f, 0.0f);
        ScriptSearchLightArray[ActualIndex].SearchLightPointAt.Set(0.0f, 0.0f, 0.0f);
        ScriptSearchLightArray[ActualIndex].Radius = 0.0f;
        ScriptSearchLightArray[ActualIndex].SourceRadius = 0.0f;
        ScriptSearchLightArray[ActualIndex].SearchLightPoint1.Set(0.0f, 0.0f, 0.0f);
        ScriptSearchLightArray[ActualIndex].SearchLightPoint2.Set(0.0f, 0.0f, 0.0f);
        ScriptSearchLightArray[ActualIndex].MoveSpeed = 0.0f;

        if (ScriptSearchLightArray[ActualIndex].pSearchLightTargetEntity)
        {
            ScriptSearchLightArray[ActualIndex].pSearchLightTargetEntity->CleanUpOldReference(
                &ScriptSearchLightArray[ActualIndex].pSearchLightTargetEntity);
        }
        ScriptSearchLightArray[ActualIndex].pSearchLightTargetEntity = NULL;
        if (ScriptSearchLightArray[ActualIndex].pSearchLightSourceEntity)
        {
            ScriptSearchLightArray[ActualIndex].pSearchLightSourceEntity->CleanUpOldReference(
                &ScriptSearchLightArray[ActualIndex].pSearchLightSourceEntity);
        }
        ScriptSearchLightArray[ActualIndex].pSearchLightSourceEntity = NULL;
        if (ScriptSearchLightArray[ActualIndex].pSearchLightBase)
        {
            ScriptSearchLightArray[ActualIndex].pSearchLightBase->CleanUpOldReference(
                (CEntity **)&ScriptSearchLightArray[ActualIndex].pSearchLightBase);
        }
        ScriptSearchLightArray[ActualIndex].pSearchLightBase = NULL;
        if (ScriptSearchLightArray[ActualIndex].pSearchLightHousing)
        {
            ScriptSearchLightArray[ActualIndex].pSearchLightHousing->CleanUpOldReference(
                (CEntity **)&ScriptSearchLightArray[ActualIndex].pSearchLightHousing);
        }
        ScriptSearchLightArray[ActualIndex].pSearchLightHousing = NULL;
        if (ScriptSearchLightArray[ActualIndex].pSearchLightBulb)
        {
            ScriptSearchLightArray[ActualIndex].pSearchLightBulb->CleanUpOldReference(
                (CEntity **)&ScriptSearchLightArray[ActualIndex].pSearchLightBulb);
        }
        ScriptSearchLightArray[ActualIndex].pSearchLightBulb = NULL;

        NumberOfScriptSearchLights--;
    }
}

Bool8 CTheScripts::IsPointWithinSearchLight(CVector &Position, Int32 ActualSearchlightIndex)
{
    CVector ForwardEllipseUnitVector, SideEllipseUnitVector;
    float fLengthOfForwardVector, fLengthOfSideVector;
    float ComponentOfVectorAlongForward, ComponentOfVectorAlongSide;

    Bool8 ReturnValue = FALSE;

    ForwardEllipseUnitVector = ScriptSearchLightArray[ActualSearchlightIndex].vecEllipseForward;
    SideEllipseUnitVector = ScriptSearchLightArray[ActualSearchlightIndex].vecEllipseSide;

    fLengthOfForwardVector = ForwardEllipseUnitVector.NormaliseAndMag();
    fLengthOfSideVector = SideEllipseUnitVector.NormaliseAndMag();

    ComponentOfVectorAlongForward =
        DotProduct(Position - ScriptSearchLightArray[ActualSearchlightIndex].vecEllipseCentre,
                   ForwardEllipseUnitVector) /
        fLengthOfForwardVector;
    ComponentOfVectorAlongSide =
        DotProduct(Position - ScriptSearchLightArray[ActualSearchlightIndex].vecEllipseCentre, SideEllipseUnitVector) /
        fLengthOfSideVector;

    if (ComponentOfVectorAlongForward * ComponentOfVectorAlongForward +
            ComponentOfVectorAlongSide * ComponentOfVectorAlongSide <=
        1.0f)
    {
        ReturnValue = TRUE;
    }

    return ReturnValue;
}

Bool8 CTheScripts::IsEntityWithinSearchLight(int32 ScriptSearchLightIndex, CEntity *pEntityToCheck)
{
    int32 ActualIndex;
    CVector EntityPos;

    ActualIndex = GetActualScriptThingIndex(ScriptSearchLightIndex, 2);

    if (ActualIndex >= 0)
    {
        EntityPos = pEntityToCheck->GetPosition();

        if (IsPointWithinSearchLight(EntityPos, ActualIndex))
        {
            return TRUE;
        }
    }

    return FALSE;
}

Bool8 CTheScripts::IsEntityWithinAnySearchLight(CEntity *pEntityToCheck, Int32 *pSearchLightIndex)
{
    Int32 ArrayIndex;
    CVector EntityPos;

    *pSearchLightIndex = -1;

    EntityPos = pEntityToCheck->GetPosition();

    for (ArrayIndex = 0; ArrayIndex < 8; ArrayIndex++)
    {
        if (ScriptSearchLightArray[ArrayIndex].bUsed)
        {
            if (IsPointWithinSearchLight(EntityPos, ArrayIndex))
            {
                *pSearchLightIndex = (ScriptSearchLightArray[ArrayIndex].ReferenceIndex << 16) | ArrayIndex;
                return TRUE;
            }
        }
    }

    return FALSE;
}

void CTheScripts::MoveSearchLightBetweenTwoPoints(int32 ScriptSearchLightIndex, float X1, float Y1, float Z1, float X2,
                                                  float Y2, float Z2, float Speed)
{
    int32 ActualIndex;
    script_searchlight_struct *pSearchLight;
    float XDiff, YDiff, DistanceToPoint1Sqr, DistanceToPoint2Sqr;

    ActualIndex = GetActualScriptThingIndex(ScriptSearchLightIndex, 2);

    if (ActualIndex >= 0)
    {
        pSearchLight = &ScriptSearchLightArray[ActualIndex];

        XDiff = pSearchLight->SearchLightPointAt.x - X1;
        YDiff = pSearchLight->SearchLightPointAt.y - Y1;
        DistanceToPoint1Sqr = XDiff * XDiff + YDiff * YDiff;

        XDiff = pSearchLight->SearchLightPointAt.x - X2;
        YDiff = pSearchLight->SearchLightPointAt.y - Y2;
        DistanceToPoint2Sqr = XDiff * XDiff + YDiff * YDiff;

        pSearchLight->SearchLightPoint1.Set(X1, Y1, Z1);
        pSearchLight->SearchLightPoint2.Set(X2, Y2, Z2);

        if (DistanceToPoint1Sqr <= DistanceToPoint2Sqr)
        {
            pSearchLight->SearchLightState = 0x81;
        }
        else
        {
            pSearchLight->SearchLightState = 0x82;
        }

        pSearchLight->MoveSpeed = Speed;

        if (pSearchLight->pSearchLightTargetEntity)
        {
            pSearchLight->pSearchLightTargetEntity->CleanUpOldReference(&pSearchLight->pSearchLightTargetEntity);
        }
        pSearchLight->pSearchLightTargetEntity = NULL;
    }
}

void CTheScripts::MoveSearchLightToEntity(int32 ScriptSearchLightIndex, CEntity *pNewSearchLightTargetEntity,
                                          float Speed)
{
    int32 ActualIndex;
    script_searchlight_struct *pSearchLight;

    ActualIndex = GetActualScriptThingIndex(ScriptSearchLightIndex, 2);

    if (ActualIndex >= 0)
    {
        pSearchLight = &ScriptSearchLightArray[ActualIndex];

        pSearchLight->SearchLightState = 0x83;
        pSearchLight->SearchLightPoint1.Set(0.0f, 0.0f, 0.0f);
        pSearchLight->SearchLightPoint2.Set(0.0f, 0.0f, 0.0f);
        pSearchLight->MoveSpeed = Speed;

        if (pSearchLight->pSearchLightTargetEntity)
        {
            pSearchLight->pSearchLightTargetEntity->CleanUpOldReference(&pSearchLight->pSearchLightTargetEntity);
        }
        pSearchLight->pSearchLightTargetEntity = pNewSearchLightTargetEntity;
        pNewSearchLightTargetEntity->RegisterReference(&pSearchLight->pSearchLightTargetEntity);
    }
}

void CTheScripts::MoveSearchLightToPointAndStop(int32 ScriptSearchLightIndex, float X1, float Y1, float Z1, float Speed)
{
    int32 ActualIndex;
    script_searchlight_struct *pSearchLight;

    ActualIndex = GetActualScriptThingIndex(ScriptSearchLightIndex, 2);

    if (ActualIndex >= 0)
    {
        pSearchLight = &ScriptSearchLightArray[ActualIndex];

        pSearchLight->SearchLightPoint1.Set(X1, Y1, Z1);
        pSearchLight->SearchLightPoint2.Set(0.0f, 0.0f, 0.0f);
        pSearchLight->SearchLightState = 0x84;
        pSearchLight->MoveSpeed = Speed;

        if (pSearchLight->pSearchLightTargetEntity)
        {
            pSearchLight->pSearchLightTargetEntity->CleanUpOldReference(&pSearchLight->pSearchLightTargetEntity);
        }
        pSearchLight->pSearchLightTargetEntity = NULL;
    }
}

void CTheScripts::AttachSearchlightToSearchlightObject(int32 ScriptSearchLightIndex, CObject *pBaseObject,
                                                       CObject *pHousingObject, CObject *pBulbObject, float OffsetX,
                                                       float OffsetY, float OffsetZ)
{
    int32 ActualIndex;
    script_searchlight_struct *pSearchLight;

    ActualIndex = GetActualScriptThingIndex(ScriptSearchLightIndex, 2);

    if (ActualIndex >= 0)
    {
        ScriptSearchLightArray[ActualIndex].SearchLightSource.Set(OffsetX, OffsetY, OffsetZ);

        if (ScriptSearchLightArray[ActualIndex].pSearchLightSourceEntity)
        {
            ScriptSearchLightArray[ActualIndex].pSearchLightSourceEntity->CleanUpOldReference(
                &ScriptSearchLightArray[ActualIndex].pSearchLightSourceEntity);
        }
        ScriptSearchLightArray[ActualIndex].pSearchLightSourceEntity = NULL;

        if (ScriptSearchLightArray[ActualIndex].pSearchLightBase)
        {
            ScriptSearchLightArray[ActualIndex].pSearchLightBase->CleanUpOldReference(
                (CEntity **)&ScriptSearchLightArray[ActualIndex].pSearchLightBase);
        }
        ScriptSearchLightArray[ActualIndex].pSearchLightBase = pBaseObject;
        if (pBaseObject)
        {
            pBaseObject->RegisterReference((CEntity **)&ScriptSearchLightArray[ActualIndex].pSearchLightBase);
        }

        if (ScriptSearchLightArray[ActualIndex].pSearchLightHousing)
        {
            ScriptSearchLightArray[ActualIndex].pSearchLightHousing->CleanUpOldReference(
                (CEntity **)&ScriptSearchLightArray[ActualIndex].pSearchLightHousing);
        }
        ScriptSearchLightArray[ActualIndex].pSearchLightHousing = pHousingObject;
        if (pHousingObject)
        {
            pHousingObject->RegisterReference((CEntity **)&ScriptSearchLightArray[ActualIndex].pSearchLightHousing);
        }

        if (ScriptSearchLightArray[ActualIndex].pSearchLightBulb)
        {
            ScriptSearchLightArray[ActualIndex].pSearchLightBulb->CleanUpOldReference(
                (CEntity **)&ScriptSearchLightArray[ActualIndex].pSearchLightBulb);
        }
        ScriptSearchLightArray[ActualIndex].pSearchLightBulb = pBulbObject;
        if (pBulbObject)
        {
            pBulbObject->RegisterReference((CEntity **)&ScriptSearchLightArray[ActualIndex].pSearchLightBulb);
        }
    }
}

void CTheScripts::ProcessAllSearchLights()
{
    UInt8 loop;
    script_searchlight_struct *pSearchLight;
    CVector vecDiff, vecTranslation;
    float DistanceToPoint;

    for (loop = 0; loop < 8; loop++)
    {
        pSearchLight = &ScriptSearchLightArray[loop];
        if (pSearchLight->bUsed)
        {
            if (pSearchLight->SearchLightState & 0x80)
            {
                switch (pSearchLight->SearchLightState & 0x7f)
                {
                case 0:
                    break;
                case 1:
                    vecDiff = pSearchLight->SearchLightPoint1 - pSearchLight->SearchLightPointAt;
                    DistanceToPoint = vecDiff.Magnitude();
                    if (DistanceToPoint <= pSearchLight->MoveSpeed)
                    {
                        pSearchLight->SearchLightPointAt = pSearchLight->SearchLightPoint1;
                        pSearchLight->SearchLightState = 0x82;
                    }
                    else
                    {
                        vecDiff.Normalise();
                        vecDiff *= pSearchLight->MoveSpeed;
                        pSearchLight->SearchLightPointAt += vecDiff;
                    }
                    break;
                case 2:
                    vecDiff = pSearchLight->SearchLightPoint2 - pSearchLight->SearchLightPointAt;
                    DistanceToPoint = vecDiff.Magnitude();
                    if (DistanceToPoint <= pSearchLight->MoveSpeed)
                    {
                        pSearchLight->SearchLightPointAt = pSearchLight->SearchLightPoint2;
                        pSearchLight->SearchLightState = 0x81;
                    }
                    else
                    {
                        vecDiff.Normalise();
                        vecDiff *= pSearchLight->MoveSpeed;
                        pSearchLight->SearchLightPointAt += vecDiff;
                    }
                    break;
                case 3:
                    vecDiff = pSearchLight->pSearchLightTargetEntity->GetPosition() - pSearchLight->SearchLightPointAt;
                    DistanceToPoint = vecDiff.Magnitude();
                    if (DistanceToPoint <= pSearchLight->MoveSpeed)
                    {
                        pSearchLight->SearchLightPointAt = pSearchLight->pSearchLightTargetEntity->GetPosition();
                    }
                    else
                    {
                        vecDiff.Normalise();
                        vecDiff *= pSearchLight->MoveSpeed;
                        pSearchLight->SearchLightPointAt += vecDiff;
                    }
                    break;
                case 4:
                    vecDiff = pSearchLight->SearchLightPoint1 - pSearchLight->SearchLightPointAt;
                    DistanceToPoint = vecDiff.Magnitude();
                    if (DistanceToPoint <= pSearchLight->MoveSpeed)
                    {
                        pSearchLight->SearchLightPointAt = pSearchLight->SearchLightPoint1;
                        pSearchLight->SearchLightState = 0x80;
                        pSearchLight->SearchLightPoint1.Set(0.0f, 0.0f, 0.0f);
                        pSearchLight->MoveSpeed = 0.0f;
                    }
                    else
                    {
                        vecDiff.Normalise();
                        vecDiff *= pSearchLight->MoveSpeed;
                        pSearchLight->SearchLightPointAt += vecDiff;
                    }
                    break;
                }

                if (pSearchLight->pSearchLightBulb)
                {
                    vecDiff = pSearchLight->SearchLightPointAt - pSearchLight->pSearchLightBulb->GetPosition();
                    vecDiff.Normalise();

                    float fRotZ = CMaths::ATan2(-vecDiff.x, vecDiff.y);
                    float fRotX = CMaths::ATan2(vecDiff.z, vecDiff.Magnitude2D());

                    vecTranslation = pSearchLight->pSearchLightBulb->GetMatrix().GetTranslate();

                    pSearchLight->pSearchLightBulb->GetMatrix().SetRotateX(fRotX);
                    pSearchLight->pSearchLightBulb->GetMatrix().RotateZ(fRotZ);
                    pSearchLight->pSearchLightBulb->GetMatrix().Translate(vecTranslation);
                    pSearchLight->pSearchLightBulb->UpdateRwMatrix();
                    pSearchLight->pSearchLightBulb->UpdateRwFrame();

                    pSearchLight->pSearchLightHousing->GetMatrix().SetRotateX(fRotX);
                    pSearchLight->pSearchLightHousing->GetMatrix().RotateZ(fRotZ);
                    pSearchLight->pSearchLightHousing->GetMatrix().Translate(vecTranslation);
                    pSearchLight->pSearchLightHousing->UpdateRwMatrix();
                    pSearchLight->pSearchLightHousing->UpdateRwFrame();
                }
            }
        }
    }
}

void CTheScripts::RenderAllSearchLights()
{
    UInt8 loop;
    CEntity *pLightSource;

    for (loop = 0; loop < 8; loop++)
    {
        if (ScriptSearchLightArray[loop].bUsed)
        {
            pLightSource = ScriptSearchLightArray[loop].pSearchLightSourceEntity;
            if (pLightSource == NULL)
            {
                pLightSource = ScriptSearchLightArray[loop].pSearchLightBulb;
            }

            if (pLightSource)
            {
                CVector vecSearchLightSource = ScriptSearchLightArray[loop].SearchLightSource;
                vecSearchLightSource = Multiply3x3(pLightSource->GetMatrix(), vecSearchLightSource);
                vecSearchLightSource += pLightSource->GetPosition();

                CHeli::SearchLightCone(
                    534 + loop, vecSearchLightSource, ScriptSearchLightArray[loop].SearchLightPointAt,
                    ScriptSearchLightArray[loop].Radius, 1.0f, ScriptSearchLightArray[loop].bClipIfColliding,
                    ScriptSearchLightArray[loop].bRenderGroundLight, &ScriptSearchLightArray[loop].vecEllipseCentre,
                    &ScriptSearchLightArray[loop].vecEllipseForward, &ScriptSearchLightArray[loop].vecEllipseSide, true,
                    ScriptSearchLightArray[loop].SourceRadius, 0.0f, 0.0f, 1.0f);
            }
            else
            {
                CHeli::SearchLightCone(
                    534 + loop, ScriptSearchLightArray[loop].SearchLightSource,
                    ScriptSearchLightArray[loop].SearchLightPointAt, ScriptSearchLightArray[loop].Radius, 1.0f,
                    ScriptSearchLightArray[loop].bClipIfColliding, ScriptSearchLightArray[loop].bRenderGroundLight,
                    &ScriptSearchLightArray[loop].vecEllipseCentre, &ScriptSearchLightArray[loop].vecEllipseForward,
                    &ScriptSearchLightArray[loop].vecEllipseSide, true, ScriptSearchLightArray[loop].SourceRadius, 0.0f,
                    0.0f, 1.0f);
            }
        }
    }
}

int32 CTheScripts::AddScriptCheckpoint(float NewX, float NewY, float NewZ, float PointAtX, float PointAtY,
                                       float PointAtZ, float Size, int32 CheckpointType)
{
    UInt32 Index = 0, UniqueIndex;
    CVector vecSource, vecPointAt;
    UInt8 red, green, blue, alpha;

    while ((ScriptCheckpointArray[Index].bUsed) && (Index < 20))
    {
        Index++;
    }

    ScriptCheckpointArray[Index].bUsed = TRUE;

    UniqueIndex = GetNewUniqueScriptThingIndex(Index, 3);

    vecSource = CVector(NewX, NewY, NewZ);
    vecPointAt = CVector(PointAtX, PointAtY, PointAtZ);

    switch (CheckpointType)
    {
    case 0:
    case 1:
    case 2:
        red = COLMISSIONTUBE.red;
        green = COLMISSIONTUBE.green;
        blue = COLMISSIONTUBE.blue;
        alpha = COLMISSIONTUBE.alpha;
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        red = COLMISSIONTORUS.red;
        green = COLMISSIONTORUS.green;
        blue = COLMISSIONTORUS.blue;
        alpha = 96;
        break;
    }

    CCheckpoint *pNewCheckpoint = CCheckpoints::PlaceMarker(UniqueIndex, CheckpointType, vecSource, vecPointAt, Size,
                                                            red, green, blue, alpha, 1024, 0.075f, 0);

    ScriptCheckpointArray[Index].pCheckpoint = pNewCheckpoint;

    NumberOfScriptCheckpoints++;

    return UniqueIndex;
}

void CTheScripts::RemoveScriptCheckpoint(int32 ScriptCheckpointIndex)
{
    int32 ActualIndex;

    ActualIndex = GetActualScriptThingIndex(ScriptCheckpointIndex, 3);

    if (ActualIndex != -1)
    {
        ScriptCheckpointArray[ActualIndex].bUsed = FALSE;

        if (ScriptCheckpointArray[ActualIndex].pCheckpoint)
        {
            CCheckpoints::DeleteCP(ScriptCheckpointArray[ActualIndex].pCheckpoint->m_nIdentifier,
                                   ScriptCheckpointArray[ActualIndex].pCheckpoint->m_nType);
        }
        ScriptCheckpointArray[ActualIndex].pCheckpoint = NULL;

        NumberOfScriptCheckpoints--;
    }
}
// [HELPERS END]

Int8 CRunningScript::ProcessCommands1600To1699(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;

    CPed *pPed;
    CPed *pSecondPed;
    CVehicle *pVehicle;
    CVehicle *pSecondVehicle;

    CObject *pObj, *pSecondObj;

    CPlayerInfo *pPlayer;

    CVector TempCoors;
    CVector TempVec;
    CVector NewCoors;

    CVector ObjRightVec, ObjUpVec, ObjForwardVec;
    CVector rightVec, upVec, forwardVec;

    Int32 FXSystemIndex, ActualIndex;

    float temp_float;

    UInt16 GlobalVarIndex;
    Char ScriptDebugLabel[70];

    float NewX, NewY, NewZ;
    float DirX, DirY, DirZ;

    CVector CurrentObjectSpeed;

    CRGBA tempRGBA;
    float fHeading;
    Int32 loop;

    CTask *pTask;

    switch (CurrCommand)
    {
    // [CASES 1600-1650 BEGIN]
    case 1602:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];

        const int iEffectID = CTheScripts::GetActualScriptThingIndex(ScriptParams[1], 6);

        LatestCmpFlagResult = FALSE;
        if ((iEffectID >= 0) && (iEffectID < 64))
        {
            const C2dEffect &effect = CScripted2dEffects::ms_effects[iEffectID];

            CPed *pPedUsingEffect = GetPedAttractorManager()->GetPedUsingEffect(&effect, NULL);
            if (-1 == iPedID)
            {
                LatestCmpFlagResult = (pPedUsingEffect != NULL);
            }
            else
            {
                pPed = CPools::GetPedPool().GetAt(iPedID);
                LatestCmpFlagResult = (pPed == pPedUsingEffect);
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
    }
        return 0;
    case 1603:
    {
        CollectParameters(2);
        const int iSequenceTaskID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 4);
        const int iRepeatMode = ScriptParams[1];

        if ((iSequenceTaskID >= 0) && (iSequenceTaskID < 64))
        {
            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].SetRepeatMode(iRepeatMode);
        }
    }
        return 0;
    case 1606:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];
        pPed = CPools::GetPedPool().GetAt(iPedID);

        int iProgress = -1;
        const int iStage = CPedScriptedTaskRecord::GetStatus(pPed, 1560);
        if (iStage)
        {
            CTask *pTask = pPed->GetPedIntelligence()->GetTaskPrimary();

            CTaskComplexUseSequence *pTaskSequence = (CTaskComplexUseSequence *)pTask;

            if (pTaskSequence)
            {
                iProgress = pTaskSequence->GetProgress1();
            }
        }

        ScriptParams[0] = iProgress;
        StoreParameters(1);
    }
        return 0;
    case 1607:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];

        if (-1 != iPedID)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);

            if (g_ikChainMan.IsLooking(pPed))
            {
                g_ikChainMan.AbortLookAt(pPed, 500);
            }
        }
        else
        {
            pTask = new CTaskSimpleClearLookAt;

            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTask);
        }
    }
        return 0;
    case 1608:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];

        const float fFollowNodeThresholdDistance = *(float *)&ScriptParams[1];

        CPools::GetPedPool().GetAt(iPedID)->GetPedIntelligence()->SetFollowNodeThresholdDistance(
            fFollowNodeThresholdDistance);
    }
        return 0;
    case 1610:
        return 0;
    case 1611:
    {
        Char FXName[32];
        FxSystem_c *pNewFxSystem;

        ReadTextLabelFromScript(FXName, 32);

        CollectParameters(4);

        FXSystemIndex = CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 1);

        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];

        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }

        RwV3d FXPosition;
        FXPosition.x = NewX;
        FXPosition.y = NewY;
        FXPosition.z = NewZ;

        pNewFxSystem = g_fxMan.CreateFxSystem(FXName, &FXPosition, NULL, ScriptParams[3] != 0);

        if (pNewFxSystem)
        {
            ScriptParams[0] = CTheScripts::AddScriptEffectSystem(pNewFxSystem);
            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 4);
            }
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
    }
        return 0;
    case 1612:
        CollectParameters(1);
        FXSystemIndex = ScriptParams[0];

        ActualIndex = CTheScripts::GetActualScriptThingIndex(FXSystemIndex, 1);

        if (ActualIndex >= 0)
        {
            if (CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem)
            {
                CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem->Play();
            }
        }
        return 0;
    case 1613:
        return 0;
    case 1614:
        CollectParameters(1);
        FXSystemIndex = ScriptParams[0];

        ActualIndex = CTheScripts::GetActualScriptThingIndex(FXSystemIndex, 1);

        if (ActualIndex >= 0)
        {
            if (CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem)
            {
                CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem->Stop();
            }
        }
        return 0;
    case 1615:
        CollectParameters(1);
        FXSystemIndex = ScriptParams[0];

        ActualIndex = CTheScripts::GetActualScriptThingIndex(FXSystemIndex, 1);

        if (ActualIndex >= 0)
        {
            if (CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem)
            {
                CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem->PlayAndKill();
                CTheScripts::RemoveScriptEffectSystem(FXSystemIndex);

                if (IsThisAMissionScript)
                {
                    CTheScripts::MissionCleanUp.RemoveEntityFromList(FXSystemIndex, 4);
                }
            }
        }
        return 0;
    case 1616:
        CollectParameters(1);
        FXSystemIndex = ScriptParams[0];

        ActualIndex = CTheScripts::GetActualScriptThingIndex(FXSystemIndex, 1);

        if (ActualIndex >= 0)
        {
            if (CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem)
            {
                CTheScripts::ScriptEffectSystemArray[ActualIndex].pFXSystem->Kill();
                CTheScripts::RemoveScriptEffectSystem(FXSystemIndex);

                if (IsThisAMissionScript)
                {
                    CTheScripts::MissionCleanUp.RemoveEntityFromList(FXSystemIndex, 4);
                }
            }
        }
        return 0;
    case 1617:
        return 0;
    case 1618:
        CollectParameters(1);

        ScriptParams[0] = CStats::GetStatValue(ScriptParams[0]);
        StoreParameters(1);
        return 0;
    case 1619:
        CollectParameters(1);

        temp_float = CStats::GetStatValue(ScriptParams[0]);
        *(float *)&ScriptParams[0] = temp_float;
        StoreParameters(1);
        return 0;
    case 1620:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);

        if (ScriptParams[1])
        {
            pObj->m_nPhysicalFlags.bRenderScorched = TRUE;
        }
        else
        {
            pObj->m_nPhysicalFlags.bRenderScorched = FALSE;
        }
        return 0;
    case 1621:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iObjectID = ScriptParams[1];
        int iLookTime = ScriptParams[2];

        if (iLookTime == -1)
        {
            iLookTime = 20000;
        }
        else if (iLookTime == -2)
        {
            iLookTime = 999999;
        }

        pObj = CPools::GetObjectPool().GetAt(iObjectID);

        if (-1 != iPedID)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            g_ikChainMan.LookAt("COMMAND_TASK_LOOK_AT_OBJECT", pPed, pObj, iLookTime, -1, NULL, false, 0.25f, 500, 6,
                                true);
        }
        else
        {
            RwV3d offset = {0.0f, 0.0f, 0.0f};
            pTask = new CTaskSimpleTriggerLookAt(pObj, iLookTime, -1, offset, true, 0.25f, 1000, 3);

            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTask);
        }
    }
        return 0;
    case 1622:
        CollectParameters(1);

        fHeading = *(float *)&ScriptParams[0];

        while (fHeading < 0.0f)
        {
            fHeading += 360.0f;
        }

        while (fHeading > 360.0f)
        {
            fHeading -= 360.0f;
        }

        ScriptParams[0] = *(Int32 *)&fHeading;
        StoreParameters(1);
        return 0;
    case 1623:
        CollectParameters(2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        {
            int32 PanelId;
            const eDoors DoorId = (eDoors)ScriptParams[1];
            PanelId = CDamageManager::GetCarNodeIndexFromDoor(DoorId);

            if (!pVehicle->IsDoorMissing(DoorId))
            {
                if (((CAutomobile *)pVehicle)->m_aCarNodes[PanelId])
                {
                    pVehicle->OpenDoor(NULL, PanelId, DoorId, 1.0f, true);
                }
            }
        }
        return 0;
    case 1625:
    case 1626:
        return 0;
    case 1627:
    {
        CollectParameters(1);
        const int iPickupID = ScriptParams[0];

        Int32 PickupIndex = CPickups::GetActualPickupIndex(iPickupID);
        CVector coordVec;
        if (PickupIndex != -1)
        {
            coordVec = CPickups::aPickUps[PickupIndex].GetCoors();
        }
        else
        {
            coordVec.x = 0.0f;
            coordVec.y = 0.0f;
            coordVec.z = -100.0f;
        }

        *(float *)&ScriptParams[0] = coordVec.x;
        *(float *)&ScriptParams[1] = coordVec.y;
        *(float *)&ScriptParams[2] = coordVec.z;
        StoreParameters(3);
    }
        return 0;
    case 1628:
    {
        CollectParameters(1);
        const int UniqueID = ScriptParams[0];

        const int iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(UniqueID, 7);

        if ((iDecisionMakerIndex >= 0) && (iDecisionMakerIndex < 20))
        {
            if (CTheScripts::ScriptResourceManager.RemoveFromResourceManager(UniqueID, 3, this))
            {
                CDecisionMakerTypesFileLoader::UnloadDecisionMaker(iDecisionMakerIndex);
            }
        }

        if (IsThisAMissionScript)
        {
            CTheScripts::MissionCleanUp.RemoveEntityFromList(UniqueID, 9);
        }
    }
        return 0;
    case 1629:
    case 1630:
    case 1631:
    case 1632:
        GlobalVarIndex = GetIndexOfGlobalVariable();
        ReadTextLabelFromScript(ScriptDebugLabel, 70);
        return 0;
    case 1633:
    case 1634:
        ReadTextLabelFromScript(ScriptDebugLabel, 70);
        return 0;
    case 1635:
    case 1636:
        ReadTextLabelFromScript(ScriptDebugLabel, 70);
        CollectParameters(1);
        return 0;
    case 1637:
        CollectParameters(1);
        ScriptParams[0] = CPools::GetPedPool().GetAt(ScriptParams[0])->GetModelIndex();
        StoreParameters(1);
        return 0;
    case 1638:
        return 0;
    case 1639:
    {
        CollectParameters(5);
        const int iPedID = ScriptParams[0];
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        CVector vecAimTarget(NewX, NewY, NewZ);
        pTask = new CTaskSimpleGunControl(NULL, &vecAimTarget, NULL, 0, 500, ScriptParams[4]);

        GivePedScriptedTask(iPedID, pTask, CurrCommand);
    }
        return 0;
    case 1640:
    {
        CollectParameters(5);
        const int iPedID = ScriptParams[0];

        TempCoors.x = *(float *)&ScriptParams[1];
        TempCoors.y = *(float *)&ScriptParams[2];
        TempCoors.z = *(float *)&ScriptParams[3];

        pTask = NULL;

        if (-1 != iPedID)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            if (CWeaponInfo::GetWeaponInfo(pPed->GetWeapon()->GetWeaponType(), 1)->m_nFlags & WEAPONINFO_THROW)
            {
                pTask = new CTaskSimpleThrowControl(NULL, &TempCoors);
            }
        }

        if (!pTask)
        {
            pTask = new CTaskSimpleGunControl(NULL, &TempCoors, NULL, 3, 5, ScriptParams[4]);
        }
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
    }
        return 0;
    case 1641:
    {
        Char FXName[32];
        FxSystem_c *pNewFxSystem = NULL;

        ReadTextLabelFromScript(FXName, 32);

        CollectParameters(5);

        FXSystemIndex = CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 1);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }

        RwV3d FXPosition;
        FXPosition.x = NewX;
        FXPosition.y = NewY;
        FXPosition.z = NewZ;

        if (!pPed->GetRwObject())
        {
            pPed->CreateRwObject();
        }
        RwMatrix *pParentMat = pPed->GetRwMatrix();

        if (pParentMat)
        {
            pNewFxSystem = g_fxMan.CreateFxSystem(FXName, &FXPosition, pParentMat, ScriptParams[4] != 0);
        }

        if (pNewFxSystem)
        {
            ScriptParams[0] = CTheScripts::AddScriptEffectSystem(pNewFxSystem);
            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 4);
            }
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
    }
        return 0;
    case 1642:
    {
        Char FXName[32];
        FxSystem_c *pNewFxSystem = NULL;
        RwMatrix EffectOrientationMatrix;

        ReadTextLabelFromScript(FXName, 32);

        CollectParameters(8);

        FXSystemIndex = CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 1);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }

        CVector PositionVector(NewX, NewY, NewZ);

        DirX = *(float *)&ScriptParams[4];
        DirY = *(float *)&ScriptParams[5];
        DirZ = *(float *)&ScriptParams[6];

        CVector DirectionVector(DirX, DirY, DirZ);
        g_fx.CreateMatFromVec(&EffectOrientationMatrix, &PositionVector, &DirectionVector);

        if (pPed->GetRwObject() == NULL)
        {
            pPed->CreateRwObject();
        }
        RwMatrix *pParentMat = pPed->GetRwMatrix();

        if (pParentMat)
        {
            pNewFxSystem = g_fxMan.CreateFxSystem(FXName, &EffectOrientationMatrix, pParentMat, ScriptParams[7] != 0);
        }

        if (pNewFxSystem)
        {
            ScriptParams[0] = CTheScripts::AddScriptEffectSystem(pNewFxSystem);
            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 4);
            }
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
    }
        return 0;
    case 1643:
    {
        Char FXName[32];
        FxSystem_c *pNewFxSystem = NULL;

        ReadTextLabelFromScript(FXName, 32);

        CollectParameters(5);

        FXSystemIndex = CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 1);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }

        RwV3d FXPosition;
        FXPosition.x = NewX;
        FXPosition.y = NewY;
        FXPosition.z = NewZ;

        if (!pVehicle->GetRwObject())
        {
            pVehicle->CreateRwObject();
        }
        RwMatrix *pParentMat = pVehicle->GetRwMatrix();

        if (pParentMat)
        {
            pNewFxSystem = g_fxMan.CreateFxSystem(FXName, &FXPosition, pParentMat, ScriptParams[4] != 0);
        }

        if (pNewFxSystem)
        {
            ScriptParams[0] = CTheScripts::AddScriptEffectSystem(pNewFxSystem);
            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 4);
            }
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
    }
        return 0;
    case 1644:
    {
        Char FXName[32];
        FxSystem_c *pNewFxSystem = NULL;
        RwMatrix EffectOrientationMatrix;

        ReadTextLabelFromScript(FXName, 32);

        CollectParameters(8);

        FXSystemIndex = CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 1);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }

        CVector PositionVector(NewX, NewY, NewZ);

        DirX = *(float *)&ScriptParams[4];
        DirY = *(float *)&ScriptParams[5];
        DirZ = *(float *)&ScriptParams[6];

        CVector DirectionVector(DirX, DirY, DirZ);
        g_fx.CreateMatFromVec(&EffectOrientationMatrix, &PositionVector, &DirectionVector);

        if (pVehicle->GetRwObject() == NULL)
        {
            pVehicle->CreateRwObject();
        }
        RwMatrix *pParentMat = pVehicle->GetRwMatrix();

        if (pParentMat)
        {
            pNewFxSystem = g_fxMan.CreateFxSystem(FXName, &EffectOrientationMatrix, pParentMat, ScriptParams[7] != 0);
        }

        if (pNewFxSystem)
        {
            ScriptParams[0] = CTheScripts::AddScriptEffectSystem(pNewFxSystem);
            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 4);
            }
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
    }
        return 0;
    case 1645:
    {
        Char FXName[32];
        FxSystem_c *pNewFxSystem = NULL;

        ReadTextLabelFromScript(FXName, 32);

        CollectParameters(5);

        FXSystemIndex = CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 1);

        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }

        RwV3d FXPosition;
        FXPosition.x = NewX;
        FXPosition.y = NewY;
        FXPosition.z = NewZ;

        if (!pObj->GetRwObject())
        {
            pObj->CreateRwObject();
        }
        RwMatrix *pParentMat = pObj->GetRwMatrix();

        if (pParentMat)
        {
            pNewFxSystem = g_fxMan.CreateFxSystem(FXName, &FXPosition, pParentMat, ScriptParams[4] != 0);
        }

        if (pNewFxSystem)
        {
            ScriptParams[0] = CTheScripts::AddScriptEffectSystem(pNewFxSystem);
            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 4);
            }
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
    }
        return 0;
    case 1646:
    {
        Char FXName[32];
        FxSystem_c *pNewFxSystem = NULL;
        RwMatrix EffectOrientationMatrix;

        ReadTextLabelFromScript(FXName, 32);

        CollectParameters(8);

        FXSystemIndex = CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 1);

        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }

        CVector PositionVector(NewX, NewY, NewZ);

        DirX = *(float *)&ScriptParams[4];
        DirY = *(float *)&ScriptParams[5];
        DirZ = *(float *)&ScriptParams[6];

        CVector DirectionVector(DirX, DirY, DirZ);
        g_fx.CreateMatFromVec(&EffectOrientationMatrix, &PositionVector, &DirectionVector);

        if (pObj->GetRwObject() == NULL)
        {
            pObj->CreateRwObject();
        }
        RwMatrix *pParentMat = pObj->GetRwMatrix();

        if (pParentMat)
        {
            pNewFxSystem = g_fxMan.CreateFxSystem(FXName, &EffectOrientationMatrix, pParentMat, ScriptParams[7] != 0);
        }

        if (pNewFxSystem)
        {
            ScriptParams[0] = CTheScripts::AddScriptEffectSystem(pNewFxSystem);
            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 4);
            }
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
    }
        return 0;
    case 1647:
    case 1648:
    case 1649:
        return 0;
    case 1650:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];

        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
        pTask = new CTaskComplexDestroyCar(pVehicle, 0, 0, 0);

        GivePedScriptedTask(iPedID, pTask, CurrCommand);
    }
        return 0;
    // [CASES 1600-1650 END]
    // [CASES 1651-1699 BEGIN]
    case 1651:
        CollectParameters(4);
        {
            const int iPedID = ScriptParams[0];
            CVector vecDive(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], 0.0f);
            vecDive.Normalise();
            pTask = new CTaskComplexEvasiveDiveAndGetUp(NULL, ScriptParams[3], vecDive, true);
            GivePedScriptedTask(iPedID, pTask, 1651);
        }
        return 0;
    case 1652:
    {
        Char CustomPlateString[9];
        CBaseModelInfo *pModelInfo;
        CVehicleModelInfo *pVehicleModelInfo;

        CollectParameters(1);

        ReadTextLabelFromScript(CustomPlateString, 9);

        for (loop = 0; loop < 8; loop++)
        {
            if ((CustomPlateString[loop] == '_') || (CustomPlateString[loop] == 0))
            {
                CustomPlateString[loop] = ' ';
            }
        }

        CustomPlateString[8] = 0;

        pModelInfo = CModelInfo::GetModelInfo(ScriptParams[0]);

        if (pModelInfo)
        {
            if (pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
            {
                pVehicleModelInfo = (CVehicleModelInfo *)pModelInfo;
                if (pVehicleModelInfo->CustomCarPlatingAvailable())
                {
                    pVehicleModelInfo->SetCustomCarPlateText(CustomPlateString);
                }
            }
        }
    }
        return 0;
    case 1653:
        return 0;
    case 1654:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        pTask = new CTaskComplexShuffleSeats(pVehicle);
        GivePedScriptedTask(ScriptParams[0], pTask, 1654);
        return 0;
    case 1655:
        CollectParameters(4);
        {
            const int iPedID = ScriptParams[0];
            const int iOtherPedID = ScriptParams[1];
            const bool bIsLeader = (ScriptParams[2] != 0);
            const bool bRepeat = (ScriptParams[3] != 0);

            CPed *pOtherPed = CPools::GetPedPool().GetAt(iOtherPedID);

            int32 numLoops = 4;
            if (bRepeat)
            {
                numLoops = -1;
            }

            pTask = new CTaskComplexPartnerChat("COMMAND_TASK_CHAT_WITH_CHAR", pOtherPed, bIsLeader, 0.5f, numLoops,
                                                true, true, CVector(0.0f, 0.0f, 0.0f));
            GivePedScriptedTask(iPedID, pTask, 1655);
        }
        return 0;
    case 1656:
        return 0;
    case 1657:
        CollectParameters(9);
        {
            const int iVehicleID = ScriptParams[0];
            CVector Offset;
            CVector LookAt;
            float Tilt;
            int16 iSwitchMode = ScriptParams[8];

            Offset = CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]);
            LookAt = CVector(*(float *)&ScriptParams[4], *(float *)&ScriptParams[5], *(float *)&ScriptParams[6]);
            Tilt = *(float *)&ScriptParams[7];

            TheCamera.TakeControlAttachToEntity(NULL, CPools::GetVehiclePool().GetAt(iVehicleID), Offset, LookAt, Tilt,
                                                iSwitchMode, 1);
        }
        return 0;
    case 1658:
        CollectParameters(7);
        {
            const int iVehicleID = ScriptParams[0];
            const int iVehicleID2 = ScriptParams[4];
            CVector Offset;
            CVector LookAt;
            float Tilt;
            int16 iSwitchMode = ScriptParams[6];

            Offset = CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]);
            Tilt = *(float *)&ScriptParams[5];

            pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
            TheCamera.TakeControlAttachToEntity(CPools::GetVehiclePool().GetAt(iVehicleID2), pVehicle, Offset, LookAt,
                                                Tilt, iSwitchMode, 1);
        }
        return 0;
    case 1659:
        CollectParameters(7);
        {
            const int iVehicleID = ScriptParams[0];
            const int iCharID = ScriptParams[4];
            CVector Offset;
            CVector LookAt;
            float Tilt;
            int16 iSwitchMode = ScriptParams[6];

            Offset = CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]);
            Tilt = *(float *)&ScriptParams[5];

            pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
            TheCamera.TakeControlAttachToEntity(CPools::GetPedPool().GetAt(iCharID), pVehicle, Offset, LookAt, Tilt,
                                                iSwitchMode, 1);
        }
        return 0;
    case 1660:
        CollectParameters(9);
        {
            const int iCharID = ScriptParams[0];
            CVector Offset;
            CVector LookAt;
            float Tilt;
            int16 iSwitchMode = ScriptParams[8];

            Offset = CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]);
            LookAt = CVector(*(float *)&ScriptParams[4], *(float *)&ScriptParams[5], *(float *)&ScriptParams[6]);
            Tilt = *(float *)&ScriptParams[7];

            TheCamera.TakeControlAttachToEntity(NULL, CPools::GetPedPool().GetAt(iCharID), Offset, LookAt, Tilt,
                                                iSwitchMode, 1);
        }
        return 0;
    case 1661:
        CollectParameters(7);
        {
            const int iCharID = ScriptParams[0];
            const int iVehicleID = ScriptParams[4];
            CVector Offset;
            CVector LookAt;
            float Tilt;
            int16 iSwitchMode = ScriptParams[6];

            Offset = CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]);
            Tilt = *(float *)&ScriptParams[5];

            TheCamera.TakeControlAttachToEntity(CPools::GetVehiclePool().GetAt(iVehicleID),
                                                CPools::GetPedPool().GetAt(iCharID), Offset, LookAt, Tilt, iSwitchMode,
                                                1);
        }
        return 0;
    case 1662:
        CollectParameters(7);
        {
            const int iCharID = ScriptParams[0];
            const int iCharID2 = ScriptParams[4];
            CVector Offset;
            CVector LookAt;
            float Tilt;
            int16 iSwitchMode = ScriptParams[6];

            Offset = CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]);
            Tilt = *(float *)&ScriptParams[5];

            TheCamera.TakeControlAttachToEntity(CPools::GetPedPool().GetAt(iCharID2),
                                                CPools::GetPedPool().GetAt(iCharID), Offset, LookAt, Tilt, iSwitchMode,
                                                1);
        }
        return 0;
    case 1663:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        pVehicle->OverrideLights = ScriptParams[1];
        return 0;
    case 1664:
        CollectParameters(2);
        {
            const int iAttractorID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 6);

            if ((iAttractorID >= 0) && (iAttractorID < 64))
            {
                const int iPedType = ScriptParams[1];
                CScripted2dEffects::ms_userLists[iAttractorID].AddUserByType(iPedType);
            }
        }
        return 0;
    case 1665:
        CollectParameters(8);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        TempCoors.x = *(float *)&ScriptParams[2];
        TempCoors.y = *(float *)&ScriptParams[3];
        TempCoors.z = *(float *)&ScriptParams[4];
        TempVec.x = *(float *)&ScriptParams[5] * PI / 180.0f;
        TempVec.y = *(float *)&ScriptParams[6] * PI / 180.0f;
        TempVec.z = *(float *)&ScriptParams[7] * PI / 180.0f;
        pObj->AttachEntityToEntity(pVehicle, TempCoors, TempVec);
        return 0;
    case 1666:
        CollectParameters(5);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        TempVec.x = *(float *)&ScriptParams[1] * PI / 180.0f;
        TempVec.y = -*(float *)&ScriptParams[2] * PI / 180.0f;
        TempVec.z = *(float *)&ScriptParams[3];
        if (pObj)
        {
            if (pObj->m_pAttachToEntity)
            {
                if (ScriptParams[4])
                {
                    pObj->DettachEntityFromEntity(TempVec.x, TempVec.y, TempVec.z, true);
                }
                else
                {
                    pObj->DettachEntityFromEntity(TempVec.x, TempVec.y, TempVec.z, false);
                }
            }
        }
        return 0;
    case 1667:
        CollectParameters(8);
        pSecondVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        TempCoors.x = *(float *)&ScriptParams[2];
        TempCoors.y = *(float *)&ScriptParams[3];
        TempCoors.z = *(float *)&ScriptParams[4];
        TempVec.x = *(float *)&ScriptParams[5] * PI / 180.0f;
        TempVec.y = *(float *)&ScriptParams[6] * PI / 180.0f;
        TempVec.z = *(float *)&ScriptParams[7] * PI / 180.0f;
        if (TempCoors.x <= -999.9f)
        {
            pSecondVehicle->AttachEntityToEntity(pVehicle, (CVector *)NULL, (RtQuat *)NULL);
        }
        else
        {
            pSecondVehicle->AttachEntityToEntity(pVehicle, TempCoors, TempVec);
        }
        return 0;
    case 1668:
        CollectParameters(5);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        TempVec.x = *(float *)&ScriptParams[1] * PI / 180.0f;
        TempVec.y = -*(float *)&ScriptParams[2] * PI / 180.0f;
        TempVec.z = *(float *)&ScriptParams[3];
        if (pVehicle)
        {
            if (pVehicle->m_pAttachToEntity)
            {
                if (ScriptParams[4])
                {
                    pVehicle->DettachEntityFromEntity(TempVec.x, TempVec.y, TempVec.z, true);
                }
                else
                {
                    pVehicle->DettachEntityFromEntity(TempVec.x, TempVec.y, TempVec.z, false);
                }
            }
        }
        return 0;
    case 1669:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pObj)
        {
            if (pObj->m_pAttachToEntity)
            {
                LatestCmpFlagResult = TRUE;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1670:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pVehicle)
        {
            if (pVehicle->m_pAttachToEntity)
            {
                LatestCmpFlagResult = TRUE;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1671:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];
        pPed = CPools::GetPedPool().GetAt(iPedID);
        pPed->GetPedIntelligence()->ClearTasks(true, true);
    }
        return 0;
    case 1672:
        CollectParameters(4);
        {
            const int iPedID = ScriptParams[0];

            if (iPedID != -1)
            {
                pPed = CPools::GetPedPool().GetAt(iPedID);
                CTaskSimpleTogglePedThreatScanner task(ScriptParams[1], ScriptParams[2], ScriptParams[3]);
                task.ProcessPed(pPed);
            }
            else
            {
                pTask = new CTaskSimpleTogglePedThreatScanner(ScriptParams[1], ScriptParams[2], ScriptParams[3]);
                CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTask);
            }
        }
        return 0;
    case 1673:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            const eDoors iDoor = (eDoors)ScriptParams[1];
            const bool bState = (ScriptParams[2] != 0);

            int32 iDoorIndex = CDamageManager::GetCarNodeIndexFromDoor(iDoor);

            ((CAutomobile *)pVehicle)->PopDoor(iDoorIndex, iDoor, bState);
        }
        return 0;
    case 1674:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            const eDoors iDoor = (eDoors)ScriptParams[1];

            int32 iDoorIndex = CDamageManager::GetCarNodeIndexFromDoor(iDoor);

            ((CAutomobile *)pVehicle)->FixDoor(iDoorIndex, iDoor);
        }
        return 0;
    case 1675:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        if (pVehicle->pDriver)
        {
            pTask = new CTaskComplexLeaveAnyCar(0, true, false);
            const int iPedID = CPools::GetPedPool().GetIndex(pVehicle->pDriver);
            GivePedScriptedTask(iPedID, pTask, 1675);
        }

        for (loop = 0; loop < pVehicle->m_nMaxPassengers; loop++)
        {
            if (pVehicle->pPassengers[loop])
            {
                const int iDelay = CGeneral::GetRandomNumberInRange(loop * 500 + 250, loop * 500 + 750);
                pTask = new CTaskComplexLeaveAnyCar(iDelay, true, false);
                const int iPedID = CPools::GetPedPool().GetIndex(pVehicle->pPassengers[loop]);
                GivePedScriptedTask(iPedID, pTask, 1675);
            }
        }
        return 0;
    case 1676:
        CollectParameters(1);
        pPlayer = &CWorld::Players[ScriptParams[0]];
        LatestCmpFlagResult = FALSE;
        if (pPlayer->pPed->GetWeaponLockOnTarget())
        {
            LatestCmpFlagResult = TRUE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1677:
        *(float *)&ScriptParams[0] = TheCamera.Cams[TheCamera.ActiveCam].Source.x;
        *(float *)&ScriptParams[1] = TheCamera.Cams[TheCamera.ActiveCam].Source.y;
        *(float *)&ScriptParams[2] = TheCamera.Cams[TheCamera.ActiveCam].Source.z;
        StoreParameters(3);
        return 0;
    case 1678:
        temp_float = TheCamera.Cams[TheCamera.ActiveCam].Source.x + TheCamera.Cams[TheCamera.ActiveCam].Front.x;
        *(float *)&ScriptParams[0] = temp_float;
        temp_float = TheCamera.Cams[TheCamera.ActiveCam].Source.y + TheCamera.Cams[TheCamera.ActiveCam].Front.y;
        *(float *)&ScriptParams[1] = temp_float;
        temp_float = TheCamera.Cams[TheCamera.ActiveCam].Source.z + TheCamera.Cams[TheCamera.ActiveCam].Front.z;
        *(float *)&ScriptParams[2] = temp_float;
        StoreParameters(3);
        return 0;
    case 1679:
        return 0;
    case 1687:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            const ePanels iPanel = (ePanels)ScriptParams[1];
            const bool bState = (ScriptParams[2] != 0);

            int32 iPanelIndex = CDamageManager::GetCarNodeIndexFromPanel(iPanel);
            ((CAutomobile *)pVehicle)->PopPanel(iPanelIndex, iPanel, bState);
        }
        return 0;
    case 1688:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            const ePanels iPanel = (ePanels)ScriptParams[1];

            int32 iPanelIndex = CDamageManager::GetCarNodeIndexFromPanel(iPanel);
            ((CAutomobile *)pVehicle)->FixPanel(iPanelIndex, iPanel);
        }
        return 0;
    case 1689:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        {
            const eWheels iWheel = (eWheels)ScriptParams[1];

            ((CAutomobile *)pVehicle)->FixTyre(iWheel);
        }
        return 0;
    case 1690:
        CollectParameters(8);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pSecondObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        TempCoors.x = *(float *)&ScriptParams[2];
        TempCoors.y = *(float *)&ScriptParams[3];
        TempCoors.z = *(float *)&ScriptParams[4];
        TempVec.x = *(float *)&ScriptParams[5] * PI / 180.0f;
        TempVec.y = *(float *)&ScriptParams[6] * PI / 180.0f;
        TempVec.z = *(float *)&ScriptParams[7] * PI / 180.0f;
        pObj->AttachEntityToEntity(pSecondObj, TempCoors, TempVec);
        return 0;
    case 1691:
        CollectParameters(8);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[1]);
        TempCoors.x = *(float *)&ScriptParams[2];
        TempCoors.y = *(float *)&ScriptParams[3];
        TempCoors.z = *(float *)&ScriptParams[4];
        TempVec.x = *(float *)&ScriptParams[5] * PI / 180.0f;
        TempVec.y = *(float *)&ScriptParams[6] * PI / 180.0f;
        TempVec.z = *(float *)&ScriptParams[7] * PI / 180.0f;
        pObj->AttachEntityToEntity(pPed, TempCoors, TempVec);
        return 0;
    case 1692:
    case 1693:
    case 1694:
    case 1695:
    case 1696:
    case 1697:
        return 0;
    case 1698:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        NewCoors = pVehicle->m_vecMoveSpeed;
        NewCoors *= 50.0f;

        *(float *)&ScriptParams[0] = NewCoors.x;
        *(float *)&ScriptParams[1] = NewCoors.y;
        *(float *)&ScriptParams[2] = NewCoors.z;
        StoreParameters(3);
        return 0;
    case 1699:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        *(float *)&ScriptParams[0] = pVehicle->GetMass();
        StoreParameters(1);
        return 0;
        // [CASES 1651-1699 END]
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands1700To1799(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;

    CPed *pPed, *pSecondPed;
    CVehicle *pVehicle;

    CVehicleModelInfo *pVehicleModelInfo;
    CAtomicModelInfo *pUpgradeInfo;
    uint32 UpgradeID;
    Int32 otherModelId;

    CPlayerInfo *pPlayer;

    CPedGroup *pPedGroup;

    CVector TempCoors;
    CVector TempVec;
    CVector NewCoors;
    CVector CharPos, Diff;

    float temp_float;

    Int32 SearchLightIndex, ActualIndex, CheckpointIndex;
    float SourceX, SourceY, SourceZ;
    float PointAtX, PointAtY, PointAtZ;
    float Radius, SourceRadius, RadiusSqr, fSize;

    Int32 BlipIndex;

    Char TextString16[18];

    float NewX, NewY, NewZ;

    float NewHeading;
    Int32 PedPoolIndex;

    Int32 *pGlobalVar;
    Int32 *pLocalVar;

    float MinX, MinY;
    float MaxX, MaxY;

    Int32 ModelIndex, ArrayIndex;

    float HeadingLimit, VerticalLimit;
    CTask *pTask;

    CTrain *pTrainEngine, *pTrainCaboose;

    CNodeAddress ResultNode;
    CRect TempRect;

    Int32 TempID;

    switch (CurrCommand)
    {
    // [CASES 1700-1750 BEGIN]
    case 1700:
        return 0;
    case 1701:
    {
        CollectParameters(2);

        const int iPedID = ScriptParams[0];
        const int iDownTime = ScriptParams[1];

        pTask = new CTaskComplexDiveFromAttachedEntityAndGetUp(iDownTime);

        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1702:
        return 0;
    case 1703:
        CollectParameters(9);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);

        NewX = *(float *)&ScriptParams[2];
        NewY = *(float *)&ScriptParams[3];
        NewZ = *(float *)&ScriptParams[4];

        HeadingLimit = *(float *)&ScriptParams[6] * PI / 180.0f;
        VerticalLimit = *(float *)&ScriptParams[7] * PI / 180.0f;

        pPed->AttachPedToBike(pVehicle, CVector(NewX, NewY, NewZ), (UInt16)ScriptParams[5], HeadingLimit, VerticalLimit,
                              (eWeaponType)ScriptParams[8]);
        return 0;
    case 1704:
    {
        CollectParameters(5);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        const int iMaxSeekTime = ScriptParams[2];
        const float fSeekRadius = *(float *)&ScriptParams[3];
        const float fSeekAngle = *(float *)&ScriptParams[4] * PI / 180.0f;

        CPed *pOtherPed = CPools::GetPedPool().GetAt(iOtherPedID);

        if (iMaxSeekTime < 0)
        {
            pTask = new TTaskComplexSeekEntityRadiusAngleOffset(pOtherPed, 50000, 1000, 1.0f, 2.0f, 2.0f, true, true);
        }
        else
        {
            pTask = new TTaskComplexSeekEntityRadiusAngleOffset(pOtherPed, iMaxSeekTime, 1000, 1.0f, 2.0f, 2.0f, true,
                                                                true);
        }

        CEntitySeekPosCalculatorRadiusAngleOffset seekPosCalculator(fSeekRadius, fSeekAngle);
        ((TTaskComplexSeekEntityRadiusAngleOffset *)pTask)->SetEntitySeekPosCalculator(seekPosCalculator);

        ((TTaskComplexSeekEntityRadiusAngleOffset *)pTask)->SetMoveState(CPedIntelligence::ms_iDesiredMoveState);
        CPedIntelligence::ms_iDesiredMoveState = PEDMOVE_RUN;

        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1705:
    {
        CollectParameters(5);
        const int iPedID = ScriptParams[0];
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        int iLookTime = ScriptParams[4];

        if (iLookTime == -1)
            iLookTime = 20000;
        else if (iLookTime == -2)
            iLookTime = 999999;

        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);

            RwV3d offset = {NewX, NewY, NewZ};
            g_ikChainMan.LookAt("COMMAND_TASK_LOOK_AT_COORD", pPed, NULL, iLookTime, -1, &offset, false, 0.25f, 500, 6,
                                true);
        }
        else
        {
            RwV3d offset = {NewX, NewY, NewZ};
            pTask = new CTaskSimpleTriggerLookAt(NULL, iLookTime, -1, offset, true, 0.25f, 1000, 3);
            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTask);
        }
        return 0;
    }
    case 1706:
        CollectParameters(1);

        UpdateCompareFlag(FALSE);
        return 0;
    case 1707:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        pPed = CPools::GetPedPool().GetAt(iPedID);

        if (ScriptParams[1])
        {
            pPed->RemoveWeaponForScriptedCutscene();
        }
        else
        {
            pPed->ReplaceWeaponForScriptedCutscene();
            if (pPed->m_nPedFlags.bInVehicle)
            {
                pPed->RemoveWeaponWhenEnteringVehicle(0);
            }
        }
        return 0;
    }
    case 1708:
    {
        CollectParameters(1);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        if (pPed->m_nPedFlags.bInVehicle)
        {
            pVehicle = pPed->m_pMyVehicle;
        }
        else
        {
            pVehicle = NULL;
        }

        float CharSpeed;

        CharSpeed = (pVehicle ? (CPhysical *)pVehicle : (CPhysical *)pPed)->m_vecMoveSpeed.Magnitude();

        CharSpeed *= 50.0f;

        *(float *)&ScriptParams[0] = CharSpeed;
        StoreParameters(1);
        return 0;
    }
    case 1709:
    {
        CollectParameters(2);

        const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 8);

        if ((iGroupID >= 0) && (iGroupID < 8))
        {
            int iDecisionMakerIndex;
            if (ScriptParams[1] != -1)
            {
                iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[1], 7);
            }
            else
            {
                iDecisionMakerIndex = -1;
            }
            CPedGroups::ms_groups[iGroupID].GetGroupIntelligence()->SetGroupDecisionMakerType(iDecisionMakerIndex);
        }
        return 0;
    }
    case 1710:
    {
        CollectParameters(1);
        const int index = ScriptParams[0];
        char dmName[256];
        CDecisionMakerTypesFileLoader::GetGrpDMName(index, dmName);

        TempID = CollectNextParameterWithoutIncreasingPC();
        ActualIndex = CTheScripts::GetActualScriptThingIndex(TempID, 7);

        const int dm = CDecisionMakerTypesFileLoader::LoadDecisionMaker(dmName, 1, IsThisAMissionScript, -1);

        ScriptParams[0] = CTheScripts::GetNewUniqueScriptThingIndex(dm, 7);

        StoreParameters(1);

        if (IsThisAMissionScript)
        {
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 9);
        }
        return 0;
    }
    case 1711:
        CollectParameters(2);

        pPed = CWorld::Players[ScriptParams[0]].pPed;

        if (ScriptParams[1])
        {
            ((CPlayerPed *)pPed)->SetDisablePlayerSprint(true);
        }
        else
        {
            ((CPlayerPed *)pPed)->SetDisablePlayerSprint(false);
        }
        return 0;
    case 1712:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iSitTime = ScriptParams[1];

        if (iSitTime == -1)
        {
            pTask = new CTaskComplexSitDownThenIdleThenStandUp(CTaskComplexSitDownThenIdleThenStandUp::ms_iDuration,
                                                               false, false);
        }
        else
        {
            pTask = new CTaskComplexSitDownThenIdleThenStandUp(iSitTime, false, false);
        }

        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1713:
        CollectParameters(8);

        SearchLightIndex = CollectNextParameterWithoutIncreasingPC();

        ActualIndex = CTheScripts::GetActualScriptThingIndex(SearchLightIndex, 2);

        SourceX = *(float *)&ScriptParams[0];
        SourceY = *(float *)&ScriptParams[1];
        SourceZ = *(float *)&ScriptParams[2];

        PointAtX = *(float *)&ScriptParams[3];
        PointAtY = *(float *)&ScriptParams[4];
        PointAtZ = *(float *)&ScriptParams[5];

        Radius = *(float *)&ScriptParams[6];
        SourceRadius = *(float *)&ScriptParams[7];

        ScriptParams[0] = CTheScripts::AddScriptSearchLight(SourceX, SourceY, SourceZ, NULL, PointAtX, PointAtY,
                                                            PointAtZ, Radius, SourceRadius);
        if (IsThisAMissionScript)
        {
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 11);
        }
        StoreParameters(1);
        return 0;
    case 1714:
        CollectParameters(1);

        ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 2);

        if (ActualIndex >= 0)
        {
            CTheScripts::RemoveScriptSearchLight(ScriptParams[0]);

            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], 11);
            }
        }
        return 0;
    case 1715:
        CollectParameters(1);

        ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 2);

        if (ActualIndex >= 0)
        {
            LatestCmpFlagResult = TRUE;
        }
        else
        {
            LatestCmpFlagResult = FALSE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1716:
        CollectParameters(8);

        CTheScripts::MoveSearchLightBetweenTwoPoints(ScriptParams[0], *(float *)&ScriptParams[1],
                                                     *(float *)&ScriptParams[2], *(float *)&ScriptParams[3],
                                                     *(float *)&ScriptParams[4], *(float *)&ScriptParams[5],
                                                     *(float *)&ScriptParams[6], *(float *)&ScriptParams[7]);
        return 0;
    case 1717:
        CollectParameters(5);

        CTheScripts::MoveSearchLightToPointAndStop(ScriptParams[0], *(float *)&ScriptParams[1],
                                                   *(float *)&ScriptParams[2], *(float *)&ScriptParams[3],
                                                   *(float *)&ScriptParams[4]);
        return 0;
    case 1718:
        CollectParameters(3);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[1]);

        CTheScripts::MoveSearchLightToEntity(ScriptParams[0], pPed, *(float *)&ScriptParams[2]);
        return 0;
    case 1719:
        CollectParameters(2);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[1]);

        if (CTheScripts::IsEntityWithinSearchLight(ScriptParams[0], pPed))
        {
            LatestCmpFlagResult = TRUE;
        }
        else
        {
            LatestCmpFlagResult = FALSE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1721:
        UpdateCompareFlag(CCutsceneMgr::IsCutsceneLoaded());
        return 0;
    case 1722:
        CollectParameters(4);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        pTask = new CTaskComplexTurnToFaceEntityOrCoord(CVector(NewX, NewY, NewZ),
                                                        CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac,
                                                        CTaskSimpleAchieveHeading::ms_fHeadingTolerance);

        GivePedScriptedTask(ScriptParams[0], pTask, CurrCommand);
        return 0;
    case 1723:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];

        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);

        const float fCruiseSpeed = *(float *)&ScriptParams[2];

        pTask = new CTaskComplexDrivePointRoute(pVehicle, CTaskComplexFollowPointRoute::ms_pointRoute, fCruiseSpeed, 2,
                                                -1, -1.0f, 0);

        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1724:
    {
        CollectParameters(7);

        TempCoors.x = *(float *)&ScriptParams[0];
        TempCoors.y = *(float *)&ScriptParams[1];
        TempCoors.z = *(float *)&ScriptParams[2];

        NewCoors.x = *(float *)&ScriptParams[3];
        NewCoors.y = *(float *)&ScriptParams[4];
        NewCoors.z = *(float *)&ScriptParams[5];

        int iDamage = ScriptParams[6];

        FireOneInstantHitRound(&TempCoors, &NewCoors, iDamage);
        return 0;
    }
    case 1725:
        CollectParameters(11);

        TempCoors.x = *(float *)&ScriptParams[0];
        TempCoors.y = *(float *)&ScriptParams[1];
        TempCoors.z = *(float *)&ScriptParams[2];

        NewCoors.x = *(float *)&ScriptParams[3];
        NewCoors.y = *(float *)&ScriptParams[4];
        NewCoors.z = *(float *)&ScriptParams[5];

        UpdateCompareFlag(CWorld::GetIsLineOfSightClear(TempCoors, NewCoors, ScriptParams[6], ScriptParams[7],
                                                        ScriptParams[8], ScriptParams[9], ScriptParams[10], false,
                                                        false));
        return 0;
    case 1726:
        CollectParameters(1);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        temp_float = ((CAutomobile *)pVehicle)->GetCarRoll();

        *(float *)&ScriptParams[0] = temp_float;
        StoreParameters(1);
        return 0;
    case 1727:
        CollectParameters(3);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);

        CTheScripts::MoveSearchLightToEntity(ScriptParams[0], pVehicle, *(float *)&ScriptParams[2]);
        return 0;
    case 1728:
        CollectParameters(2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);

        if (CTheScripts::IsEntityWithinSearchLight(ScriptParams[0], pVehicle))
        {
            LatestCmpFlagResult = TRUE;
        }
        else
        {
            LatestCmpFlagResult = FALSE;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1729:
        CollectParameters(9);

        SearchLightIndex = CollectNextParameterWithoutIncreasingPC();

        ActualIndex = CTheScripts::GetActualScriptThingIndex(SearchLightIndex, 2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        SourceX = *(float *)&ScriptParams[1];
        SourceY = *(float *)&ScriptParams[2];
        SourceZ = *(float *)&ScriptParams[3];

        PointAtX = *(float *)&ScriptParams[4];
        PointAtY = *(float *)&ScriptParams[5];
        PointAtZ = *(float *)&ScriptParams[6];

        Radius = *(float *)&ScriptParams[7];
        SourceRadius = *(float *)&ScriptParams[8];

        ScriptParams[0] = CTheScripts::AddScriptSearchLight(SourceX, SourceY, SourceZ, pVehicle, PointAtX, PointAtY,
                                                            PointAtZ, Radius, SourceRadius);
        if (IsThisAMissionScript)
        {
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 11);
        }
        StoreParameters(1);
        return 0;
    case 1730:
    {
        CollectParameters(11);

        const int iPedID = ScriptParams[0];
        const float TargetRadius = *(float *)&ScriptParams[5];
        const float SlowDistance = *(float *)&ScriptParams[6];
        const int iOtherPedID = ScriptParams[7];
        pSecondPed = CPools::GetPedPool().GetAt(iOtherPedID);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        float TargetX = *(float *)&ScriptParams[8];
        float TargetY = *(float *)&ScriptParams[9];
        float TargetZ = *(float *)&ScriptParams[10];

        pTask = new CTaskComplexGoToPointAiming(ScriptParams[4], CVector(NewX, NewY, NewZ), pSecondPed,
                                                CVector(TargetX, TargetY, TargetZ), TargetRadius, SlowDistance);

        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1731:
        CollectParameters(4);

        TempCoors = CVector(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);

        temp_float = *(float *)&ScriptParams[3];

        ScriptParams[0] = gFireManager.GetNumFiresInRange(&TempCoors, temp_float);
        StoreParameters(1);
        return 0;
    case 1732:
    {
        CollectParameters(1);
        int32 ActualSearchlightIndex;

        ActualSearchlightIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 2);

        TempID = CollectNextParameterWithoutIncreasingPC();

        BlipIndex = CRadar::GetActualBlipArrayIndex(TempID);

        BlipIndex = CRadar::SetEntityBlip(BLIPTYPE_SEARCHLIGHT, ScriptParams[0], 0, BLIPDISPLAY_BOTH, ScriptName);

        CRadar::ChangeBlipScale(BlipIndex, 3);

        ScriptParams[0] = BlipIndex;
        StoreParameters(1);
        return 0;
    }
    case 1733:
        CollectParameters(1);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        CVehicleRecording::SkipToEndAndStopPlaybackRecordedCar(pVehicle);
        return 0;
    case 1734:
        return 0;
    case 1735:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];

        pVehicle = NULL;
        if (iVehicleID != -1)
        {
            pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
        }

        const int iAction = ScriptParams[2];
        const int iTime = ScriptParams[3];

        pTask = new CTaskSimpleCarSetTempAction(pVehicle, iAction, iTime);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 1736:
        CollectParameters(1);

        gbLARiots = ScriptParams[0];
        return 0;
    case 1737:
        CollectParameters(1);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        pPedGroup = CPedGroups::GetPedsGroup(pPed);
        if (pPedGroup)
        {
            if (pPedGroup->GetGroupMembership()->IsLeader(pPed))
            {
            }
            else
            {
                pPedGroup->GetGroupMembership()->RemoveMember(pPed);
                pPedGroup->Process();
            }
        }
        return 0;
    case 1738:
    {
        CObject *pSearchLightBaseObj, *pSearchLightHousingObj, *pSearchLightBulbObj;

        CollectParameters(7);

        pSearchLightBaseObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);

        pSearchLightHousingObj = CPools::GetObjectPool().GetAt(ScriptParams[2]);

        pSearchLightBulbObj = CPools::GetObjectPool().GetAt(ScriptParams[3]);

        NewX = *(float *)&ScriptParams[4];
        NewY = *(float *)&ScriptParams[5];
        NewZ = *(float *)&ScriptParams[6];

        CTheScripts::AttachSearchlightToSearchlightObject(ScriptParams[0], pSearchLightBaseObj, pSearchLightHousingObj,
                                                          pSearchLightBulbObj, NewX, NewY, NewZ);
        return 0;
    }
    case 1739:
        return 0;
    case 1742:
        return 0;
    case 1743:
        CollectParameters(1);
        return 0;
    case 1744:
        CollectParameters(1);

        CCarCtrl::bAllowEmergencyServicesToBeCreated = ScriptParams[0];
        return 0;
    case 1745:
        pGlobalVar = GetPointerToScriptVariable(2);
        ReadTextLabelFromScript(TextString16, 16);
        strncpy((char *)pGlobalVar, TextString16, 16);
        return 0;
    case 1746:
        pLocalVar = GetPointerToScriptVariable(1);
        ReadTextLabelFromScript(TextString16, 16);
        strncpy((char *)pLocalVar, TextString16, 16);
        return 0;
    case 1749:
        CollectParameters(8);

        CheckpointIndex = CollectNextParameterWithoutIncreasingPC();

        ActualIndex = CTheScripts::GetActualScriptThingIndex(CheckpointIndex, 3);

        SourceX = *(float *)&ScriptParams[1];
        SourceY = *(float *)&ScriptParams[2];
        SourceZ = *(float *)&ScriptParams[3];

        PointAtX = *(float *)&ScriptParams[4];
        PointAtY = *(float *)&ScriptParams[5];
        PointAtZ = *(float *)&ScriptParams[6];

        fSize = *(float *)&ScriptParams[7];

        ScriptParams[0] = CTheScripts::AddScriptCheckpoint(SourceX, SourceY, SourceZ, PointAtX, PointAtY, PointAtZ,
                                                           fSize, ScriptParams[0]);
        if (IsThisAMissionScript)
        {
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 12);
        }
        StoreParameters(1);
        return 0;
    case 1750:
        CollectParameters(1);

        ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 3);

        if (ActualIndex >= 0)
        {
            CTheScripts::RemoveScriptCheckpoint(ScriptParams[0]);

            if (IsThisAMissionScript)
            {
                CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], 12);
            }
        }
        return 0;
    // [CASES 1700-1750 END]
    // [CASES 1751-1799 BEGIN]
    case 1751:
        CollectParameters(1);

        if (ScriptParams[0])
        {
            CTrain::DisableRandomTrains(false);
        }
        else
        {
            CTrain::DisableRandomTrains(true);
        }
        return 0;
    case 1752:
        CollectParameters(5);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        CTrain::CreateMissionTrain(CVector(NewX, NewY, NewZ), ScriptParams[4], ScriptParams[0], &pTrainEngine, NULL, -1,
                                   -1, true);

        ScriptParams[0] = CPools::GetVehiclePool().GetIndex(pTrainEngine);
        StoreParameters(1);
        return 0;
    case 1753:
        CTrain::RemoveMissionTrains();
        return 0;
    case 1754:
        CTrain::ReleaseMissionTrains();
        return 0;
    case 1755:
        CTrain::RemoveAllTrains();
        return 0;
    case 1756:
        CollectParameters(2);

        pTrainEngine = (CTrain *)CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        temp_float = *(float *)&ScriptParams[1];

        CTrain::SetTrainSpeed(pTrainEngine, temp_float);
        return 0;
    case 1757:
        CollectParameters(2);

        pTrainEngine = (CTrain *)CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        temp_float = *(float *)&ScriptParams[1];

        CTrain::SetTrainCruiseSpeed(pTrainEngine, temp_float);
        return 0;
    case 1758:
        CollectParameters(1);

        pTrainEngine = (CTrain *)CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        pTrainCaboose = CTrain::FindCaboose(pTrainEngine);

        ScriptParams[0] = CPools::GetVehiclePool().GetIndex(pTrainCaboose);
        StoreParameters(1);
        return 0;
    case 1759:
        CollectParameters(1);

        CPlayerPed::RemovePlayerPed(ScriptParams[0]);
        return 0;
    case 1760:
        CollectParameters(1);

        TheCamera.StartCooperativeCamMode();
        return 0;
    case 1761:
        CollectParameters(6);
        {
            const int iPedID = ScriptParams[0];
            const int iVehicleID = ScriptParams[1];

            pVehicle = NULL;
            if (iVehicleID >= 0)
            {
                pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
            }

            const int iTargetVehicleID = ScriptParams[2];

            CVehicle *pTargetVehicle = NULL;
            if (iTargetVehicleID >= 0)
            {
                pTargetVehicle = CPools::GetVehiclePool().GetAt(iTargetVehicleID);
            }

            const int iMission = ScriptParams[3];
            const float fCruiseSpeed = *(float *)&ScriptParams[4];
            const int iDrivingStyle = ScriptParams[5];
            pTask = new CTaskComplexCarDriveMission(pVehicle, pTargetVehicle, iMission, iDrivingStyle, fCruiseSpeed);
            GivePedScriptedTask(iPedID, pTask, 1761);
        }
        return 0;
    case 1762:
        CollectParameters(4);
        {
            const int iPedID = ScriptParams[0];
            const int iObjectID = ScriptParams[1];

            CObject *pTargetObject = CPools::GetObjectPool().GetAt(iObjectID);

            const int iMaxSeekTime = ScriptParams[2];
            const float fSeekRadius = *(float *)&ScriptParams[3];
            pTask = new CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>(pTargetObject, iMaxSeekTime, 1000,
                                                                                 fSeekRadius, 2.0f, 2.0f, true, true);
            GivePedScriptedTask(iPedID, pTask, 1762);
        }
        return 0;
    case 1763:
        CollectParameters(2);
        {
            const int iPedID = ScriptParams[0];
            const Bool bRight = ScriptParams[1];
            if (bRight)
                pTask = new CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_WEAPON_CROUCH_RIGHT, 4.0f, false);
            else
                pTask = new CTaskSimpleRunAnim(ANIM_STD_PED, ANIM_STD_WEAPON_CROUCH_LEFT, 4.0f, false);
            GivePedScriptedTask(iPedID, pTask, 1763);
        }
        return 0;
    case 1764:
        CollectParameters(2);
        {
            const int iPedID = ScriptParams[0];
            const int iTargetPedID = ScriptParams[1];

            CPed *pTargetPed = CPools::GetPedPool().GetAt(iTargetPedID);

            pTask = new CTaskComplexArrestPed(pTargetPed);
            GivePedScriptedTask(iPedID, pTask, 1764);
        }
        return 0;
    case 1765:
        CollectParameters(2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicleModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex());

        ScriptParams[0] = pVehicleModelInfo->GetVehicleUpgrade(ScriptParams[1]);
        StoreParameters(1);
        return 0;
    case 1766:
        CollectParameters(1);

        ModelIndex = ScriptParams[0];

        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;

            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }

        pUpgradeInfo = (CAtomicModelInfo *)CModelInfo::GetModelInfo(ModelIndex);
        UpgradeID = pUpgradeInfo->GetUpgradeId();
        if (pUpgradeInfo->GetIsReplacementUpgrade())
        {
            switch (UpgradeID)
            {
            case CAR_CHASSIS:
                ScriptParams[0] = 11;
                break;
            case CAR_WHEEL_RF:
                ScriptParams[0] = 12;
                break;
            case CAR_EXHAUST:
                ScriptParams[0] = 13;
                break;
            case CAR_BUMPFRONT:
                ScriptParams[0] = 14;
                break;
            case CAR_BUMPREAR:
                ScriptParams[0] = 15;
                break;
            case CAR_MISC_A:
            case CAR_MISC_B:
            case CAR_MISC_C:
                ScriptParams[0] = 16;
                break;
            default:
                break;
            }
        }
        else
        {
            switch (UpgradeID)
            {
            case VEH_UPGRADE_BONNET:
                ScriptParams[0] = 0;
                break;
            case VEH_UPGRADE_BONNET_LEFT:
            case VEH_UPGRADE_BONNET_RIGHT:
                ScriptParams[0] = 1;
                break;
            case VEH_UPGRADE_SPOILER:
                ScriptParams[0] = 2;
                break;
            case VEH_UPGRADE_WING_LEFT:
            case VEH_UPGRADE_WING_RIGHT:
                ScriptParams[0] = 3;
                break;
            case VEH_UPGRADE_FRONTBULLBAR:
                ScriptParams[0] = 4;
                break;
            case VEH_UPGRADE_BACKBULLBAR:
                ScriptParams[0] = 5;
                break;
            case VEH_UPGRADE_FRONTLIGHTS:
                ScriptParams[0] = 6;
                break;
            case VEH_UPGRADE_ROOF:
                ScriptParams[0] = 7;
                break;
            case VEH_UPGRADE_NITRO:
                ScriptParams[0] = 8;
                break;
            case VEH_UPGRADE_HYDRAULICS:
                ScriptParams[0] = 9;
                break;
            case VEH_UPGRADE_STEREO:
                ScriptParams[0] = 10;
                break;
            default:
                break;
            }
        }
        StoreParameters(1);
        return 0;
    case 1767:
        CollectParameters(2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        ModelIndex = ScriptParams[1];

        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;

            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }

        ScriptParams[0] = pVehicle->AddVehicleUpgrade(ModelIndex);
        StoreParameters(1);
        return 0;
    case 1768:
        CollectParameters(2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        ModelIndex = ScriptParams[1];

        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;

            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }

        pVehicle->RemoveVehicleUpgrade(ModelIndex);
        return 0;
    case 1769:
        CollectParameters(1);

        ModelIndex = ScriptParams[0];

        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;

            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }

        CStreaming::RequestVehicleUpgrade(ModelIndex, STREAMING_MISSION_REQUIRED | STREAMING_KEEP_IN_MEMORY);
        return 0;
    case 1770:
        CollectParameters(1);

        ModelIndex = ScriptParams[0];

        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;

            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }

        UpdateCompareFlag(CStreaming::HasVehicleUpgradeLoaded(ModelIndex));
        return 0;
    case 1771:
        CollectParameters(1);

        ModelIndex = ScriptParams[0];

        if (ModelIndex < 0)
        {
            ArrayIndex = -ModelIndex;

            ModelIndex = CTheScripts::UsedObjectArray[ArrayIndex].Index;
        }

        CStreaming::SetMissionDoesntRequireModel(ModelIndex);

        otherModelId = CVehicleModelInfo::ms_linkedUpgrades.FindOtherUpgrade(ModelIndex);

        if (otherModelId != -1)
        {
            CStreaming::SetMissionDoesntRequireModel(otherModelId);
        }
        return 0;
    case 1772:
        CollectParameters(1);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicleModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex());

        ScriptParams[0] = pVehicleModelInfo->GetNumRemaps();
        StoreParameters(1);
        return 0;
    case 1773:
        CollectParameters(2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        // unused here, but reading the model info dereferences pVehicle, which drops GetAt's null check as in the
        // original (lines 7187-7193 have no code; unconfirmed: probably a check compiled out)
        pVehicleModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex());

        pVehicle->SetRemap(ScriptParams[1]);
        return 0;
    case 1774:
        CollectParameters(2);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        {
            const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[1], 8);

            LatestCmpFlagResult = FALSE;
            if (iGroupID >= 0 && iGroupID < 8)
            {
                if (CPedGroups::ms_activeGroups[iGroupID] &&
                    CPedGroups::ms_groups[iGroupID].GetGroupMembership()->IsMember(pPed))
                    LatestCmpFlagResult = TRUE;
            }
            UpdateCompareFlag(LatestCmpFlagResult);
        }
        return 0;
    case 1775:
        CollectParameters(2);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        {
            const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[1], 8);

            LatestCmpFlagResult = FALSE;
            if (iGroupID >= 0 && iGroupID < 8)
            {
                LatestCmpFlagResult = CPedGroups::ms_groups[iGroupID].GetGroupMembership()->IsLeader(pPed);
            }
            UpdateCompareFlag(LatestCmpFlagResult);
        }
        return 0;
    case 1776:
        CollectParameters(2);
        {
            const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 8);

            if (iGroupID >= 0 && iGroupID < 8)
            {
                CPedGroups::ms_groups[iGroupID].m_membership.SetMaxSeparation(*(float *)&ScriptParams[1]);
            }
        }
        return 0;
    case 1777:
        CollectParameters(1);

        CGameLogic::bLimitPlayerDistance = true;
        CGameLogic::MaxPlayerDistance = *(float *)&ScriptParams[0];
        return 0;
    case 1778:
        CGameLogic::bLimitPlayerDistance = false;
        return 0;
    case 1779:
        CollectParameters(1);

        if (ScriptParams[0])
            CGameLogic::bPlayersCannotTargetEachother = false;
        else
            CGameLogic::bPlayersCannotTargetEachother = true;
        return 0;
    case 1780:
        return 0;
    case 1781:
        CollectParameters(1);

        ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 5);

        if (ActualIndex >= 0 && ActualIndex < 60)
        {
            TempCoors = gFireManager.GetScriptFireCoords(ActualIndex);

            *(float *)&ScriptParams[0] = TempCoors.x;
            *(float *)&ScriptParams[1] = TempCoors.y;
            *(float *)&ScriptParams[2] = TempCoors.z;
        }
        else
        {
            ScriptParams[0] = 0;
            ScriptParams[1] = 0;
            ScriptParams[2] = 0;
        }

        StoreParameters(3);
        return 0;
    case 1782:
    case 1783:
        return 0;
    case 1784:
        CollectParameters(4);

        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];

        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }

        ResultNode = ThePaths.FindNthNodeClosestToCoors(CVector(NewX, NewY, NewZ), 0, 999999.9f, false, true,
                                                        ScriptParams[3] - 1, false, false, NULL);
        {
            bool bSuccess;
            CVector Temp = ThePaths.FindNodeCoorsForScript(ResultNode, &bSuccess);
            if (bSuccess)
            {
                *(float *)&ScriptParams[0] = Temp.x;
                *(float *)&ScriptParams[1] = Temp.y;
                *(float *)&ScriptParams[2] = Temp.z;

                NewHeading = ThePaths.FindNodeOrientationForCarPlacement(ResultNode);
                LatestCmpFlagResult = TRUE;
            }
            else
            {
                *(float *)&ScriptParams[0] = 0.0f;
                *(float *)&ScriptParams[1] = 0.0f;
                *(float *)&ScriptParams[2] = 0.0f;
                NewHeading = 0.0f;
                LatestCmpFlagResult = FALSE;
            }
        }

        // the original stores the heading from a core register in both paths: an integer copy
        ScriptParams[3] = *(Int32 *)&NewHeading;
        StoreParameters(4);

        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1785:
        return 0;
    case 1786:
        CollectParameters(1);

        CGameLogic::bPlayersCanBeInSeparateCars = ScriptParams[0];
        return 0;
    case 1787:
        return 0;
    case 1788:
        CollectParameters(1);

        if (CTheScripts::StuckCars.IsCarInStuckCarArray(ScriptParams[0]))
            LatestCmpFlagResult = TRUE;
        else
            LatestCmpFlagResult = FALSE;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1789:
        CollectParameters(2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        temp_float = *(float *)&ScriptParams[1];
        CVehicleRecording::SetPlaybackSpeed(pVehicle, temp_float);
        return 0;
    case 1790:
        return 0;
    case 1791:
        CollectParameters(2);

        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);

        LatestCmpFlagResult = FALSE;

        CharPos = pPed->GetPosition();

        RadiusSqr = *(float *)&ScriptParams[1];
        RadiusSqr = RadiusSqr * RadiusSqr;

        PedPoolIndex = CPools::GetPedPool().GetSize();
        while (PedPoolIndex--)
        {
            pSecondPed = CPools::GetPedPool().GetSlot(PedPoolIndex);
            if (pSecondPed && pSecondPed != pPed)
            {
                TempCoors = pSecondPed->GetPosition();
                Diff = TempCoors - CharPos;

                if (Diff.MagnitudeSqr() < RadiusSqr)
                {
                    LatestCmpFlagResult = TRUE;
                    break;
                }
            }
        }

        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1792:
        return 0;
    case 1793:
        EndOfScriptedCutscenePC = 0;
        return 0;
    case 1794:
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

        TempRect.left = MinX;
        TempRect.top = MaxY;
        TempRect.right = MaxX;
        TempRect.bottom = MinY;

        ScriptParams[0] = CTagManager::GetPercentageTaggedInArea(TempRect);
        StoreParameters(1);
        return 0;
    case 1795:
        CollectParameters(5);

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

        TempRect.left = MinX;
        TempRect.top = MaxY;
        TempRect.right = MaxX;
        TempRect.bottom = MinY;

        if (ScriptParams[4])
        {
            CTagManager::SetAlphaInArea(TempRect, 255);
        }
        else
        {
            CTagManager::SetAlphaInArea(TempRect, 0);
        }
        return 0;
    case 1796:
        CollectParameters(4);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];

        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);

        NewZ += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();

        if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, CVector(NewX, NewY, NewZ), false, false))
            pVehicle->AutoPilot.SetMission(9);
        else
            pVehicle->AutoPilot.SetMission(33);
        pVehicle->SetStatus(STATUS_PHYSICS);
        pVehicle->SetEngineOn(true);
        pVehicle->AutoPilot.CruiseSpeed = MAX(pVehicle->AutoPilot.CruiseSpeed, 1);
        pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
        return 0;
    case 1797:
        CollectParameters(2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        CVehicleRecording::StartPlaybackRecordedCar(pVehicle, ScriptParams[1], true, false);
        return 0;
    case 1798:
        CollectParameters(2);

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);

        temp_float = *(float *)&ScriptParams[1];

        CVehicleRecording::SkipForwardInRecording(pVehicle, temp_float);
        return 0;
    case 1799:
        CollectParameters(1);

        EndOfScriptedCutscenePC = ScriptParams[0];
        return 0;
        // [CASES 1751-1799 END]
    }
    return -1;
}
