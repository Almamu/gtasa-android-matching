// Work in progress (#96): every function and case is drafted, and all 39 function symbols of the compiled draft
// match (ProcessCommands1900To1999's case 1958 through a FAKEMATCH, #970). It can't move to src/ yet: built from
// src/, the object emits other inline functions than the original's (make differs, 4 symbols fewer):
// - the original emits CTaskComplexClimb's vtable and its inline virtuals (Serialize, deleting destructor,
//   GetTaskType, Clone: TaskJumpFall.h declares them out of line, so ours only references the vtable);
// - ours emits CDecisionMakerTypes's and CDecisionMaker's constructors (inline in PedIntelligence.h; the original
//   calls CDecisionMakerTypes::CDecisionMakerTypes() out of line) and CTask::StopTimer, CTaskSimple::GetSubTask and
//   CTaskSimple::IsSimpleTask (the original only references them);
// - the COMDAT CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>::ControlSubTask differs (same size; also
//   in TaskPolice.o): unconfirmed whether the linked copy then comes from script10 (nonmatching.csv could take it).
#include "script.h"
#include "conversations.h"
#include "remote.h"
#include "../Core/Fire.h"
#include "../Renderer/font.h"
#include "record.h"
#include "../Core/Pad.h"
#include "tag.h"
#include "../Core/ropes.h"
#include "../Task/TaskJumpFall.h"
#include "../Vehicles/WaterLevel.h"
#include "../Core/Game.h"
#include "../Buildings/IplStore.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Maths/Quaternion.h"
#include "../Task/TaskSeekEntity.h"
#include "../Text/messages.h"
#include "../Vehicles/train.h"
#include "../Weapons/WeaponInfo.h"
#include "shopping.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../FrontEnd/Radar.h"
#include "../Task/TaskFlee.h"
#include "../Task/TaskGoTo.h"
#include "Route.h"
#include "../Core/ModelIndices.h"
#include "../Core/zones.h"
#include "../Peds/PedType.h"
#include "../Renderer/2DEffect.h"
#include "cheat.h"
#include "../Core/PS2Keyboard.h"
#include "../Core/Timer.h"
#include "../Task/TaskCarAccessories.h"
#include "../Task/TaskCarUtils.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/DamageMgr.h"
#include "../Clothes/clothes.h"
#include "../Maths/Maths.h"
#include "../Objects/BreakObject.h"
#include "../Objects/ObjectData.h"
#include "../Renderer/glass.h"
#include "../Task/TaskAttack.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/Vehicle.h"
#include "../../OSWrapper/OS_BASE/OS/OSSystem.h"
#include "../Core/General.h"
#include "../Core/Pools.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Peds/copped.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/PedGroup.h"
#include "../Peds/population.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedTaskRecord.h"
#include "../Renderer/Streaming.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskSecondary.h"
#include "../skeleton/skeleton.h"
#include <string.h>
#include <strings.h>
#include "../Audio/AudioEngine.h"

// defined in the save game code (no header declares it)
extern "C" bool IsMissionLoad;
// defined in DamageMgr.cpp (no header declares it)
extern const float DAMAGE_THESHOLD;

void CorrectAspect(float &x, float &y, float &width, float &height)
{
    OS_ScreenGetWidth();
    OS_ScreenGetHeight();
    float widthAdjust = (4.0f / 3.0f) / ((float)OS_ScreenGetWidth() / (float)OS_ScreenGetHeight());
    width *= (RsGlobal.screenWidth / 640.0f) * widthAdjust;
    height *= RsGlobal.screenHeight / 448.0f;
    float f = (RsGlobal.screenWidth / 640.0f);
    x = widthAdjust * x * f + (float)(OS_ScreenGetWidth() - OS_ScreenGetHeight() * 4 / 3) * 0.5f;
    y *= RsGlobal.screenHeight / 448.0f;
}

void CRunningScript::ScriptTaskPickUpObject(Int32 CurrCommand)
{
    CObject *pObj;
    CPed *pPed;
    float NewX, NewY, NewZ;
    CVector TempVec;
    Char AnimName[24], AnimGroupName[16];
    CTask *pTask, *pTaskSecond;

    CollectParameters(7);

    const int iPedID = ScriptParams[0];
    pObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);
    NewX = *(float *)&ScriptParams[2];
    NewY = *(float *)&ScriptParams[3];
    NewZ = *(float *)&ScriptParams[4];
    TempVec = CVector(NewX, NewY, NewZ);
    const uint8 nBone = ScriptParams[5];
    const uint8 nOrientateFlags = ScriptParams[6];
    const AnimationId nAnimId = ANIM_STD_NUM;

    ReadTextLabelFromScript(AnimName, 24);
    ReadTextLabelFromScript(AnimGroupName, 16);

    bool bUseBlankId = false;
    if (strcmp(AnimName, "NULL") == 0)
        bUseBlankId = true;
    else if (strcmp(AnimGroupName, "NULL") == 0)
        bUseBlankId = true;

    Int32 flags;
    CollectParameters(1);
    if (ScriptParams[0])
        flags = 16;
    else
        flags = 24;

    if (bUseBlankId == true)
        pTask = new CTaskSimpleHoldEntity(pObj, &TempVec, nBone, nOrientateFlags, nAnimId, ANIM_STD_PED, false);
    else
        pTask = new CTaskSimpleHoldEntity(pObj, &TempVec, nBone, nOrientateFlags, AnimName, AnimGroupName, flags);

    if (iPedID != -1)
    {
        pPed = CPools::GetPedPool().GetAt(iPedID);
        if (CurrCommand == 1802)
            pPed->GetPedIntelligence()->AddTaskSecondaryPartialAnim(pTask);
        else
            pPed->GetPedIntelligence()->AddTaskSecondaryAttack(pTask);
        {
            const int iVacantSlot = CPedScriptedTaskRecord::GetVacantSlot();
            CPedScriptedTaskRecord::ms_scriptedTasks[iVacantSlot].Set(pPed, CurrCommand, pTask);
        }
    }
    else
    {
        if (CurrCommand == 1802)
        {
            pTaskSecond = new CTaskSimpleAffectSecondaryBehaviour(true, TASK_SECONDARY_PARTIAL_ANIM, pTask);
            CTaskSequences::ms_taskSequence[CTaskSequences::ms_iActiveSequence].AddTask(pTaskSecond);
        }
    }
}

void CTheScripts::ClearAllSuppressedCarModels()
{
    for (UInt8 loop = 0; loop < 40; loop++)
        SuppressedVehicleModels[loop] = -1;
}

void CTheScripts::AddToSuppressedCarModelArray(Int32 NewCarModel)
{
    UInt8 loop = 0;
    Bool8 bFound = false;
    if (HasCarModelBeenSuppressed(NewCarModel))
        return;

    while ((loop < 40) && (!bFound))
    {
        if (SuppressedVehicleModels[loop] == -1)
        {
            bFound = true;
        }
        else
        {
            loop++;
        }
    }

    // no check of bFound: a full array writes past its end
    SuppressedVehicleModels[loop] = NewCarModel;
}

void CTheScripts::RemoveFromSuppressedCarModelArray(Int32 CarModelToRemove)
{
    for (UInt8 loop = 0; loop < 40; loop++)
    {
        if (SuppressedVehicleModels[loop] == CarModelToRemove)
            SuppressedVehicleModels[loop] = -1;
    }
}

Bool8 CTheScripts::HasCarModelBeenSuppressed(Int32 CarModel)
{
    for (UInt8 loop = 0; loop < 40; loop++)
    {
        if (SuppressedVehicleModels[loop] == CarModel)
            return true;
    }
    return false;
}

void CTheScripts::ClearAllVehicleModelsBlockedByScript()
{
    for (UInt8 loop = 0; loop < 20; loop++)
        VehicleModelsBlockedByScript[loop] = -1;
}

void CTheScripts::AddToVehicleModelsBlockedByScript(Int32 NewVehicleModel)
{
    UInt8 loop = 0;
    Bool8 bFound = false;
    if (HasVehicleModelBeenBlockedByScript(NewVehicleModel))
        return;

    while ((loop < 20) && (!bFound))
    {
        if (VehicleModelsBlockedByScript[loop] == -1)
        {
            bFound = true;
        }
        else
        {
            loop++;
        }
    }

    // no check of bFound: a full array writes past its end
    VehicleModelsBlockedByScript[loop] = NewVehicleModel;
}

void CTheScripts::RemoveFromVehicleModelsBlockedByScript(Int32 VehicleModelToRemove)
{
    for (UInt8 loop = 0; loop < 20; loop++)
    {
        if (VehicleModelsBlockedByScript[loop] == VehicleModelToRemove)
            VehicleModelsBlockedByScript[loop] = -1;
    }
}

Bool8 CTheScripts::HasVehicleModelBeenBlockedByScript(Int32 VehicleModel)
{
    for (UInt8 loop = 0; loop < 20; loop++)
    {
        if (VehicleModelsBlockedByScript[loop] == VehicleModel)
            return true;
    }
    return false;
}

CScriptsForBrains::CScriptsForBrains()
{
    Init();
}

void CScriptsForBrains::Init()
{
    UInt8 loop;

    for (loop = 0; loop < 70; loop++)
    {
        ScriptBrainArray[loop].StreamedScriptIndex = -1;

        memset(ScriptBrainArray[loop].ScriptName, 0, 8);

        ScriptBrainArray[loop].TypeOfBrain = -1;
        ScriptBrainArray[loop].ObjectGroupingID = -1;
        ScriptBrainArray[loop].bBrainActive = true;
        ScriptBrainArray[loop].ObjectBrainActivationRange = 5.0f;
    }
}

void CScriptsForBrains::SwitchAllObjectBrainsWithThisID(Int8 object_grouping_id, bool bBrainOn)
{
    if (object_grouping_id < 0)
        return;

    for (UInt8 loop = 0; loop < 70; loop++)
    {
        if (ScriptBrainArray[loop].ObjectGroupingID == object_grouping_id)
            ScriptBrainArray[loop].bBrainActive = bBrainOn;
    }
}

void CScriptsForBrains::AddNewScriptBrain(Int16 StreamedScriptIndex, Int16 PedModelOrPedGeneratorIndex,
                                          UInt16 Percentage, Int8 BrainType, Int8 object_grouping_id,
                                          float ObjectActivationRange)
{
    Bool8 bFound;
    UInt8 loop;
    UInt8 TotalPercentage;

    bFound = false;
    loop = 0;
    while (loop < 70 && !bFound)
    {
        if (ScriptBrainArray[loop].StreamedScriptIndex == -1)
            bFound = true;
        else
            loop++;
    }

    if (bFound)
    {
        ScriptBrainArray[loop].StreamedScriptIndex = StreamedScriptIndex;
        ScriptBrainArray[loop].RandomPedData.PedModelOrPedGeneratorIndex = PedModelOrPedGeneratorIndex;
        ScriptBrainArray[loop].RandomPedData.PercentageChance = Percentage;
        ScriptBrainArray[loop].TypeOfBrain = BrainType;

        ScriptBrainArray[loop].ObjectGroupingID = object_grouping_id;
        ScriptBrainArray[loop].bBrainActive = true;
        if (ObjectActivationRange <= 0.0f)
            ScriptBrainArray[loop].ObjectBrainActivationRange = 5.0f;
        else
            ScriptBrainArray[loop].ObjectBrainActivationRange = ObjectActivationRange;
    }
}

void CScriptsForBrains::AddNewStreamedScriptBrainForCodeUse(Int16 StreamedScriptIndex, Char *pScriptName,
                                                            Int8 BrainType)
{
    Bool8 bFound;
    UInt8 loop;

    bFound = false;
    loop = 0;
    while (loop < 70 && !bFound)
    {
        if (ScriptBrainArray[loop].StreamedScriptIndex == -1)
            bFound = true;
        else
            loop++;
    }

    if (bFound)
    {
        ScriptBrainArray[loop].StreamedScriptIndex = StreamedScriptIndex;
        strcpy(ScriptBrainArray[loop].ScriptName, pScriptName);
        ScriptBrainArray[loop].TypeOfBrain = BrainType;
        ScriptBrainArray[loop].ObjectGroupingID = -1;
        ScriptBrainArray[loop].bBrainActive = true;
        ScriptBrainArray[loop].ObjectBrainActivationRange = 5.0f;
    }
}

void CScriptsForBrains::CheckIfNewEntityNeedsScript(CEntity *pNewEntity, Int8 BrainType, CPedGenerator *pPedGen)
{
    UInt8 loop = 0;
    Bool8 bFound = false;
    Bool8 bMatch = false;
    int32 RandomInt;
    Int32 PedGeneratorIndex = -1;
    if (BrainType == 0)
    {
        CPed *pPed = (CPed *)pNewEntity;
        if (pPed->m_nPedFlags.bHasAScriptBrain || pPed->m_nPedFlags.bWaitingForScriptBrainToLoad)
            return;
    }
    else
    {
        if (((CObject *)pNewEntity)->m_nObjectFlags.ScriptBrainStatus != 0)
            return;
    }

    while ((loop < 70) && (!bFound))
    {
        bMatch = false;
        if ((ScriptBrainArray[loop].TypeOfBrain == BrainType) &&
            (pNewEntity->GetModelIndex() == ScriptBrainArray[loop].RandomPedData.PedModelOrPedGeneratorIndex))
        {
            bMatch = true;
        }

        if (bMatch)
        {
            RandomInt = CGeneral::GetRandomNumberInRange(0, 100);
            if (RandomInt < ScriptBrainArray[loop].RandomPedData.PercentageChance)
            {
                StartOrRequestNewStreamedScriptBrain(loop, pNewEntity, BrainType, true);
                bFound = true;
            }
        }
        loop++;
    }
}

void CScriptsForBrains::StartOrRequestNewStreamedScriptBrain(UInt8 ScriptBrainIndex, CEntity *pEntity, Int8 BrainType,
                                                             Bool8 bFirstTime)
{
    if (bFirstTime)
    {
        if (!ScriptBrainArray[ScriptBrainIndex].bBrainActive)
            return;

        switch (BrainType)
        {
        case 0:
        case 3:
            if (((CPed *)pEntity)->m_nPedFlags.bHasAScriptBrain ||
                ((CPed *)pEntity)->m_nPedFlags.bWaitingForScriptBrainToLoad)
                return;
            break;
        case 1:
        case 4:
            if (((CObject *)pEntity)->m_nObjectFlags.ScriptBrainStatus != 0)
                return;
            break;
        }
    }

    if (BrainType == 1)
    {
        CObject *pObject = (CObject *)pEntity;
        if (bFirstTime)
        {
            pObject->StreamedScriptBrainToLoad = ScriptBrainIndex;
            pObject->m_nObjectFlags.ScriptBrainStatus = 1;
            CTheScripts::AddToWaitingForScriptBrainArray(pEntity, ScriptBrainIndex);
        }
        else
        {
            pObject->m_nObjectFlags.ScriptBrainStatus = 2;
        }
    }

    if (CStreaming::HasScriptLoaded(ScriptBrainArray[ScriptBrainIndex].StreamedScriptIndex))
    {
        StartNewStreamedScriptBrain(ScriptBrainIndex, pEntity, false);
    }
    else
    {
        CStreaming::RequestScript(ScriptBrainArray[ScriptBrainIndex].StreamedScriptIndex, 4);

        switch (BrainType)
        {
        case 0:
        case 3:
        case 4:
            if (bFirstTime)
            {
                CPed *pPed = (CPed *)pEntity;
                pPed->StreamedScriptBrainToLoad = ScriptBrainIndex;
                pPed->m_nPedFlags.bWaitingForScriptBrainToLoad = true;
                CTheScripts::AddToWaitingForScriptBrainArray(pEntity, ScriptBrainIndex);
            }
            break;
        }
    }
}

void CScriptsForBrains::StartNewStreamedScriptBrain(UInt8 ScriptBrainIndex, CEntity *pEntity,
                                                    Bool8 bPedCreatedAtAttractor)
{
    CRunningScript *pNewScript =
        CTheScripts::StreamedScripts.StartNewStreamedScript(ScriptBrainArray[ScriptBrainIndex].StreamedScriptIndex);
    pNewScript->ScriptBrainType = ScriptBrainArray[ScriptBrainIndex].TypeOfBrain;

    switch (ScriptBrainArray[ScriptBrainIndex].TypeOfBrain)
    {
    case 0:
    case 3:
    case 5:
    {
        CPed *pPed = (CPed *)pEntity;
        pNewScript->Locals[0] = CPools::GetPedPool().GetIndex(pPed);
        pPed->m_nPedFlags.bHasAScriptBrain = true;
        if (ScriptBrainArray[ScriptBrainIndex].TypeOfBrain == 5)
            pNewScript->Locals[1] = bPedCreatedAtAttractor;
        pPed->m_nPedFlags.bWaitingForScriptBrainToLoad = false;
        CTheScripts::RemoveFromWaitingForScriptBrainArray(pEntity, pPed->StreamedScriptBrainToLoad);
        pPed->StreamedScriptBrainToLoad = -1;
        break;
    }
    case 1:
    case 4:
        pNewScript->Locals[0] = CPools::GetObjectPool().GetIndex((CObject *)pEntity);
        ((CObject *)pEntity)->m_nObjectFlags.ScriptBrainStatus = 3;
        break;
    }
}

Int16 CScriptsForBrains::GetIndexOfScriptBrainWithThisName(const Char *pScriptName, const Int8 BrainType)
{
    UInt16 loop;
    for (loop = 0; loop < 70; loop++)
    {
        if (ScriptBrainArray[loop].TypeOfBrain == BrainType &&
            strcasecmp(ScriptBrainArray[loop].ScriptName, pScriptName) == 0)
            return loop;
    }
    return -1;
}
void CScriptsForBrains::StartOrRequestNewStreamedScriptBrainWithThisName(const Char *pScriptName, CEntity *pEntity,
                                                                         Int8 BrainType)
{
    Int16 Index = GetIndexOfScriptBrainWithThisName(pScriptName, BrainType);
    if (Index >= 0)
        StartOrRequestNewStreamedScriptBrain(Index, pEntity, BrainType, true);
}

void CScriptsForBrains::RequestAttractorScriptBrainWithThisName(const Char *pScriptName)
{
    Int16 Index = GetIndexOfScriptBrainWithThisName(pScriptName, 5);
    if (Index < 0)
        return;

    if (!CStreaming::HasScriptLoaded(ScriptBrainArray[Index].StreamedScriptIndex))
        CStreaming::RequestScript(ScriptBrainArray[Index].StreamedScriptIndex, 16);

    Int16 ScriptIndex = ScriptBrainArray[Index].StreamedScriptIndex;
    CTheScripts::StreamedScripts.SetNumUsersOfStreamedScript(
        ScriptIndex, CTheScripts::StreamedScripts.GetNumUsersOfStreamedScript(ScriptIndex) + 1);
}

void CScriptsForBrains::MarkAttractorScriptBrainWithThisNameAsNoLongerNeeded(const Char *pScriptName)
{
    Int16 Index = GetIndexOfScriptBrainWithThisName(pScriptName, 5);
    if (Index < 0)
        return;

    Int16 ScriptIndex = ScriptBrainArray[Index].StreamedScriptIndex;
    if (CTheScripts::StreamedScripts.GetNumUsersOfStreamedScript(ScriptIndex) > 0)
        CTheScripts::StreamedScripts.SetNumUsersOfStreamedScript(
            ScriptIndex, CTheScripts::StreamedScripts.GetNumUsersOfStreamedScript(ScriptIndex) - 1);
}

Bool8 CScriptsForBrains::HasAttractorScriptBrainWithThisNameLoaded(const Char *pScriptName)
{
    Int16 Index = GetIndexOfScriptBrainWithThisName(pScriptName, 5);
    if (Index >= 0)
    {
        if (CStreaming::HasScriptLoaded(ScriptBrainArray[Index].StreamedScriptIndex))
            return true;
    }
    return false;
}

void CScriptsForBrains::StartAttractorScriptBrainWithThisName(const Char *pScriptName, CEntity *pEntity,
                                                              Bool8 bPedCreatedAtAttractor)
{
    CPed *pPed = (CPed *)pEntity;
    if (pPed->m_nPedFlags.bHasAScriptBrain || pPed->m_nPedFlags.bWaitingForScriptBrainToLoad)
        return;

    Int16 Index = GetIndexOfScriptBrainWithThisName(pScriptName, 5);
    if (Index >= 0)
        StartNewStreamedScriptBrain(Index, pEntity, bPedCreatedAtAttractor);
}

Bool8 CScriptsForBrains::IsObjectWithinBrainActivationRange(CObject *pObject, const CVector &vecCentrePoint)
{
    if (ScriptBrainArray[pObject->StreamedScriptBrainToLoad].TypeOfBrain == 1)
    {
        if ((vecCentrePoint - pObject->GetPosition()).Magnitude() <
            ScriptBrainArray[pObject->StreamedScriptBrainToLoad].ObjectBrainActivationRange)
            return true;
    }
    return false;
}

void CTheScripts::AddToWaitingForScriptBrainArray(CEntity *pEntity, Int16 ScriptBrainIndex)
{
    Int16 FreeSlot = -1;

    for (Int32 loop = 0; loop < 150; loop++)
    {
        if (EntitiesWaitingForScriptBrain[loop].pEntity == NULL)
            FreeSlot = loop;
        else if (EntitiesWaitingForScriptBrain[loop].pEntity == pEntity)
            return;
    }

    if (FreeSlot > -1)
    {
        EntitiesWaitingForScriptBrain[FreeSlot].pEntity = pEntity;
        pEntity->RegisterReference(&EntitiesWaitingForScriptBrain[FreeSlot].pEntity);
        EntitiesWaitingForScriptBrain[FreeSlot].ScriptBrainIndex = ScriptBrainIndex;
    }
}

void CTheScripts::RemoveFromWaitingForScriptBrainArray(CEntity *pEntity, Int16 ScriptBrainIndex)
{
    for (Int32 loop = 0; loop < 150; loop++)
    {
        if (EntitiesWaitingForScriptBrain[loop].pEntity == pEntity)
        {
            if (IsMissionLoad || EntitiesWaitingForScriptBrain[loop].ScriptBrainIndex == ScriptBrainIndex)
            {
                if (pEntity)
                    pEntity->CleanUpOldReference(&EntitiesWaitingForScriptBrain[loop].pEntity);
                EntitiesWaitingForScriptBrain[loop].pEntity = NULL;
                EntitiesWaitingForScriptBrain[loop].ScriptBrainIndex = -1;
            }
        }
    }
}

void CTheScripts::ProcessWaitingForScriptBrainArray()
{
    Int16 loop;
    Int8 BrainType;
    CEntity *pEntity;
    CPed *pPed;
    CObject *pObject;

    if (CWorld::Players[CWorld::PlayerInFocus].pPed == NULL)
        return;

    const CVector PlayerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);

    for (loop = 0; loop < 150; loop++)
    {
        pEntity = EntitiesWaitingForScriptBrain[loop].pEntity;
        if (pEntity)
        {
            BrainType =
                ScriptsForBrains.ScriptBrainArray[EntitiesWaitingForScriptBrain[loop].ScriptBrainIndex].TypeOfBrain;
            switch (BrainType)
            {
            case 0:
            case 3:
                pPed = (CPed *)pEntity;
                ScriptsForBrains.StartOrRequestNewStreamedScriptBrain(pPed->StreamedScriptBrainToLoad, pEntity,
                                                                      BrainType, false);
                break;
            case 1:
            case 4:
                pObject = (CObject *)pEntity;
                if (pObject->m_nObjectFlags.ScriptBrainStatus == 1)
                {
                    if (ScriptsForBrains.IsObjectWithinBrainActivationRange(pObject, PlayerPos))
                        ScriptsForBrains.StartOrRequestNewStreamedScriptBrain(pObject->StreamedScriptBrainToLoad,
                                                                              pEntity, BrainType, false);
                }
                else if (pObject->m_nObjectFlags.ScriptBrainStatus == 2)
                {
                    ScriptsForBrains.StartOrRequestNewStreamedScriptBrain(pObject->StreamedScriptBrainToLoad, pEntity,
                                                                          BrainType, false);
                }
                break;
            }
        }
    }
}
Int8 CRunningScript::ProcessCommands1800To1899(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CPed *pPed, *pSecondPed;
    CVehicle *pVehicle, *pSecondVehicle;
    CEntity *pTargetEntity;
    CEntity *pEntityBeingHeld;
    CObject *pObj;
    CVector TempVec, CentreVec, VecDiff;
    CPlayerInfo *pPlayer;
    float temp_float, fDirection, Radius;
    Int32 ActualIndex;
    float NewX, NewY, NewZ;
    Int32 PedPoolIndex;
    Int16 ZoneIndex;
    Char ZoneLabel[10];
    Int32 RandomPedIndex;
    float CentreX, CentreY;
    float Width, Height, Rotation;
    float MinX, MinY;
    float MaxX, MaxY;
    Int32 RandomCarIndex, CarPoolIndex;
    float fHeading;
    Int32 loop, test_total;
    Int32 ModelIndex, ArrayIndex;
    CTask *pTask;
    float fMinHeightAboveTerrain, fLowestFlightHeight;
    float ClosestDistance, Distance;
    UInt32 ItemID;
    Char AnimName[24], AnimGroupName[16];

    switch (CurrCommand)
    {
    case 1800:
    {
        CollectParameters(2);
        const int iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 7);
        const int iEventType = ScriptParams[1];
        if (iDecisionMakerIndex >= 0 && iDecisionMakerIndex < 20)
            CDecisionMakerTypes::GetDecisionMakerTypes()->FlushDecisionMakerEventResponse(iDecisionMakerIndex,
                                                                                          iEventType);
        return 0;
    }
    case 1801:
    {
        CollectParameters(9);
        const int iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 7);
        const int iEventType = ScriptParams[1];
        const int iTaskType = ScriptParams[2];
        float probs[4];
        probs[2] = *(float *)&ScriptParams[3];
        probs[3] = *(float *)&ScriptParams[4];
        probs[1] = *(float *)&ScriptParams[5];
        probs[0] = *(float *)&ScriptParams[6];
        int bools[2];
        bools[0] = ScriptParams[8];
        bools[1] = ScriptParams[7];
        if (iDecisionMakerIndex >= 0 && iDecisionMakerIndex < 20)
            CDecisionMakerTypes::GetDecisionMakerTypes()->AddEventResponse(iDecisionMakerIndex, iEventType, iTaskType,
                                                                           probs, bools);
        return 0;
    }
    case 1802:
        ScriptTaskPickUpObject(CurrCommand);
        return 0;
    case 1803:
    {
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        bool bAtSpeed = ScriptParams[1] != 0;
        if (pPed->GetPedIntelligence()->GetTaskHold(false))
            pPed->GetPedIntelligence()->GetTaskHold(false)->DropEntity(pPed, bAtSpeed);
        return 0;
    }
    case 1804:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->SetCanBeDamaged(true);
        pVehicle->BlowUpCar(NULL, true);
        return 0;
    case 1805:
        CollectParameters(1);
        CClothes::RebuildPlayer(CWorld::Players[ScriptParams[0]].pPed, false);
        return 0;
    case 1806:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        fMinHeightAboveTerrain = *(float *)&ScriptParams[2];
        pVehicle->AutoPilot.SetMission(35);
        ((CHeli *)pVehicle)->m_MinHeightAboveTerrain = fMinHeightAboveTerrain;
        return 0;
    case 1807:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        fDirection = *(float *)&ScriptParams[1];
        fDirection = fDirection * PI / 180.0f;
        fMinHeightAboveTerrain = *(float *)&ScriptParams[2];
        fLowestFlightHeight = *(float *)&ScriptParams[3];
        pVehicle->AutoPilot.SetMission(36);
        ((CPlane *)pVehicle)->m_FlightDirection = fDirection;
        ((CPlane *)pVehicle)->m_FlightDirectionAvoidingTerrain = fDirection;
        ((CPlane *)pVehicle)->m_MinHeightAboveTerrain = fMinHeightAboveTerrain;
        ((CPlane *)pVehicle)->m_LowestFlightHeight = fLowestFlightHeight;
        return 0;
    case 1808:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1] >= 0)
            pTargetEntity = CPools::GetPedPool().GetAt(ScriptParams[1]);
        else
            pTargetEntity = NULL;
        if (ScriptParams[2] >= 0)
            pTargetEntity = CPools::GetVehiclePool().GetAt(ScriptParams[2]);
        fMinHeightAboveTerrain = *(float *)&ScriptParams[3];
        pVehicle->AutoPilot.SetMission(37);
        if (pVehicle->AutoPilot.pTargetEntity)
            pVehicle->AutoPilot.pTargetEntity->CleanUpOldReference(&pVehicle->AutoPilot.pTargetEntity);
        pVehicle->AutoPilot.pTargetEntity = pTargetEntity;
        pTargetEntity->RegisterReference(&pVehicle->AutoPilot.pTargetEntity);
        ((CHeli *)pVehicle)->m_MinHeightAboveTerrain = fMinHeightAboveTerrain;
        pVehicle->SetEngineOn(true);
        return 0;
    case 1809:
    case 1810:
        return 0;
    case 1811:
    {
        CollectParameters(10);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        const int iTargetVehicleID = ScriptParams[2];
        TempVec.x = *(float *)&ScriptParams[3];
        TempVec.y = *(float *)&ScriptParams[4];
        TempVec.z = *(float *)&ScriptParams[5];
        const float fAbortRange = *(float *)&ScriptParams[6];
        const int8 DrivebyStyle = ScriptParams[7];
        bool bSeatRHS = ScriptParams[8] != 0;
        const int iFrequencyPercentage = ScriptParams[9];
        CEntity *pTargetEntity = NULL;
        pSecondPed = NULL;
        if (iOtherPedID >= 0)
            pTargetEntity = pSecondPed = CPools::GetPedPool().GetAt(iOtherPedID);
        if (iTargetVehicleID >= 0)
            pTargetEntity = CPools::GetVehiclePool().GetAt(iTargetVehicleID);
        bool bAlreadydoingDriveBy = false;
        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            CTask *pCurrent = pPed->GetPedIntelligence()->GetTaskPrimary();
            if (pCurrent && pCurrent->GetTaskType() == CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY)
            {
                CTaskSimpleGangDriveBy *pTaskDriveBy = (CTaskSimpleGangDriveBy *)pCurrent;
                if (pTaskDriveBy->GetTargetEntity() == pSecondPed)
                    bAlreadydoingDriveBy = true;
            }
        }
        if (!bAlreadydoingDriveBy)
        {
            CTaskSimpleGangDriveBy *pDriveBy = new CTaskSimpleGangDriveBy(pTargetEntity, &TempVec, fAbortRange,
                                                                          iFrequencyPercentage, DrivebyStyle, bSeatRHS);
            pDriveBy->SetFromScriptCommand(true);
            GivePedScriptedTask(iPedID, pDriveBy, 1811);
        }
        return 0;
    }
    case 1812:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->AutoPilot.bAlwaysInSlowLane = true;
        else
            pVehicle->AutoPilot.bAlwaysInSlowLane = false;
        return 0;
    case 1813:
        CollectParameters(2);
        CRemote::TakeRemoteControlOfCar(CPools::GetVehiclePool().GetAt(ScriptParams[1]));
        return 0;
    case 1814:
        CollectParameters(7);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        Radius = *(float *)&ScriptParams[3];
        ModelIndex = ScriptParams[4];
        if (ModelIndex < 0)
            ModelIndex = CTheScripts::UsedObjectArray[-ModelIndex].Index;
        LatestCmpFlagResult = false;
        pObj = (CObject *)CWorld::FindNearestObjectOfType(ModelIndex, CVector(NewX, NewY, NewZ), Radius, false, false,
                                                          false, false, true, true);
        if (pObj && pObj->GetIsTypeObject())
        {
            if (pObj->m_nObjectFlags.bHasBeenShattered && ScriptParams[5])
                LatestCmpFlagResult = true;
            if (pObj->IsObjectDamaged() && ScriptParams[6])
                LatestCmpFlagResult = true;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1815:
        CollectParameters(1);
        CConversations::StartSettingUpConversation(CPools::GetPedPool().GetAt(ScriptParams[0]));
        return 0;
    case 1816:
        return 0;
    case 1817:
        CConversations::DoneSettingUpConversation(false);
        return 0;
    case 1818:
    {
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        char TestNode[8];
        ReadTextLabelFromScript(TestNode, 8);
        UpdateCompareFlag(CConversations::IsConversationAtNode(TestNode, pPed));
        return 0;
    }
    case 1819:
    case 1820:
    case 1821:
        return 0;
    case 1822:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = pObj->m_fHealth;
        StoreParameters(1);
        return 0;
    case 1823:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pObj->m_fHealth = ScriptParams[1];
        return 0;
    case 1824:
    case 1825:
    case 1826:
        return 0;
    case 1827:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (CGlass::IsObjectGlass(pObj))
        {
            CGlass::WindowRespondsToCollision(pObj, 99999.9f, CVector(0.0f, 0.0f, 0.0f), pObj->GetPosition(), false);
            pObj->m_nObjectFlags.bHasBeenShattered = true;
        }
        else
        {
            TempVec.x = pObj->m_pObjectInfo->m_breakVelX;
            TempVec.y = pObj->m_pObjectInfo->m_breakVelY;
            TempVec.z = pObj->m_pObjectInfo->m_breakVelZ;
            if (ScriptParams[1])
                g_breakMan.Add(pObj, (RwV3d *)&TempVec, pObj->m_pObjectInfo->m_breakVelRand, 1);
            else
                g_breakMan.Add(pObj, (RwV3d *)&TempVec, pObj->m_pObjectInfo->m_breakVelRand, 0);
            pObj->m_nFlags.bUsesCollision = false;
            pObj->m_nFlags.bIsVisible = false;
            if (!pObj->GetIsStatic())
                pObj->RemoveFromMovingList();
            pObj->m_nFlags.bIsStatic = true;
            pObj->m_nPhysicalFlags.bIgnoresExplosions = true;
            pObj->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
            pObj->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
            pObj->m_nObjectFlags.bHasBeenShattered = true;
            pObj->DeleteRwObject();
        }
        return 0;
    case 1828:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        fMinHeightAboveTerrain = *(float *)&ScriptParams[2];
        pVehicle->AutoPilot.SetMission(23);
        ((CHeli *)pVehicle)->m_MinHeightAboveTerrain = fMinHeightAboveTerrain;
        pVehicle->AutoPilot.CruiseSpeed = 100;
        return 0;
    case 1829:
        return 0;
    case 1830:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1] >= 0)
            pTargetEntity = CPools::GetPedPool().GetAt(ScriptParams[1]);
        else
            pTargetEntity = NULL;
        if (ScriptParams[2] >= 0)
            pTargetEntity = CPools::GetVehiclePool().GetAt(ScriptParams[2]);
        fMinHeightAboveTerrain = *(float *)&ScriptParams[3];
        pVehicle->AutoPilot.SetMission(39);
        if (pVehicle->AutoPilot.pTargetEntity)
            pVehicle->AutoPilot.pTargetEntity->CleanUpOldReference(&pVehicle->AutoPilot.pTargetEntity);
        pVehicle->AutoPilot.pTargetEntity = pTargetEntity;
        pTargetEntity->RegisterReference(&pVehicle->AutoPilot.pTargetEntity);
        ((CHeli *)pVehicle)->m_MinHeightAboveTerrain = fMinHeightAboveTerrain;
        pVehicle->AutoPilot.CruiseSpeed = 100;
        return 0;
    case 1831:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1] >= 0)
            pTargetEntity = CPools::GetPedPool().GetAt(ScriptParams[1]);
        else
            pTargetEntity = NULL;
        if (ScriptParams[2] >= 0)
            pTargetEntity = CPools::GetVehiclePool().GetAt(ScriptParams[2]);
        fMinHeightAboveTerrain = *(float *)&ScriptParams[3];
        pVehicle->AutoPilot.SetMission(40);
        if (pVehicle->AutoPilot.pTargetEntity)
            pVehicle->AutoPilot.pTargetEntity->CleanUpOldReference(&pVehicle->AutoPilot.pTargetEntity);
        pVehicle->AutoPilot.pTargetEntity = pTargetEntity;
        pTargetEntity->RegisterReference(&pVehicle->AutoPilot.pTargetEntity);
        ((CHeli *)pVehicle)->m_MinHeightAboveTerrain = fMinHeightAboveTerrain;
        pVehicle->AutoPilot.CruiseSpeed = 100;
        return 0;
    case 1832:
        return 0;
    case 1833:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int state = ScriptParams[1];
        if (state >= 1)
        {
            pTask = new CTaskComplexUseMobilePhone(-1);
            GivePedScriptedTask(iPedID, pTask, 1833);
        }
        else
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            CTask *pTaskPrimary = pPed->GetPedIntelligence()->GetTaskManager()->FindTaskByType(
                TASK_PRIMARY_PRIMARY, CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE);
            if (pTaskPrimary && pTaskPrimary->GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE)
            {
                CTaskComplexUseMobilePhone *pTaskPhone = (CTaskComplexUseMobilePhone *)pTaskPrimary;
                pTaskPhone->Stop(pPed);
            }
        }
        return 0;
    }
    case 1834:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];
        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
        CTaskSimpleCarSetPedInAsDriver *pTask = new CTaskSimpleCarSetPedInAsDriver(pVehicle, NULL);
        pTask->SetIsWarpingPedIntoCar();
        GivePedScriptedTask(iPedID, pTask, 1834);
        return 0;
    }
    case 1835:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];
        pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
        int iTargetDoor = 0;
        const int iSeat = ScriptParams[2];
        if (iSeat >= 0)
            iTargetDoor = CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(*pVehicle, iSeat);
        CTaskSimpleCarSetPedInAsPassenger *pTask = new CTaskSimpleCarSetPedInAsPassenger(pVehicle, iTargetDoor, NULL);
        pTask->SetIsWarpingPedIntoCar();
        GivePedScriptedTask(iPedID, pTask, 1835);
        return 0;
    }
    case 1836:
        CollectParameters(1);
        if (ScriptParams[0])
            CStreaming::DisableCopBikes(false);
        else
            CStreaming::DisableCopBikes(true);
        return 0;
    case 1837:
    case 1838:
        FlameInAngledAreaCheckCommand(CurrCommand);
        return 0;
    case 1839:
        CollectParameters(7);
        CTheScripts::StuckCars.AddCarToCheck(ScriptParams[0], *(float *)&ScriptParams[1], ScriptParams[2], true,
                                             ScriptParams[3] != 0, ScriptParams[4] != 0, ScriptParams[5] != 0,
                                             ScriptParams[6]);
        return 0;
    case 1840:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ((CAutomobile *)pVehicle)
            ->Damage.ApplyDamage((CAutomobile *)pVehicle, (tComponent)(ScriptParams[1] + 11), DAMAGE_THESHOLD, 1.0f);
        return 0;
    case 1841:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        temp_float = *(float *)&ScriptParams[1];
        TempVec = pVehicle->GetPosition();
        fHeading = pVehicle->GetHeading();
        pVehicle->GetMatrix().SetRotateZ(fHeading);
        pVehicle->GetMatrix().RotateY(temp_float * PI / 180.0f);
        pVehicle->GetMatrix().Translate(TempVec);
        return 0;
    case 1842:
        CollectParameters(1);
        CTheScripts::AddToSuppressedCarModelArray(ScriptParams[0]);
        return 0;
    case 1843:
        CollectParameters(1);
        CTheScripts::RemoveFromSuppressedCarModelArray(ScriptParams[0]);
        return 0;
    case 1844:
        CTheScripts::ClearAllSuppressedCarModels();
        return 0;
    case 1845:
        CollectParameters(1);
        LatestCmpFlagResult = false;
        if (ScriptParams[0] == 83 && CCheat::m_nLastScriptBypasstime &&
            CTimer::GetTimeInMilliseconds() - CCheat::m_nLastScriptBypasstime < 5000)
            LatestCmpFlagResult = true;
        if (PS2Keyboard.GetKeyDown(ScriptParams[0], 1, "Used in script"))
            LatestCmpFlagResult = true;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1846:
        CollectParameters(1);
        LatestCmpFlagResult = false;
        if (ScriptParams[0] == 83 && CCheat::m_nLastScriptBypasstime &&
            CTimer::GetTimeInMilliseconds() - CCheat::m_nLastScriptBypasstime < 5000)
            LatestCmpFlagResult = true;
        if (PS2Keyboard.GetKeyJustDown(ScriptParams[0], 1, "Used in script"))
            LatestCmpFlagResult = true;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1847:
        CollectParameters(2);
        if (ScriptParams[0] >= 0)
            pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        else
            pPed = NULL;
        if (ScriptParams[1] >= 0)
            pObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        else
            pObj = NULL;
        LatestCmpFlagResult = false;
        if (pPed)
        {
            pEntityBeingHeld = NULL;
            if (pPed->GetPedIntelligence()->GetTaskHold(false) &&
                pPed->GetPedIntelligence()->GetTaskHold(false)->SetPedPosition(pPed) == true)
                pEntityBeingHeld = pPed->GetPedIntelligence()->GetTaskHold(false)->GetEntityBeingHeld();
            if (pObj)
                LatestCmpFlagResult = (pEntityBeingHeld == pObj);
            else
                LatestCmpFlagResult = (pEntityBeingHeld != NULL);
        }
        else
        {
            loop = CPools::GetPedPool().GetSize();
            while (loop-- && !LatestCmpFlagResult)
            {
                pPed = CPools::GetPedPool().GetSlot(loop);
                if (pPed)
                {
                    pEntityBeingHeld = NULL;
                    if (pPed->GetPedIntelligence()->GetTaskHold(false) &&
                        pPed->GetPedIntelligence()->GetTaskHold(false)->SetPedPosition(pPed) == true)
                        pEntityBeingHeld = pPed->GetPedIntelligence()->GetTaskHold(false)->GetEntityBeingHeld();
                    if (pObj)
                        LatestCmpFlagResult = (pEntityBeingHeld == pObj);
                    else
                        LatestCmpFlagResult = (pEntityBeingHeld != NULL);
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1848:
    case 1849:
    case 1850:
        return 0;
    case 1851:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pVehicle->AutoPilot.bDontGoAgainstTraffic = false;
        else
            pVehicle->AutoPilot.bDontGoAgainstTraffic = true;
        return 0;
    case 1852:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ((CAutomobile *)pVehicle)
            ->Damage.ApplyDamage((CAutomobile *)pVehicle, (tComponent)(ScriptParams[1] + 5), DAMAGE_THESHOLD, 1.0f);
        return 0;
    case 1853:
        return 0;
    case 1854:
        CollectParameters(5);
        CentreVec.x = *(float *)&ScriptParams[0];
        CentreVec.y = *(float *)&ScriptParams[1];
        CentreVec.z = *(float *)&ScriptParams[2];
        Radius = *(float *)&ScriptParams[3];
        ClosestDistance = 9999.9f;
        RandomCarIndex = -1;
        CarPoolIndex = CPools::GetVehiclePool().GetSize();
        while (CarPoolIndex--)
        {
            pVehicle = CPools::GetVehiclePool().GetSlot(CarPoolIndex);
            if (pVehicle)
            {
                if (pVehicle->GetVehicleAppearance() == APR_CAR || pVehicle->GetVehicleAppearance() == APR_BIKE)
                {
                    if (!pVehicle->GetIsLawEnforcer())
                    {
                        if ((pVehicle->GetModelIndex() == ScriptParams[4] || ScriptParams[4] < 0) &&
                            pVehicle->CanBeDeleted())
                        {
                            TempVec = pVehicle->GetPosition();
                            Distance = (TempVec - CentreVec).Magnitude();
                            if (Distance < Radius && Distance < ClosestDistance)
                            {
                                ClosestDistance = Distance;
                                RandomCarIndex = CPools::GetVehiclePool().GetIndex(pVehicle);
                            }
                        }
                    }
                }
            }
        }
        ScriptParams[0] = RandomCarIndex;
        StoreParameters(1);
        return 0;
    case 1855:
        CollectParameters(7);
        CentreVec.x = *(float *)&ScriptParams[0];
        CentreVec.y = *(float *)&ScriptParams[1];
        CentreVec.z = *(float *)&ScriptParams[2];
        Radius = *(float *)&ScriptParams[3];
        ClosestDistance = 9999.9f;
        RandomPedIndex = -1;
        PedPoolIndex = CPools::GetPedPool().GetSize();
        while (PedPoolIndex--)
        {
            pPed = CPools::GetPedPool().GetSlot(PedPoolIndex);
            if (pPed == NULL)
                continue;
            if (pPed->GetCharCreatedBy() != RANDOM_CHAR)
                continue;
            if (pPed->m_nFlags.bRemoveFromWorld || pPed->m_nPedFlags.bFadeOut || IsPedDead(pPed))
                continue;
            if (!ThisIsAValidRandomPed(pPed->GetPedType(), ScriptParams[4], ScriptParams[5], ScriptParams[6]))
                continue;
            if (CPedGroups::GetPedsGroup(pPed))
                continue;
            TempVec = pPed->GetPosition();
            Distance = (TempVec - CentreVec).Magnitude();
            if (Distance < Radius && Distance < ClosestDistance)
            {
                ClosestDistance = Distance;
                RandomPedIndex = CPools::GetPedPool().GetIndex(pPed);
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
        StoreParameters(1);
        return 0;
    case 1856:
        return 0;
    case 1857:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->GetPedState() == PED_ARRESTED)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1858:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ((CPlane *)pVehicle)->m_fScriptThrottleControl = *(float *)&ScriptParams[1];
        return 0;
    case 1859:
        CollectParameters(6);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ((CAutomobile *)pVehicle)
            ->TellHeliToGoToCoors(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3],
                                  *(float *)&ScriptParams[4], *(float *)&ScriptParams[5]);
        pVehicle->AutoPilot.SetMission(47);
        return 0;
    case 1860:
        return 0;
    case 1861:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ((CPlane *)pVehicle)->IsAlreadyFlying();
        // 520 is the Hydra's model index (the DWARF has no name for it; VT_HYDRA, 193, is its handling index)
        if (pVehicle->GetModelIndex() == 520)
            ((CAutomobile *)pVehicle)->m_nSuspensionHydraulics = 0;
        return 0;
    case 1862:
        CollectParameters(3);
        CPedType::SetPedTypeAsAcquaintance(ScriptParams[0], ScriptParams[1], CPedType::GetPedFlag(ScriptParams[2]));
        return 0;
    case 1863:
        CollectParameters(3);
        CPedType::ClearPedTypeAsAcquaintance(ScriptParams[0], ScriptParams[1], CPedType::GetPedFlag(ScriptParams[2]));
        return 0;
    case 1864:
        return 0;
    case 1865:
    {
        CollectParameters(2);
        const int iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 7);
        const int iEventType = ScriptParams[1];
        if (iDecisionMakerIndex >= 0 && iDecisionMakerIndex < 20)
            CDecisionMakerTypes::GetDecisionMakerTypes()->FlushDecisionMakerEventResponse(iDecisionMakerIndex,
                                                                                          iEventType);
        return 0;
    }
    case 1866:
    {
        CollectParameters(9);
        const int iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 7);
        const int iEventType = ScriptParams[1];
        const int iTaskType = ScriptParams[2];
        float probs[4];
        probs[2] = *(float *)&ScriptParams[3];
        probs[3] = *(float *)&ScriptParams[4];
        probs[1] = *(float *)&ScriptParams[5];
        probs[0] = *(float *)&ScriptParams[6];
        int bools[2];
        bools[0] = ScriptParams[8];
        bools[1] = ScriptParams[7];
        if (iDecisionMakerIndex >= 0 && iDecisionMakerIndex < 20)
            CDecisionMakerTypes::GetDecisionMakerTypes()->AddEventResponse(iDecisionMakerIndex, iEventType, iTaskType,
                                                                           probs, bools);
        return 0;
    }
    case 1867:
        CollectParameters(10);
        CentreX = *(float *)&ScriptParams[1];
        CentreY = *(float *)&ScriptParams[2];
        Width = *(float *)&ScriptParams[3] * 0.5f;
        Height = *(float *)&ScriptParams[4] * 0.5f;
        CorrectAspect(CentreX, CentreY, Width, Height);
        MinX = CentreX - Width;
        MaxX = CentreX + Width;
        MinY = CentreY - Height;
        MaxY = CentreY + Height;
        Rotation = *(float *)&ScriptParams[5];
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].eWindowType =
            WINDOW_SPRITE_WITH_ROTATION;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptSpriteIndex =
            ScriptParams[0] - 1;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMinX = MinX;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMinY = MinY;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMaxX = MaxX;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectMaxY = MaxY;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectRotation =
            Rotation * PI / 180.0f;
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].ScriptRectColour =
            CRGBA(ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9]);
        CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].pTitle[0] = 0;
        CTheScripts::NumberOfIntroRectanglesThisFrame++;
        return 0;
    case 1868:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[1], 6);
        if (ActualIndex >= 0 && ActualIndex < 64)
        {
            pTask = new CTaskComplexUseEffect(&CScripted2dEffects::ms_effects[ActualIndex], NULL);
            GivePedScriptedTask(iPedID, pTask, 1868);
        }
        return 0;
    }
    case 1869:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        const int iTime = ScriptParams[2];
        pPed = CPools::GetPedPool().GetAt(iOtherPedID);
        pTask = new CTaskSimpleGunControl(pPed, NULL, NULL, 3, 1, iTime);
        GivePedScriptedTask(iPedID, pTask, 1869);
        return 0;
    }
    case 1870:
        CollectParameters(3);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->GetPedIntelligence()->SetInformRespectedFriends(*(float *)&ScriptParams[1], ScriptParams[2]);
        return 0;
    case 1871:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        UpdateCompareFlag(pPed->GetPedIntelligence()->IsRespondingToEvent(ScriptParams[1]));
        return 0;
    case 1872:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pObj->m_nFlags.bIsVisible = true;
        else
            pObj->m_nFlags.bIsVisible = false;
        return 0;
    case 1873:
    {
        CollectParameters(8);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        const float fSafeDistance = *(float *)&ScriptParams[2];
        const int iTime = ScriptParams[3];
        const int iAttack = ScriptParams[4];
        const int iShootTime = ScriptParams[5];
        const int iShootRecoverTime = ScriptParams[6];
        const float fStealCarDist = *(float *)&ScriptParams[7];
        pPed = CPools::GetPedPool().GetAt(iOtherPedID);
        pTask = new CTaskComplexFleeAnyMeans(pPed, iAttack != 0, fSafeDistance, iTime, iShootTime, iShootRecoverTime,
                                             fStealCarDist, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                                             CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
        GivePedScriptedTask(iPedID, pTask, 1873);
        return 0;
    }
    case 1874:
        CollectParameters(1);
        return 0;
    case 1876:
        CTaskComplexFollowPatrolRoute::ms_patrolRoute.Clear();
        return 0;
    case 1877:
    {
        CollectParameters(3);
        const float x = *(float *)&ScriptParams[0];
        const float y = *(float *)&ScriptParams[1];
        const float z = *(float *)&ScriptParams[2];
        CVector vTarget(x, y, z);
        ReadTextLabelFromScript(AnimName, 24);
        ReadTextLabelFromScript(AnimGroupName, 16);
        if (strcmp(AnimName, "NONE") != 0)
        {
            CAnimNameDescriptor animNameDescriptor(AnimName, AnimGroupName);
            CTaskComplexFollowPatrolRoute::ms_patrolRoute.Add(vTarget, animNameDescriptor);
        }
        else
        {
            CAnimNameDescriptor animNameDescriptor;
            CTaskComplexFollowPatrolRoute::ms_patrolRoute.Add(vTarget, animNameDescriptor);
        }
        return 0;
    }
    case 1880:
    case 1881:
        return 0;
    case 1882:
    {
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        ReadTextLabelFromScript(AnimName, 24);
        ReadTextLabelFromScript(AnimGroupName, 16);
        CollectParameters(3);
        float fBlendDelta = *(float *)&ScriptParams[0];
        CAnimBlock *pAnimBlock = CAnimManager::GetAnimationBlock(AnimGroupName);
        CAnimBlendHierarchy *pAnimHierarchy = CAnimManager::GetAnimation(AnimName, pAnimBlock);
        Int32 Flags = 0;
        if (ScriptParams[1])
            Flags = 2;
        if (ScriptParams[2] == 0)
            Flags |= 8;
        if (pObj->m_pRwObject)
        {
            if (!RpAnimBlendClumpIsInitialized((RpClump *)pObj->m_pRwObject))
                RpAnimBlendClumpInit((RpClump *)pObj->m_pRwObject);
            CAnimManager::BlendAnimation((RpClump *)pObj->m_pRwObject, pAnimHierarchy, Flags, fBlendDelta);
            LatestCmpFlagResult = true;
        }
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    }
    case 1883:
        CollectParameters(1);
        CTheScripts::RadarZoomValue = ScriptParams[0];
        return 0;
    case 1884:
        CollectParameters(1);
        if (CRadar::GetActualBlipArrayIndex(ScriptParams[0]) != -1)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1885:
    {
        Char PriceSectionName[16];
        ReadTextLabelFromScript(PriceSectionName, 16);
        CShopping::LoadPrices(PriceSectionName);
        return 0;
    }
    case 1886:
    {
        Char ShopName[16];
        ReadTextLabelFromScript(ShopName, 16);
        CShopping::LoadShop(ShopName);
        return 0;
    }
    case 1887:
        ScriptParams[0] = CShopping::GetNumItemsInShop();
        StoreParameters(1);
        return 0;
    case 1888:
        CollectParameters(1);
        ScriptParams[0] = CShopping::GetItemInShop(ScriptParams[0]);
        StoreParameters(1);
        return 0;
    case 1889:
        CollectParameters(1);
        ItemID = ScriptParams[0];
        ScriptParams[0] = CShopping::GetPrice(ItemID);
        StoreParameters(1);
        return 0;
    case 1890:
        CollectParameters(1);
        pTask = new CTaskComplexDie(WEAPONTYPE_UNARMED, ANIM_STD_PED, ANIM_STD_KO_FRONT, 4.0f, 0.0f, false, false, 0,
                                    false);
        GivePedScriptedTask(ScriptParams[0], pTask, 1890);
        return 0;
    case 1891:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CarPoolIndex = CPools::GetVehiclePool().GetIndex(pVehicle);
        if (IsThisAMissionScript)
        {
            // created-by values have no enum in the DWARF: 1 random, 2 mission, 3 parked
            if (pVehicle->GetVehicleCreatedBy() == 1 || pVehicle->GetVehicleCreatedBy() == 3)
            {
                pVehicle->SetVehicleCreatedBy(2, false);
                CTheScripts::MissionCleanUp.AddEntityToList(CarPoolIndex, CLEANUP_CAR);
            }
        }
        return 0;
    case 1892:
    case 1893:
    case 1894:
        return 0;
    case 1895:
        ReadTextLabelFromScript(ZoneLabel, 8);
        CollectParameters(1);
        ZoneIndex = CTheZones::FindZoneByLabelAndReturnIndex(ZoneLabel, ZONE_INFORMATION);
        if (ZoneIndex < 0)
            return 0;
        CTheZones::ZoneInfoArray[CTheZones::NavigationZoneArray[ZoneIndex].ZoneInfoIndex].ZonePopulationType =
            ScriptParams[0];
        return 0;
    // 1896 and 1897 go to the default in the original's table: empty cases that SimplifyCFG drops, moving the last
    // case (1899) into their slot of the case list, which gives the original's literal pool order for 1898/1899
    // (either label alone does it; the no-op labels are in numeric order, as in script7.cpp, so that 1899 is last)
    case 1896:
    case 1897:
        break;
    case 1898:
        ReadTextLabelFromScript(ZoneLabel, 8);
        CollectParameters(1);
        ZoneIndex = CTheZones::FindZoneByLabelAndReturnIndex(ZoneLabel, ZONE_INFORMATION);
        if (ZoneIndex < 0)
            return 0;
        CTheZones::ZoneInfoArray[CTheZones::NavigationZoneArray[ZoneIndex].ZoneInfoIndex].DealerStrength =
            ScriptParams[0];
        return 0;
    case 1899:
        ReadTextLabelFromScript(ZoneLabel, 8);
        ZoneIndex = CTheZones::FindZoneByLabelAndReturnIndex(ZoneLabel, ZONE_INFORMATION);
        ScriptParams[0] =
            CTheZones::ZoneInfoArray[CTheZones::NavigationZoneArray[ZoneIndex].ZoneInfoIndex].DealerStrength;
        StoreParameters(1);
        return 0;
    }
    return -1;
}

Int8 CRunningScript::ProcessCommands1900To1999(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    Int16 ZoneIndex;
    Char ZoneLabel[10];
    CPed *pPed;
    CVehicle *pVehicle, *pTrailer, *pSecondVehicle;
    CObject *pObj;
    CEntity *pTargetEntity;
    CEntity *pTagEntity;
    CPhysical *pPhysical;
    CBaseModelInfo *pModelInfo;
    CVehicleModelInfo *pVehicleModelInfo;
    CPlayerInfo *pPlayer;
    CTask *pTask;
    float NewX, NewY, NewZ, NewW;
    float tempfloat;
    Int32 ActualIndex;
    CVector TempCoors;
    Int32 IPLSlotIndex;
    Char IPLName[18];
    float temp_float, fDistance, fMinHeightAboveTerrain;
    UInt32 ItemID;
    CTrain *pTrainEngine, *pTrainCarriage;
    Int32 *pGlobalVar;
    float fRopeHeight;
    Int32 SearchLightIndex;
    tBeatInfo *pBeatInfo;
    Int32 TimeTillNextBeat, TimeSinceLastBeat;
    float MinX, MinY, MinZ;
    float MaxX, MaxY, MaxZ;
    CQuaternion temp_quat(0.0f, 0.0f, 0.0f, 0.0f);
    RwMatrix *pRwMatrix;
    RwMatrix temp_matrix;

    bool bFoundBeatInfo = false;

    switch (CurrCommand)
    {
    case 1900:
        ReadTextLabelFromScript(ZoneLabel, 8);
        CollectParameters(2);
        ZoneIndex = CTheZones::FindZoneByLabelAndReturnIndex(ZoneLabel, ZONE_INFORMATION);
        if (ZoneIndex < 0)
            return 0;
        CTheZones::ZoneInfoArray[CTheZones::NavigationZoneArray[ZoneIndex].ZoneInfoIndex]
            .aGangStrengths[ScriptParams[0]] = ScriptParams[1];
        return 0;
    case 1901:
        ReadTextLabelFromScript(ZoneLabel, 8);
        CollectParameters(1);
        ZoneIndex = CTheZones::FindZoneByLabelAndReturnIndex(ZoneLabel, ZONE_INFORMATION);
        ScriptParams[0] = CTheZones::ZoneInfoArray[CTheZones::NavigationZoneArray[ZoneIndex].ZoneInfoIndex]
                              .aGangStrengths[ScriptParams[0]];
        StoreParameters(1);
        return 0;
    case 1903:
        if (CMessages::BriefMessages[0].pMessage)
            LatestCmpFlagResult = true;
        else
            LatestCmpFlagResult = false;
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1904:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bThisPedIsATargetPriority = true;
        else
            pPed->m_nPedFlags.bThisPedIsATargetPriority = false;
        return 0;
    case 1905:
        CollectParameters(2);
        pModelInfo = CModelInfo::GetModelInfo(ScriptParams[0]);
        if (pModelInfo && pModelInfo->GetModelType() == MI_TYPE_VEHICLE)
        {
            pVehicleModelInfo = (CVehicleModelInfo *)pModelInfo;
            if (pVehicleModelInfo->CustomCarPlatingAvailable())
                pVehicleModelInfo->SetCustomCarPlateDesign(ScriptParams[1]);
        }
        return 0;
    case 1906:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];

        int iMaxSeekTime = ScriptParams[2];
        const float fSeekRadius = *(float *)&ScriptParams[3];

        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);

        if (iMaxSeekTime < 0)
            iMaxSeekTime = 50000;
        pTask = new CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>(pVehicle, iMaxSeekTime, 1000, fSeekRadius,
                                                                             2.0f, 2.0f, true, true);
        GivePedScriptedTask(iPedID, pTask, 1906);
        return 0;
    }
    case 1910:
        ReadTextLabelFromScript(IPLName, 18);
        IPLSlotIndex = CIplStore::FindIplSlot(IPLName);
        CIplStore::RequestIplAndIgnore(IPLSlotIndex);
        return 0;
    case 1911:
        ReadTextLabelFromScript(IPLName, 18);
        IPLSlotIndex = CIplStore::FindIplSlot(IPLName);
        CIplStore::RemoveIplAndIgnore(IPLSlotIndex);
        return 0;
    case 1912:
        ReadTextLabelFromScript(IPLName, 18);
        IPLSlotIndex = CIplStore::FindIplSlot(IPLName);
        CIplStore::RemoveIplWhenFarAway(IPLSlotIndex);
        return 0;
    case 1914:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iRelationshipType = ScriptParams[1];
        const int iAcquaintancePedType = ScriptParams[2];
        CPed *pPed = CPools::GetPedPool().GetAt(iPedID);
        pPed->m_acquaintances.SetAsAcquaintance(iRelationshipType, CPedType::GetPedFlag(iAcquaintancePedType));
        return 0;
    }
    case 1915:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iRelationshipType = ScriptParams[1];
        const int iAcquaintancePedType = ScriptParams[2];
        CPed *pPed = CPools::GetPedPool().GetAt(iPedID);
        pPed->m_acquaintances.ClearAsAcquaintance(iRelationshipType, CPedType::GetPedFlag(iAcquaintancePedType));
        return 0;
    }
    case 1916:
    {
        CollectParameters(2);
        const int iRelationshipType = ScriptParams[1];
        CPools::GetPedPool().GetAt(ScriptParams[0])->m_acquaintances.ClearAcquaintances(iRelationshipType);
        return 0;
    }
    case 1917:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        temp_float = ((CAutomobile *)pVehicle)->GetCarPitch() * 180.0f / PI;
        if (temp_float < 0.0f)
            temp_float += 360.0f;
        if (temp_float > 360.0f)
            temp_float -= 360.0f;
        *(float *)&ScriptParams[0] = temp_float;
        StoreParameters(1);
        return 0;
    case 1918:
        ScriptParams[0] = CGame::currArea;
        StoreParameters(1);
        return 0;
    case 1920:
        CollectParameters(5);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1] >= 0)
            pTargetEntity = CPools::GetPedPool().GetAt(ScriptParams[1]);
        else
            pTargetEntity = NULL;
        if (ScriptParams[2] >= 0)
            pTargetEntity = CPools::GetVehiclePool().GetAt(ScriptParams[2]);
        temp_float = *(float *)&ScriptParams[3];
        fMinHeightAboveTerrain = *(float *)&ScriptParams[4];
        pVehicle->AutoPilot.SetMission(51);
        if (pVehicle->AutoPilot.pTargetEntity)
            pVehicle->AutoPilot.pTargetEntity->CleanUpOldReference(&pVehicle->AutoPilot.pTargetEntity);
        pVehicle->AutoPilot.pTargetEntity = pTargetEntity;
        pTargetEntity->RegisterReference(&pVehicle->AutoPilot.pTargetEntity);
        ((CHeli *)pVehicle)->m_MinHeightAboveTerrain = fMinHeightAboveTerrain;
        pVehicle->AutoPilot.CruiseSpeed = 100;
        pVehicle->AutoPilot.HooverDistFromTarget = temp_float;
        return 0;
    case 1921:
        CollectParameters(1);
        ScriptParams[0] = CWeaponInfo::GetWeaponInfo((eWeaponType)ScriptParams[0], 1)->GetModelId();
        StoreParameters(1);
        return 0;
    case 1922:
        CollectParameters(1);
        ScriptParams[0] = CWeaponInfo::GetWeaponInfo((eWeaponType)ScriptParams[0], 1)->m_nWeaponSlot;
        StoreParameters(1);
        return 0;
    case 1923:
        CollectParameters(2);
        ScriptParams[0] = CShopping::GetExtraInfo(ScriptParams[0], ScriptParams[1]);
        StoreParameters(1);
        return 0;
    case 1924:
        CollectParameters(4);
        CWorld::Players[ScriptParams[0]].PlayerPedData.m_pClothes->SetTextureAndModel(ScriptParams[1], ScriptParams[2],
                                                                                      ScriptParams[3]);
        return 0;
    case 1926:
        CollectParameters(6);
        ScriptParams[0] = gFireManager.GetNumFiresInArea(MIN(*(float *)&ScriptParams[0], *(float *)&ScriptParams[3]),
                                                         MIN(*(float *)&ScriptParams[1], *(float *)&ScriptParams[4]),
                                                         MIN(*(float *)&ScriptParams[2], *(float *)&ScriptParams[5]),
                                                         MAX(*(float *)&ScriptParams[0], *(float *)&ScriptParams[3]),
                                                         MAX(*(float *)&ScriptParams[1], *(float *)&ScriptParams[4]),
                                                         MAX(*(float *)&ScriptParams[2], *(float *)&ScriptParams[5]));
        StoreParameters(1);
        return 0;
    case 1928:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->InitWinch(ScriptParams[1]);
        return 0;
    case 1929:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->ReleasePickedUpEntityWithWinch();
        return 0;
    case 1930:
        CollectParameters(2);
        pTrainEngine = (CTrain *)CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pTrainCarriage = CTrain::FindCarriage(pTrainEngine, ScriptParams[1]);
        if (pTrainCarriage)
            ScriptParams[0] = CPools::GetVehiclePool().GetIndex(pTrainCarriage);
        else
            ScriptParams[0] = -1;
        StoreParameters(1);
        return 0;
    case 1931:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        ScriptParams[0] = -1;
        ScriptParams[1] = -1;
        ScriptParams[2] = -1;
        pPhysical = pVehicle->QueryPickedUpEntityWithWinch();
        if (pPhysical)
        {
            switch (pPhysical->GetType())
            {
            case ENTITY_TYPE_VEHICLE:
                ScriptParams[0] = CPools::GetVehiclePool().GetIndex((CVehicle *)pPhysical);
                break;
            case ENTITY_TYPE_PED:
                ScriptParams[1] = CPools::GetPedPool().GetIndex((CPed *)pPhysical);
                break;
            case ENTITY_TYPE_OBJECT:
                ScriptParams[2] = CPools::GetObjectPool().GetIndex((CObject *)pPhysical);
                break;
            }
        }
        StoreParameters(3);
        return 0;
    case 1932:
    {
        CollectParameters(1);
        const char *pItemName = CShopping::GetNameTag(ScriptParams[0]);
        strncpy((char *)GetPointerToScriptVariable(2), pItemName, 8);
        return 0;
    }
    case 1935:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        const bool bUsePlayerLaunchForce = ScriptParams[1] != 0;
        pTask = new CTaskComplexClimb();
        ((CTaskComplexClimb *)pTask)->SetUsePlayerLaunchForce(bUsePlayerLaunchForce);
        GivePedScriptedTask(iPedID, pTask, 1935);
        return 0;
    }
    case 1936:
        CollectParameters(1);
        CShopping::Buy(ScriptParams[0], 0);
        return 0;
    case 1938:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->GetPedIntelligence()->FlushImmediately(true);
        return 0;
    case 1939:
        CShopping::StoreClothesState();
        return 0;
    case 1940:
        CShopping::RestoreClothesState();
        return 0;
    case 1942:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        fRopeHeight = pObj->GetRopeHeight();
        *(float *)&ScriptParams[0] = fRopeHeight;
        StoreParameters(1);
        return 0;
    case 1943:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pObj->SetRopeHeight(*(float *)&ScriptParams[1]);
        return 0;
    case 1944:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = -1;
        ScriptParams[1] = -1;
        ScriptParams[2] = -1;
        pPhysical = pObj->GetObjectCarriedWithRope();
        if (pPhysical)
        {
            switch (pPhysical->GetType())
            {
            case ENTITY_TYPE_VEHICLE:
                ScriptParams[0] = CPools::GetVehiclePool().GetIndex((CVehicle *)pPhysical);
                break;
            case ENTITY_TYPE_PED:
                ScriptParams[1] = CPools::GetPedPool().GetIndex((CPed *)pPhysical);
                break;
            case ENTITY_TYPE_OBJECT:
                ScriptParams[2] = CPools::GetObjectPool().GetIndex((CObject *)pPhysical);
                break;
            }
        }
        StoreParameters(3);
        return 0;
    case 1945:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pObj->ReleaseObjectCarriedWithRope();
        return 0;
    case 1949:
        if (CTheScripts::IsPlayerOnAMission())
            FindPlayerPed(-1)->SetWantedLevel(0);
        CRopes::GetPlayerToControlDockCrane();
        CWaterLevel::ScriptWaterFogToggle(false);
        return 0;
    case 1950:
        CRopes::GetPlayerToControlBuildingSiteCrane();
        CWaterLevel::ScriptWaterFogToggle(false);
        return 0;
    case 1951:
        CRopes::GetPlayerToNotControlAnyCranes();
        CWaterLevel::ScriptWaterFogToggle(true);
        return 0;
    case 1952:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];
        const int iTaskID = CTheScripts::GetActualScriptThingIndex(ScriptParams[1], 4);
        const int iProgress1 = ScriptParams[2];
        const int iProgress2 = ScriptParams[3];
        if (iTaskID >= 0 && iTaskID < 64)
        {
            CTaskComplexUseSequence *pTask = new CTaskComplexUseSequence(iTaskID);
            pTask->SetProgress(iProgress1, iProgress2);
            GivePedScriptedTask(iPedID, pTask, 1952);
        }
        return 0;
    }
    case 1953:
    {
        CollectParameters(1);
        const int iNextDesiredEnterCarMoveState = ScriptParams[0];
        CPedIntelligence::ms_iDesiredMoveState = iNextDesiredEnterCarMoveState;
        return 0;
    }
    case 1955:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        const float fSeekRadius = *(float *)&ScriptParams[2];
        const float fAimRadius = *(float *)&ScriptParams[3];

        CPed *pSecondPed = CPools::GetPedPool().GetAt(iOtherPedID);
        pTask = new CTaskComplexSeekEntityAiming(pSecondPed, fSeekRadius, fAimRadius);
        GivePedScriptedTask(iPedID, pTask, 1955);
        return 0;
    }
    case 1956:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];

        pPed = CPools::GetPedPool().GetAt(iPedID);

        int iProgress1 = -1;
        int iProgress2 = -1;
        const int iStage = CPedScriptedTaskRecord::GetStatus(pPed, 1560);
        if (iStage)
        {
            CTask *pTask = pPed->GetPedIntelligence()->GetTaskPrimary();

            CTaskComplexUseSequence *pTaskSequence = (CTaskComplexUseSequence *)pTask;
            iProgress1 = pTaskSequence->GetProgress1();

            const CTask *pSubTask = pTaskSequence->GetSubTask();
            if (pSubTask && pSubTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_SEQUENCE)
            {
                iProgress2 = ((const CTaskComplexUseSequence *)pSubTask)->GetProgress1();
            }
        }
        ScriptParams[0] = iProgress1;
        ScriptParams[1] = iProgress2;
        StoreParameters(2);
        return 0;
    }
    case 1957:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iOtherPedID = ScriptParams[1];
        const int iTime = ScriptParams[2];
        CPed *pSecondPed = CPools::GetPedPool().GetAt(iOtherPedID);
        pTask = new CTaskComplexKillPedOnFoot(pSecondPed, iTime, 0, 0, 0, 1);
        GivePedScriptedTask(iPedID, pTask, 1957);
        return 0;
    }
    case 1958:
        CollectParameters(3);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];

        pTagEntity = CTagManager::GetNearestTag(CVector(NewX, NewY, NewZ));

        // FAKEMATCH (#970): the original's store block has no line row, so the stores were written in both arms
        // and sunk with merged locations (that part is evidence). Their order (z first) and the else arm's field
        // assignments between its z store and its x/y stores are not: they keep the z stores apart until after the
        // SROA that runs after inlining, so z's merge phi is made last and goes in front of x's and y's, which
        // mem2reg can't do for three slices of one alloca (docs/symptoms/merge-phi-order-from-late-store-sinking.md).
        if (pTagEntity)
        {
            TempCoors = pTagEntity->GetPosition();
            ScriptParams[2] = *(Int32 *)&TempCoors.z;
            ScriptParams[0] = *(Int32 *)&TempCoors.x;
            ScriptParams[1] = *(Int32 *)&TempCoors.y;
        }
        else
        {
            TempCoors.z = -4000.0f;
            ScriptParams[2] = *(Int32 *)&TempCoors.z;
            TempCoors.x = -4000.0f;
            TempCoors.y = -4000.0f;
            ScriptParams[0] = *(Int32 *)&TempCoors.x;
            ScriptParams[1] = *(Int32 *)&TempCoors.y;
        }
        StoreParameters(3);
        return 0;
    case 1959:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];
        pTask = new CTaskSimpleJetPack(NULL, 10.0f, 0, NULL);
        GivePedScriptedTask(iPedID, pTask, 1959);
        return 0;
    }
    case 1960:
        CollectParameters(1);
        CObject::bArea51SamSiteDisabled = (ScriptParams[0] == 0);
        return 0;
    case 1961:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        ScriptParams[0] = -1;
        LatestCmpFlagResult = false;
        if (CTheScripts::IsEntityWithinAnySearchLight(pPed, &SearchLightIndex))
        {
            ScriptParams[0] = SearchLightIndex;
            LatestCmpFlagResult = true;
        }
        StoreParameters(1);
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1963:
        CollectParameters(2);
        pTrailer = NULL;
        if (ScriptParams[0] != -1)
            pTrailer = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle = NULL;
        if (ScriptParams[1] != -1)
            pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        if (pTrailer)
        {
            if (pVehicle)
            {
                LatestCmpFlagResult = (pTrailer->m_pTowingVehicle == pVehicle);
            }
            else
            {
                LatestCmpFlagResult = (pTrailer->m_pTowingVehicle != NULL);
            }
        }
        else
        {
            LatestCmpFlagResult = (pVehicle->GetVehicleTowedByThisOne() != NULL);
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 1964:
        CollectParameters(2);
        pTrailer = NULL;
        if (ScriptParams[0] != -1)
            pTrailer = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle = NULL;
        if (ScriptParams[1] != -1)
            pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        if (pTrailer)
        {
            pTrailer->BreakTowLink();
        }
        else
        {
            pTrailer = pVehicle->GetVehicleTowedByThisOne();
            if (pTrailer)
                pTrailer->BreakTowLink();
        }
        return 0;
    case 1967:
        CollectParameters(1);
        ScriptParams[0] = CTheScripts::GetUniqueScriptThingIndex(
            CWorld::Players[ScriptParams[0]].pPed->GetPlayerData()->m_PlayerGroup, 8);
        StoreParameters(1);
        return 0;
    case 1968:
    {
        const char *pShopName = CShopping::GetShopLoaded();
        char UpperCaseShopName[8];
        strncpy(UpperCaseShopName, pShopName, 8);
        MakeUpperCase(UpperCaseShopName);
        strncpy((char *)GetPointerToScriptVariable(2), UpperCaseShopName, 8);
        return 0;
    }
    case 1969:
        CollectParameters(1);
        ActualIndex = ScriptParams[0];

        if (ActualIndex < 0)
        {
            pBeatInfo = AudioEngine.GetBeatInfo();

            if (pBeatInfo->bBeatInfoPresent)
            {
                TimeTillNextBeat = pBeatInfo->BeatWindow[ActualIndex + 10].Time;
                ScriptParams[0] = TimeTillNextBeat;
                ScriptParams[1] = pBeatInfo->BeatWindow[ActualIndex + 10].Type;
                ScriptParams[2] = pBeatInfo->BeatNumber;
                bFoundBeatInfo = true;
            }
        }
        else if (ActualIndex != 0)
        {
            pBeatInfo = AudioEngine.GetBeatInfo();

            if (pBeatInfo->bBeatInfoPresent)
            {
                TimeTillNextBeat = pBeatInfo->BeatWindow[ActualIndex + 9].Time;
                ScriptParams[0] = TimeTillNextBeat;
                ScriptParams[1] = pBeatInfo->BeatWindow[ActualIndex + 9].Type;
                ScriptParams[2] = pBeatInfo->BeatNumber;
                bFoundBeatInfo = true;
            }
        }
        else
        {
            pBeatInfo = AudioEngine.GetBeatInfo();

            if (pBeatInfo->bBeatInfoPresent)
            {
                TimeTillNextBeat = pBeatInfo->BeatWindow[10].Time;
                TimeSinceLastBeat = pBeatInfo->BeatWindow[9].Time;

                if (TimeTillNextBeat == 0 || pBeatInfo->BeatNumber == 0)
                {
                    ScriptParams[0] = TimeTillNextBeat;
                    ScriptParams[1] = pBeatInfo->BeatWindow[10].Type;
                    ScriptParams[2] = pBeatInfo->BeatNumber;
                }
                else
                {
                    if (ABS(TimeTillNextBeat) <= ABS(TimeSinceLastBeat))
                    {
                        ScriptParams[0] = TimeTillNextBeat;
                        ScriptParams[1] = pBeatInfo->BeatWindow[10].Type;
                        ScriptParams[2] = pBeatInfo->BeatNumber;
                    }
                    else
                    {
                        ScriptParams[0] = TimeSinceLastBeat;
                        ScriptParams[1] = pBeatInfo->BeatWindow[9].Type;
                        ScriptParams[2] = pBeatInfo->BeatNumber - 1;
                    }
                }
                bFoundBeatInfo = true;
            }
        }

        if (!bFoundBeatInfo)
        {
            ScriptParams[0] = -1;
            ScriptParams[1] = -1;
            ScriptParams[2] = -1;
        }
        StoreParameters(3);
        return 0;
    case 1971:
    {
        CollectParameters(2);
        const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 8);
        if (iGroupID >= 0 && iGroupID < 8)
            CPedGroups::ms_groups[iGroupID].GetGroupIntelligence()->SetDefaultTaskAllocatorType(ScriptParams[1]);
        return 0;
    }
    case 1972:
        CollectParameters(2);
        if (ScriptParams[1])
            CWorld::Players[ScriptParams[0]].pPed->GetPlayerData()->m_GroupStuffDisabled = false;
        else
            CWorld::Players[ScriptParams[0]].pPed->GetPlayerData()->m_GroupStuffDisabled = true;
        return 0;
    case 1979:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pVehicle->AutoPilot.SpeedCheat = ScriptParams[1];
        return 0;
    case 1980:
    {
        CollectParameters(2);
        const int iPedID = ScriptParams[0];
        int iDecisionMakerIndex = ScriptParams[1];
        if (iDecisionMakerIndex != -1)
            iDecisionMakerIndex = CTheScripts::GetActualScriptThingIndex(iDecisionMakerIndex, 7);

        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
            pPed->GetPedIntelligence()->SetPedDecisionMakerType(iDecisionMakerIndex);
        }
        else
        {
            pTask = new CTaskSimpleSetCharDecisionMaker(iDecisionMakerIndex);
            GivePedScriptedTask(iPedID, pTask, 1980);
        }
        return 0;
    }
    case 1981:
        CollectParameters(1);
        pTrainEngine = (CTrain *)CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pTrainEngine)
            CTrain::RemoveOneMissionTrain(pTrainEngine);
        return 0;
    case 1982:
        CollectParameters(1);
        pTrainEngine = (CTrain *)CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pTrainEngine)
            CTrain::ReleaseOneMissionTrain(pTrainEngine);
        return 0;
    case 1983:
        CollectParameters(2);
        CRadar::SetBlipAlwaysDisplayInZoom(ScriptParams[0], ScriptParams[1]);
        return 0;
    case 1984:
        CollectParameters(1);
        CVehicleRecording::RequestRecordingFile(ScriptParams[0]);
        return 0;
    case 1985:
        CollectParameters(1);
        UpdateCompareFlag(CVehicleRecording::HasRecordingFileBeenLoaded(ScriptParams[0]));
        return 0;
    case 1987:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pRwMatrix = pObj->GetRwMatrix();
        temp_quat.Set(*pRwMatrix);
        *(float *)&ScriptParams[0] = temp_quat.x;
        *(float *)&ScriptParams[1] = temp_quat.y;
        *(float *)&ScriptParams[2] = temp_quat.z;
        *(float *)&ScriptParams[3] = temp_quat.w;
        StoreParameters(4);
        return 0;
    case 1988:
        CollectParameters(5);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        temp_quat.Set(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3],
                      *(float *)&ScriptParams[4]);
        temp_quat.Get(&temp_matrix);
        TempCoors = pObj->GetPosition();
        pObj->SetMatrix(CMatrix(&temp_matrix, false));
        pObj->SetPosition(TempCoors);
        return 0;
    case 1989:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pRwMatrix = pVehicle->GetRwMatrix();
        temp_quat.Set(*pRwMatrix);
        *(float *)&ScriptParams[0] = temp_quat.x;
        *(float *)&ScriptParams[1] = temp_quat.y;
        *(float *)&ScriptParams[2] = temp_quat.z;
        *(float *)&ScriptParams[3] = temp_quat.w;
        StoreParameters(4);
        return 0;
    case 1990:
        CollectParameters(5);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        temp_quat.Set(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3],
                      *(float *)&ScriptParams[4]);
        temp_quat.Get(&temp_matrix);
        TempCoors = pVehicle->GetPosition();
        pVehicle->SetMatrix(CMatrix(&temp_matrix, false));
        pVehicle->SetPosition(TempCoors);
        return 0;
    case 1991:
        CollectParameters(4);
        pTrainEngine = (CTrain *)CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        CTrain::SetNewTrainPosition(
            pTrainEngine, CVector(*(float *)&ScriptParams[1], *(float *)&ScriptParams[2], *(float *)&ScriptParams[3]));
        return 0;
    case 1993:
    {
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        pTask = new CTaskComplexGoPickUpEntity(pObj, ANIM_CARRY_BOX);
        GivePedScriptedTask(ScriptParams[0], pTask, 1993);
        return 0;
    }
    case 1995:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
            pPed->m_nPedFlags.bDoesntListenToPlayerGroupCommands = false;
        else
            pPed->m_nPedFlags.bDoesntListenToPlayerGroupCommands = true;
        return 0;
    case 1996:
        CollectParameters(2);
        CPad::GetPad(ScriptParams[0])->bDisablePlayerEnterCar = (ScriptParams[1] == 0);
        return 0;
    case 1997:
    {
        CollectParameters(6);
        const int iPedID = ScriptParams[0];
        const float x = *(float *)&ScriptParams[1];
        const float y = *(float *)&ScriptParams[2];
        const float z = *(float *)&ScriptParams[3];
        const float heading = *(float *)&ScriptParams[4] * PI / 180.0f;
        float speed = *(float *)&ScriptParams[5];
        if (speed < 0.0f)
            speed = 0.1f;

        CVector v(x, y, z);

        pTask = new CTaskComplexSequence;
        ((CTaskComplexSequence *)pTask)
            ->AddTask(new CTaskComplexGoToPointAndStandStill(
                PEDMOVE_WALK, v, CTaskComplexGoToPointAndStandStill::ms_fTargetRadius,
                CTaskComplexGoToPointAndStandStill::ms_fSlowDownDistance, false, false));
        ((CTaskComplexSequence *)pTask)->AddTask(new CTaskSimpleSlideToCoord(v, heading, speed));

        GivePedScriptedTask(iPedID, pTask, 1997);
        return 0;
    }
        //H19MORE
    case 1902:
    case 1907:
    case 1908:
    case 1909:
    case 1913:
    case 1919:
    case 1925:
    case 1927:
    case 1933:
    case 1934:
    case 1937:
    case 1941:
    case 1946:
    case 1947:
    case 1948:
    case 1954:
    case 1962:
    case 1965:
    case 1966:
    case 1970:
    case 1973:
    case 1974:
    case 1975:
    case 1976:
    case 1978:
    case 1986:
    case 1992:
    case 1994:
    case 1998:
    case 1999:
        return 0;
    }
    return -1;
}
