// Work in progress (#96): 29 of the unit's 31 function symbols are drafted and 25 of those match. Left:
// - CRunningScript::ProcessCommands1800To1899 (9,020 bytes) and ProcessCommands1900To1999 (6,676 bytes): not
//   drafted. Their cases jump into shared tail blocks after the last case (the code past 0x10a0 in 1900-1999), so
//   reading them case by case needs the jump table and those tails mapped together. 1900-1999 zeroes a CQuaternion
//   (temp_quat) at entry; its default target (1902, 1907, ...) is shared by 30 unused commands.
// - AddToSuppressedCarModelArray (same size) and AddToVehicleModelsBlockedByScript (184 against 212): the original
//   threads the "found" exit of the free-slot search past the bFound test and stores through the slot pointer it
//   already computed; none of the loop shapes tried (bFound flag, plain while, store in the loop) reproduces that.
// - AddNewScriptBrain: 124 against 122; the range select keeps ObjectActivationRange in s0 (vmovle) where ours
//   selects into s2 (vmovgt), whatever the form of the <= 0 test.
// - CheckIfNewEntityNeedsScript: 164 against 160; the loop's induction pointer is the brain's RandomPedData (+0xc)
//   in the original, its PercentageChance (+0xe) in ours, plus a padding nop.
#include "script.h"
#include "../../OSWrapper/OS_BASE/OS/OSSystem.h"
#include "../Core/General.h"
#include "../Core/Pools.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Peds/copped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedTaskRecord.h"
#include "../Renderer/Streaming.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskSecondary.h"
#include "../skeleton/skeleton.h"
#include <string.h>
#include <strings.h>

// defined in the save game code (no header declares it)
extern "C" bool IsMissionLoad;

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
    Bool8 bFound;
    UInt8 loop;

    if (HasCarModelBeenSuppressed(NewCarModel))
        return;

    bFound = false;
    loop = 0;
    while ((loop < 40) && (!bFound))
    {
        if (SuppressedVehicleModels[loop] == -1)
            bFound = true;
        else
            loop++;
    }
    if (bFound)
    {
        SuppressedVehicleModels[loop] = NewCarModel;
    }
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
    Bool8 bFound;
    UInt8 loop;

    if (HasVehicleModelBeenBlockedByScript(NewVehicleModel))
        return;

    bFound = false;
    loop = 0;
    while (!bFound && loop < 20)
    {
        if (VehicleModelsBlockedByScript[loop] == -1)
        {
            VehicleModelsBlockedByScript[loop] = NewVehicleModel;
            bFound = true;
        }
        loop++;
    }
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
        if (ObjectActivationRange > 0.0f)
            ScriptBrainArray[loop].ObjectBrainActivationRange = ObjectActivationRange;
        else
            ScriptBrainArray[loop].ObjectBrainActivationRange = 5.0f;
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

    for (UInt8 loop = 0; loop < 70; loop++)
    {
        if (ScriptBrainArray[loop].TypeOfBrain == BrainType)
        {
            if (pNewEntity->GetModelIndex() == ScriptBrainArray[loop].RandomPedData.PedModelOrPedGeneratorIndex)
            {
                if (CGeneral::GetRandomNumberInRange(0, 100) < ScriptBrainArray[loop].RandomPedData.PercentageChance)
                {
                    StartOrRequestNewStreamedScriptBrain(loop, pNewEntity, BrainType, true);
                    return;
                }
            }
        }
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
