// Doesn't match yet: 27 of 29 functions match. Matching: PlayAnimScriptCommand, the switch statement helpers (with
// UseSwitchJumpTable: bFound declared before the UInt8s, as the DWARF has them), the CScriptResourceManager and
// CStreamedScripts functions, the connect-LOD functions and the static initializer.
// - ProcessCommands2000To2099: written in full, at the original's size (8188 bytes) with the original's frame; one
//   register differs: the dead result of case 2032's `while (i--)` test (`adds r5, r3, #1` against r0). The
//   assertions build's -debug-only=regalloc shows why: ModelIndex (a global range) takes R0 before that one-
//   instruction range is assigned, and is evicted from R0 only afterwards (by the GetPosition pointer), so the dead
//   def gets R5; the original's allocation order left R0 free. Where LatestCmpFlagResult = FALSE goes, `while (i--
//   != 0)` or a `for` don't change it. The line table puts the loop's decrement at column 12 and its test at 18,
//   which no shape tried reproduces (ours: the `i` and the `while`). Shapes read off the line table's columns and
//   the DWARF's locals: 2005's TempVec (the force, SROA'd: no location) and vecDiff (normalised copy), fRadius;
//   2010's TempVec = m_vecTurnSpeed and VelocityVector for the Multiply3x3 result (2011 too); 2020/2058/2064 copy
//   through a CVector and store `ScriptParams[N] = *(Int32 *)&v.x` (column 21/22: the stores' `=` and the deref);
//   2031's block-local tempVec; 2033/2034 through pPlayer; 2068's NewX/NewY/NewZ (line 2647); 2083's temp_float
//   (or XComponent: both fit the columns); 2030 and 2070 set their bitfields in an if/else (the original selects
//   between an orr and a bic; SetKindaStayInSamePlaceFlag is inlined twice, lines 2736 and 2740); 2042 calls the
//   crane before the fog toggle (lines 1952/1953); 2049 reads FOV (CCam+0x8c), not m_fIdealAlpha.
// - ProcessCommands2100To2199: not decompiled yet (a stub below). Its cases 2116-2119 test a byte through
//   GetPointerToScriptVariable, 2152-2156 call GetIndexOfGlobalVariable, 2161/2162 fill the switch jump table and
//   UseSwitchJumpTable is inlined.
#include "script.h"
#include "carai.h"
#include "darkel.h"
#include "entryexits.h"
#include "gamelogic.h"
#include "pathfind.h"
#include "stuntjump.h"
#include "../Collision/ColModel.h"
#include "../Core/Camera.h"
#include "../Core/Clock.h"
#include "../Core/Fire.h"
#include "../Core/Pad.h"
#include "../Peds/copped.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Core/ropes.h"
#include "../Core/zones.h"
#include "../Core/ModelIndices.h"
#include "../FrontEnd/Radar.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedType.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/Shadows.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/specialfx.h"
#include "../SaveLoad/GenericGameStorage.h"
#include "../Task/TaskAnims.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskGoTo.h"
#include "../Task/TaskPartner.h"
#include "../Task/TaskPlayer.h"
#include "../Task/TaskSecondary.h"
#include "../Text/text.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "../Vehicles/WaterLevel.h"
#include "../Vehicles/train.h"
#include "../skeleton/skeleton.h"
#include "../../RWMBR/SDK/src/plcore/bastream.h"
#include <string.h>
#include <strings.h>

void CRunningScript::PlayAnimScriptCommand(Int32 CurrCommand)
{
    Char AnimName[24], AnimGroupName[16];
    CTask *pTask;
    Bool8 bRepositionWhenFinished = FALSE;
    Bool8 bInterruptable = TRUE;

    CollectParameters(1);
    const int iPedID = ScriptParams[0];
    ReadTextLabelFromScript(AnimName, 24);
    ReadTextLabelFromScript(AnimGroupName, 16);

    switch (CurrCommand)
    {
    case 1541:
    case 2586:
        CollectParameters(6);
        bRepositionWhenFinished = FALSE;
        bInterruptable = TRUE;
        break;
    case 2066:
        CollectParameters(6);
        bInterruptable = FALSE;
        bRepositionWhenFinished = FALSE;
        break;
    case 2186:
        CollectParameters(8);
        bInterruptable = (ScriptParams[6] != 0);
        bRepositionWhenFinished = (ScriptParams[7] != 0);
        break;
    }

    const float fBlendDelta = *(float *)&ScriptParams[0];
    const int iTime = ScriptParams[5];

    Int32 flags = 0x10;
    if (ScriptParams[1] || (iTime > 0 && ScriptParams[4] == 0))
    {
        flags |= 0x2;
    }
    if (ScriptParams[2])
    {
        flags |= 0x40;
    }
    if (ScriptParams[3])
    {
        flags |= 0x80;
    }
    if (ScriptParams[4] == 0)
    {
        flags |= 0x8;
    }
    if (CurrCommand == 2586)
    {
        flags |= 0x400;
    }

    bool bRunInSequence = false;
    if (CTaskSequences::ms_iActiveSequence > -1)
    {
        bRunInSequence = true;
    }

    if (iTime > 0)
    {
        pTask = new CTaskSimpleRunNamedAnim(AnimName, AnimGroupName, flags, fBlendDelta, iTime, !bInterruptable,
                                            bRunInSequence, bRepositionWhenFinished, false);
    }
    else
    {
        pTask = new CTaskSimpleRunNamedAnim(AnimName, AnimGroupName, flags, fBlendDelta, -1, !bInterruptable,
                                            bRunInSequence, bRepositionWhenFinished, false);
    }

    if (CurrCommand == 2586)
    {
        CTask *pTaskSecond = new CTaskSimpleAffectSecondaryBehaviour(true, 4, pTask);
        pTask = pTaskSecond;
    }

    GivePedScriptedTask(iPedID, pTask, CurrCommand);
}

void CTheScripts::ReinitialiseSwitchStatementData()
{
    NumberOfEntriesStillToReadForSwitch = 0;
    ValueToCheckInSwitchStatement = 0;
    SwitchDefaultExists = FALSE;
    SwitchDefaultAddress = 0;
    NumberOfEntriesInSwitchTable = 0;
}

void CTheScripts::AddToSwitchJumpTable(Int32 NewValue, Int32 NewAddress)
{
    SwitchJumpTable[NumberOfEntriesInSwitchTable].Value = NewValue;
    SwitchJumpTable[NumberOfEntriesInSwitchTable].Address = NewAddress;
    NumberOfEntriesInSwitchTable++;
}

void CTheScripts::UseSwitchJumpTable(Int32 *pJumpAddress)
{
    Bool8 bFound;
    UInt8 Lowest, Highest, CurrentCheckIndex;

    *pJumpAddress = 0;

    Lowest = 0;
    Highest = NumberOfEntriesInSwitchTable - 1;
    bFound = FALSE;

    while (!bFound && Highest - Lowest > 1)
    {
        CurrentCheckIndex = (Lowest + Highest) / 2;
        if (ValueToCheckInSwitchStatement == SwitchJumpTable[CurrentCheckIndex].Value)
        {
            *pJumpAddress = SwitchJumpTable[CurrentCheckIndex].Address;
            bFound = TRUE;
        }
        else if (ValueToCheckInSwitchStatement > SwitchJumpTable[CurrentCheckIndex].Value)
        {
            Lowest = CurrentCheckIndex;
        }
        else
        {
            Highest = CurrentCheckIndex;
        }
    }

    if (!bFound)
    {
        if (ValueToCheckInSwitchStatement == SwitchJumpTable[Highest].Value)
        {
            *pJumpAddress = SwitchJumpTable[Highest].Address;
        }
        else if (ValueToCheckInSwitchStatement == SwitchJumpTable[Lowest].Value)
        {
            *pJumpAddress = SwitchJumpTable[Lowest].Address;
        }
        else
        {
            *pJumpAddress = SwitchDefaultAddress;
        }
    }

    ReinitialiseSwitchStatementData();
}

void CScriptResourceManager::Initialise()
{
    int32 loop;

    for (loop = 0; loop < 75; loop++)
    {
        ScriptResources[loop].ResourceIndex = -1;
        ScriptResources[loop].ResourceType = 0;
        ScriptResources[loop].pUsedBy = NULL;
    }
}

void CScriptResourceManager::AddToResourceManager(Int32 Index, UInt32 Type, CRunningScript *pScriptUsingThisResource)
{
    int32 loop, free_index = -1;

    for (loop = 0; loop < 75; loop++)
    {
        if (ScriptResources[loop].ResourceIndex == Index && ScriptResources[loop].ResourceType == Type &&
            ScriptResources[loop].pUsedBy == pScriptUsingThisResource)
        {
            return;
        }

        if (ScriptResources[loop].ResourceType == 0)
        {
            free_index = loop;
        }
    }

    if (free_index != -1)
    {
        ScriptResources[free_index].ResourceIndex = Index;
        ScriptResources[free_index].ResourceType = Type;
        ScriptResources[free_index].pUsedBy = pScriptUsingThisResource;
    }
}

Bool8 CScriptResourceManager::RemoveFromResourceManager(Int32 Index, UInt32 Type,
                                                        CRunningScript *pScriptFreeingThisResource)
{
    UInt32 loop;
    Int32 found_index = -1;
    UInt32 number_of_other_scripts_using_this_resource = 0;

    for (loop = 0; loop < 75; loop++)
    {
        if (ScriptResources[loop].ResourceIndex == Index && ScriptResources[loop].ResourceType == Type)
        {
            if (ScriptResources[loop].pUsedBy == pScriptFreeingThisResource)
            {
                found_index = loop;
            }
            else
            {
                number_of_other_scripts_using_this_resource++;
            }
        }
    }

    if (found_index != -1)
    {
        ScriptResources[found_index].ResourceIndex = -1;
        ScriptResources[found_index].ResourceType = 0;
        ScriptResources[found_index].pUsedBy = NULL;
    }

    if (number_of_other_scripts_using_this_resource == 0)
    {
        return TRUE;
    }
    return FALSE;
}

Bool8 CScriptResourceManager::HasResourceBeenRequested(Int32 Index, UInt32 Type)
{
    UInt32 loop;

    for (loop = 0; loop < 75; loop++)
    {
        if (ScriptResources[loop].ResourceIndex == Index && ScriptResources[loop].ResourceType == Type)
        {
            return TRUE;
        }
    }
    return FALSE;
}

void CStreamedScripts::Initialise()
{
    int32 i;

    for (i = 0; i < 82; i++)
    {
        ScriptStructures[i].pStreamedScriptMemory = NULL;
        ScriptStructures[i].NumberOfUsers = 0;
        ScriptStructures[i].IndexUsedByScriptFile = -1;
        ScriptStructures[i].Filename[0] = '\0';
        ScriptStructures[i].SizeInBytes = 0;
    }

    SizeOfLargestStreamedScript = 0;
    NumberOfStreamedScripts = 0;
}

void CStreamedScripts::ReInitialise()
{
    int32 i;

    for (i = 0; i < 82; i++)
    {
        ScriptStructures[i].NumberOfUsers = 0;
    }
}

int32 CStreamedScripts::RegisterScript(const char *pName)
{
    strcpy(ScriptStructures[NumberOfStreamedScripts].Filename, pName);
    NumberOfStreamedScripts++;
    return NumberOfStreamedScripts - 1;
}

int32 CStreamedScripts::FindStreamedScriptQuiet(const char *pName)
{
    for (int32 i = 0; i < NumberOfStreamedScripts; i++)
    {
        if (!strcasecmp(ScriptStructures[i].Filename, pName))
        {
            return i;
        }
    }
    return -1;
}

int32 CStreamedScripts::FindStreamedScript(const char *pName)
{
    return FindStreamedScriptQuiet(pName);
}

void CStreamedScripts::ReadStreamedScriptData()
{
    UInt8 *pCurrentProgramCounter;
    Int16 CurrentCommand;
    Int8 CurrentInt8;
    Int16 Pad16;
    Int32 Pad32;
    Int32 JumpTo;
    UInt16 loop, loop2;

    pCurrentProgramCounter = CTheScripts::ScriptSpace;
    pCurrentProgramCounter += 3;
    JumpTo = CTheScripts::ReadInt32FromScript(pCurrentProgramCounter);
    pCurrentProgramCounter = &CTheScripts::ScriptSpace[JumpTo];

    pCurrentProgramCounter += 3;
    JumpTo = CTheScripts::ReadInt32FromScript(pCurrentProgramCounter);
    pCurrentProgramCounter = &CTheScripts::ScriptSpace[JumpTo];

    pCurrentProgramCounter += 3;
    JumpTo = CTheScripts::ReadInt32FromScript(pCurrentProgramCounter);
    pCurrentProgramCounter = &CTheScripts::ScriptSpace[JumpTo];

    pCurrentProgramCounter += 3;
    JumpTo = CTheScripts::ReadInt32FromScript(pCurrentProgramCounter);
    pCurrentProgramCounter++;
    SizeOfLargestStreamedScript = CTheScripts::ReadInt32FromScript(pCurrentProgramCounter);

    int32 num = CTheScripts::ReadInt32FromScript(pCurrentProgramCounter);

    for (loop = 0; loop < NumberOfStreamedScripts; loop++)
    {
        char name[20];
        int32 index;

        for (loop2 = 0; loop2 < 20; loop2++)
        {
            name[loop2] = CTheScripts::ReadInt8FromScript(pCurrentProgramCounter);
        }

        index = FindStreamedScript(name);
        Pad32 = CTheScripts::ReadInt32FromScript(pCurrentProgramCounter);
        ScriptStructures[index].SizeInBytes = CTheScripts::ReadInt32FromScript(pCurrentProgramCounter);
        ScriptStructures[index].IndexUsedByScriptFile = loop;
    }
}

Int16 CStreamedScripts::GetProperIndexFromIndexUsedByScript(Int16 IndexFromScriptFile)
{
    Int16 streamed_index;

    for (streamed_index = 0; streamed_index < 82; streamed_index++)
    {
        if (ScriptStructures[streamed_index].IndexUsedByScriptFile == IndexFromScriptFile)
        {
            return streamed_index;
        }
    }
    return -1;
}

bool CStreamedScripts::LoadStreamedScript(RwStream *pStream, int32 StreamedScriptIndex)
{
    if (CTheScripts::CheckStreamedScriptVersion(pStream, "UnKown") != true)
    {
        return false;
    }

    streamed_script_struct *pScript = &ScriptStructures[StreamedScriptIndex];
    ScriptStructures[StreamedScriptIndex].pStreamedScriptMemory = new UInt8[pScript->SizeInBytes];
    RwStreamRead(pStream, pScript->pStreamedScriptMemory, pScript->SizeInBytes);
    return true;
}

CRunningScript *CStreamedScripts::StartNewStreamedScript(int32 StreamedScriptIndex)
{
    UInt8 *pStartOfStreamedScript = GetPointerToStreamedScriptMemory(StreamedScriptIndex);
    CRunningScript *pNewOne;

    if (pStartOfStreamedScript == NULL && IsMissionSave)
    {
        CStreaming::RequestScript(StreamedScriptIndex, 0xc);
        CStreaming::LoadAllRequestedModels(false);
        pStartOfStreamedScript = GetPointerToStreamedScriptMemory(StreamedScriptIndex);
    }

    if (pStartOfStreamedScript)
    {
        pNewOne = CTheScripts::StartNewScript(pStartOfStreamedScript);
        pNewOne->BaseAddressOfThisScript = pStartOfStreamedScript;
        pNewOne->bIsThisAStreamedScript = TRUE;
        SetNumUsersOfStreamedScript(StreamedScriptIndex, GetNumUsersOfStreamedScript(StreamedScriptIndex) + 1);
        CStreaming::SetMissionDoesntRequireScript(StreamedScriptIndex);
        return pNewOne;
    }
    return NULL;
}

void CStreamedScripts::RemoveStreamedScriptFromMemory(int32 StreamedScriptIndex)
{
    streamed_script_struct *pScript = &ScriptStructures[StreamedScriptIndex];

    delete[] pScript->pStreamedScriptMemory;
    pScript->pStreamedScriptMemory = NULL;
}

const char *CStreamedScripts::GetStreamedScriptFilename(UInt16 StreamedScriptIndex)
{
    return ScriptStructures[StreamedScriptIndex].Filename;
}

Int32 CStreamedScripts::GetStreamedScriptWithThisStartAddress(UInt8 *pStartAddress)
{
    Bool8 bFound = FALSE;
    UInt16 streamed_script_loop = 0;

    while (!bFound && streamed_script_loop < 82)
    {
        if (ScriptStructures[streamed_script_loop].pStreamedScriptMemory == pStartAddress)
        {
            bFound = TRUE;
        }
        else
        {
            streamed_script_loop++;
        }
    }
    return streamed_script_loop;
}

void CTheScripts::InitialiseConnectLodObjects(UInt16 ArrayIndex)
{
    ScriptConnectLodsObjects[ArrayIndex].Object1ID = -1;
    ScriptConnectLodsObjects[ArrayIndex].Object2ID = -1;
}

void CTheScripts::InitialiseAllConnectLodObjects()
{
    UInt16 loop;

    for (loop = 0; loop < 10; loop++)
    {
        InitialiseConnectLodObjects(loop);
    }
}

void CTheScripts::AddToListOfConnectedLodObjects(CObject *pObject1, CObject *pObject2)
{
    int32 free_index, loop;

    Int32 Obj1Id = CPools::GetObjectPool().GetIndex(pObject1);
    Int32 Obj2Id = CPools::GetObjectPool().GetIndex(pObject2);

    for (loop = 0; loop < 10; loop++)
    {
        if (ScriptConnectLodsObjects[loop].Object1ID == Obj1Id && ScriptConnectLodsObjects[loop].Object2ID == Obj2Id)
        {
            return;
        }
    }

    free_index = -1;
    for (loop = 0; loop < 10; loop++)
    {
        if (ScriptConnectLodsObjects[loop].Object1ID == -1)
        {
            free_index = loop;
        }
    }

    if (free_index != -1)
    {
        ScriptConnectLodsObjects[free_index].Object1ID = Obj1Id;
        ScriptConnectLodsObjects[free_index].Object2ID = Obj2Id;
    }
}

bool CTheScripts::ScriptConnectLodsFunction(Int32 ObjectId1, Int32 ObjectId2)
{
    CObject *pObj = CPools::GetObjectPool().GetAt(ObjectId1);
    CObject *pSecondObj = CPools::GetObjectPool().GetAt(ObjectId2);

    if (pObj && pSecondObj)
    {
        pObj->SetLod(pSecondObj);
        pSecondObj->AddLodChild();
        CWorld::Remove(pSecondObj);
        pSecondObj->SetupBigBuilding();
        CWorld::Add(pSecondObj);
        return true;
    }
    return false;
}

Int8 CRunningScript::ProcessCommands2000To2099(Int32 CurrCommand)
{
    Bool8 LatestCmpFlagResult;
    CPed *pPed, *pSecondPed;
    CVehicle *pVehicle, *pSecondVehicle;
    float NewX, NewY, NewZ;
    CVector TempCoors, vecDiff, TempVec;
    CVector VelocityVector;
    float fRadius;
    float XComponent, YComponent, ZComponent;
    float MinX, MaxX, MinY, MaxY, MinZ, MaxZ;
    Int32 ModelIndex, ArrayIndex;
    Int32 ActualIndex, TempID;
    CObject *pObj, *pSecondObj;
    CPlayerInfo *pPlayer;
    GxtChar *pString;
    Char TextLabel[10];
    Char ScriptBrainName[10];
    Char LongTextLabel[18];
    Int32 *pGlobalVar;
    Int32 *pLocalVar;
    float fraction, temp_float;
    Int32 temp_int, fraction_int;
    Char AnimName[24], AnimGroupName[16];
    CTask *pTask, *pTask2;
    Int32 TotalKills;
    CRGBA tempRGBA;

    switch (CurrCommand)
    {
    case 2000:
        ScriptParams[0] = CClock::CurrentDay;
        StoreParameters(1);
        return 0;
    case 2001:
        return 0;
    case 2002:
        return 0;
    case 2003:
        CollectParameters(1);
        ScriptParams[0] = CTheScripts::StreamedScripts.GetProperIndexFromIndexUsedByScript(ScriptParams[0]);
        ReadTextLabelFromScript(ScriptBrainName, 8);
        CTheScripts::ScriptsForBrains.AddNewStreamedScriptBrainForCodeUse(ScriptParams[0], ScriptBrainName, 3);
        return 0;
    case 2004:
        return 0;
    case 2005:
        CollectParameters(7);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        TempVec.x = *(float *)&ScriptParams[1];
        TempVec.y = *(float *)&ScriptParams[2];
        TempVec.z = *(float *)&ScriptParams[3];
        TempCoors.x = *(float *)&ScriptParams[4];
        TempCoors.y = *(float *)&ScriptParams[5];
        TempCoors.z = *(float *)&ScriptParams[6];
        TempCoors += Multiply3x3(pVehicle->GetMatrix(), pVehicle->m_vecCOM);
        vecDiff = TempVec;
        vecDiff.Normalise();
        fRadius =
            1.0f /
            (1.0f / pVehicle->m_fMass +
             CrossProduct(TempCoors - Multiply3x3(pVehicle->GetMatrix(), pVehicle->m_vecCOM), vecDiff).MagnitudeSqr() /
                 pVehicle->m_fTurnMass);
        TempVec *= fRadius;
        pVehicle->ApplyForce(TempVec, TempCoors, true);
        return 0;
    case 2006:
        pGlobalVar = GetPointerToScriptVariable(1);
        pLocalVar = GetPointerToScriptVariable(2);
        UpdateCompareFlag(*pLocalVar == *pGlobalVar);
        return 0;
    case 2007:
        pGlobalVar = GetPointerToScriptVariable(1);
        pLocalVar = GetPointerToScriptVariable(2);
        UpdateCompareFlag(*(float *)pLocalVar == *(float *)pGlobalVar);
        return 0;
    case 2010:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        TempVec = pVehicle->m_vecTurnSpeed;
        XComponent = *(float *)&ScriptParams[1];
        YComponent = *(float *)&ScriptParams[2];
        ZComponent = *(float *)&ScriptParams[3];
        XComponent /= 50.0f;
        YComponent /= 50.0f;
        ZComponent /= 50.0f;
        VelocityVector = CVector(XComponent, YComponent, ZComponent);
        VelocityVector = Multiply3x3(pVehicle->GetMatrix(), VelocityVector);
        TempVec.x += VelocityVector.x;
        TempVec.y += VelocityVector.y;
        TempVec.z += VelocityVector.z;
        if (pVehicle->m_nFlags.bIsStatic)
        {
            pVehicle->SetIsStatic(false);
            pVehicle->AddToMovingList();
        }
        pVehicle->SetTurnSpeed(TempVec);
        return 0;
    case 2011:
        CollectParameters(4);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        XComponent = *(float *)&ScriptParams[1];
        YComponent = *(float *)&ScriptParams[2];
        ZComponent = *(float *)&ScriptParams[3];
        XComponent *= CTimer::GetTimeStep();
        YComponent *= CTimer::GetTimeStep();
        ZComponent *= CTimer::GetTimeStep();
        VelocityVector = CVector(XComponent, YComponent, ZComponent);
        VelocityVector = Multiply3x3(pVehicle->GetMatrix(), VelocityVector);
        if (pVehicle->m_nFlags.bIsStatic)
        {
            pVehicle->SetIsStatic(false);
            pVehicle->AddToMovingList();
        }
        pVehicle->SetTurnSpeed(VelocityVector.x / 50.0f, VelocityVector.y / 50.0f, VelocityVector.z / 50.0f);
        return 0;
    case 2012:
        return 0;
    case 2013:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nShootRate = ScriptParams[1];
        return 0;
    case 2014:
        CollectParameters(1);
        ModelIndex = ScriptParams[0];
        if (ModelIndex < 0)
        {
            ModelIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ModelIndex].Index;
        }
        UpdateCompareFlag(CStreaming::IsObjectInCdImage(ModelIndex));
        return 0;
    case 2015:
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
        CShadows::RemoveOilInArea(MinX, MaxX, MinY, MaxY);
        return 0;
    case 2016:
        CollectParameters(2);
        CRadar::SetBlipFriendly(ScriptParams[0], ScriptParams[1]);
        return 0;
    case 2017:
    {
        CollectParameters(4);
        const int iPedID = ScriptParams[0];
        const float x = *(float *)&ScriptParams[1];
        const float y = *(float *)&ScriptParams[2];
        const float z = *(float *)&ScriptParams[3];
        CVector vTarget(x, y, z);

        pPed = NULL;
        if (iPedID != -1)
        {
            pPed = CPools::GetPedPool().GetAt(iPedID);
        }

        if (pPed && pPed->GetPedIntelligence()->GetTaskSwim())
        {
            pPed->GetPedIntelligence()->GetTaskSwim()->SetTargetPos(vTarget);
        }
        else
        {
            pTask = new CTaskSimpleSwim(&vTarget, NULL);
            GivePedScriptedTask(iPedID, pTask, CurrCommand);
        }
        return 0;
    }
    case 2018:
        return 0;
    case 2019:
        return 0;
    case 2020:
    {
        CollectParameters(1);
        ModelIndex = ScriptParams[0];
        if (ModelIndex < 0)
        {
            ModelIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ModelIndex].Index;
        }
        CColModel &ColMod = CModelInfo::GetColModel(ModelIndex);
        TempVec = ColMod.GetBoundBox().m_vecMin;
        ScriptParams[0] = *(Int32 *)&TempVec.x;
        ScriptParams[1] = *(Int32 *)&TempVec.y;
        ScriptParams[2] = *(Int32 *)&TempVec.z;
        TempVec = ColMod.GetBoundBox().m_vecMax;
        ScriptParams[3] = *(Int32 *)&TempVec.x;
        ScriptParams[4] = *(Int32 *)&TempVec.y;
        ScriptParams[5] = *(Int32 *)&TempVec.z;
        StoreParameters(6);
        return 0;
    }
    case 2021:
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
        CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 7);
        const int iCopy = CDecisionMakerTypes::GetDecisionMakerTypes()->CopyDecisionMaker(iDecisionMakerIndex, 0,
                                                                                          IsThisAMissionScript);
        ScriptParams[0] = CTheScripts::GetNewUniqueScriptThingIndex(iCopy, 7);
        StoreParameters(1);
        if (IsThisAMissionScript)
        {
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 9);
        }
        return 0;
    }
    case 2022:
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
        CTheScripts::GetActualScriptThingIndex(CollectNextParameterWithoutIncreasingPC(), 7);
        const int iCopy = CDecisionMakerTypes::GetDecisionMakerTypes()->CopyDecisionMaker(iDecisionMakerIndex, 1,
                                                                                          IsThisAMissionScript);
        ScriptParams[0] = CTheScripts::GetNewUniqueScriptThingIndex(iCopy, 7);
        StoreParameters(1);
        if (IsThisAMissionScript)
        {
            CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], 9);
        }
        return 0;
    }
    case 2023:
    {
        CollectParameters(6);
        const int iPedID = ScriptParams[0];
        const int iVehicleID = ScriptParams[1];
        CVehicle *pVehicle = CPools::GetVehiclePool().GetAt(iVehicleID);
        const float fCruiseSpeed = *(float *)&ScriptParams[2];
        const int iMode = ScriptParams[3];
        int iDesiredCarModel = ScriptParams[4];
        if (iDesiredCarModel == 0)
        {
            iDesiredCarModel = -1;
        }
        else if (iDesiredCarModel == 1)
        {
            iDesiredCarModel = 415;
        }
        const int iDrivingStyle = ScriptParams[5];
        CTask *pTask = new CTaskComplexDrivePointRoute(pVehicle, CTaskComplexFollowPointRoute::ms_pointRoute,
                                                       fCruiseSpeed, iMode, iDesiredCarModel, -1.0f, iDrivingStyle);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 2024:
    {
        CollectParameters(3);
        const int iRelationshipType = ScriptParams[0];
        const int iPedType = ScriptParams[1];
        const int iAcquaintancePedType = ScriptParams[2];
        const uint32 nFlags = CPedType::GetPedTypeAcquaintances(iRelationshipType, iPedType);
        UpdateCompareFlag((nFlags & CPedType::GetPedFlag(iAcquaintancePedType)) != 0);
        return 0;
    }
    case 2025:
        return 0;
    case 2026:
        return 0;
    case 2027:
        return 0;
    case 2028:
        return 0;
    case 2029:
        return 0;
    case 2030:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pVehicle->m_nVehicleFlags.bAlwaysSkidMarks = true;
        }
        else
        {
            pVehicle->m_nVehicleFlags.bAlwaysSkidMarks = false;
        }
        return 0;
    case 2031:
    {
        CollectParameters(3);
        const CVector tempVec(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);
        ScriptParams[0] = CTheZones::GetLevelFromPosition(&tempVec);
        StoreParameters(1);
        return 0;
    }
    case 2032:
    {
        int32 i;
        CollectParameters(5);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }
        TempCoors = CVector(NewX, NewY, NewZ);
        fRadius = *(float *)&ScriptParams[3];
        ModelIndex = ScriptParams[4];
        if (ModelIndex < 0)
        {
            ModelIndex = -ModelIndex;
            ModelIndex = CTheScripts::UsedObjectArray[ModelIndex].Index;
        }
        LatestCmpFlagResult = FALSE;
        CObjectPool &ObjPool = CPools::GetObjectPool();
        CObject *pObject;
        i = ObjPool.GetSize();
        while (i--)
        {
            pObject = ObjPool.GetSlot(i);
            if (pObject && pObject->m_nObjectFlags.bHasBeenShattered && pObject->GetModelIndex() == ModelIndex)
            {
                vecDiff = TempCoors - pObject->GetPosition();
                if (vecDiff.Magnitude() <= fRadius)
                {
                    LatestCmpFlagResult = TRUE;
                    break;
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    }
    case 2033:
        CollectParameters(1);
        LatestCmpFlagResult = FALSE;
        pPlayer = &CWorld::Players[ScriptParams[0]];
        if (pPlayer->pPed->m_nPedFlags.bInVehicle)
        {
            if (pPlayer->pPed->m_pMyVehicle->GetVehicleAppearance() == 2)
            {
                if (pPlayer->nBikeRearWheelCounter)
                {
                    LatestCmpFlagResult = TRUE;
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2034:
        CollectParameters(1);
        LatestCmpFlagResult = FALSE;
        pPlayer = &CWorld::Players[ScriptParams[0]];
        if (pPlayer->pPed->m_nPedFlags.bInVehicle)
        {
            if (pPlayer->pPed->m_pMyVehicle->GetVehicleAppearance() == 2)
            {
                if (pPlayer->nBikeFrontWheelCounter)
                {
                    LatestCmpFlagResult = TRUE;
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2035:
        CollectParameters(4);
        TempCoors.x = *(float *)&ScriptParams[1];
        TempCoors.y = *(float *)&ScriptParams[2];
        TempCoors.z = *(float *)&ScriptParams[3];
        ActualIndex = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 3);
        if (ActualIndex >= 0)
        {
            if (CTheScripts::ScriptCheckpointArray[ActualIndex].pCheckpoint)
            {
                CCheckpoints::UpdatePos(CTheScripts::ScriptCheckpointArray[ActualIndex].pCheckpoint->m_nIdentifier,
                                        TempCoors);
            }
        }
        return 0;
    case 2036:
        return 0;
    case 2037:
        CollectParameters(5);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (pVehicle->m_nSpecialColModel < 0)
        {
            pVehicle->GetSpecialColModel();
        }
        if (pVehicle->m_nSpecialColModel >= 0)
        {
            CVehicle::m_aSpecialHydraulicData[pVehicle->m_nSpecialColModel].aScriptControl[0] =
                *(float *)&ScriptParams[1];
            CVehicle::m_aSpecialHydraulicData[pVehicle->m_nSpecialColModel].aScriptControl[1] =
                *(float *)&ScriptParams[2];
            CVehicle::m_aSpecialHydraulicData[pVehicle->m_nSpecialColModel].aScriptControl[2] =
                *(float *)&ScriptParams[3];
            CVehicle::m_aSpecialHydraulicData[pVehicle->m_nSpecialColModel].aScriptControl[3] =
                *(float *)&ScriptParams[4];
        }
        return 0;
    case 2038:
    {
        CollectParameters(1);
        const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 8);
        if (iGroupID >= 0 && iGroupID < 8)
        {
            const int iHasLeader = CPedGroups::ms_groups[iGroupID].GetGroupMembership()->GetLeader() ? 1 : 0;
            const int iNoOfFollowers =
                CPedGroups::ms_groups[iGroupID].GetGroupMembership()->CountMembersExcludingLeader();
            ScriptParams[0] = iHasLeader;
            ScriptParams[1] = iNoOfFollowers;
        }
        else
        {
            ScriptParams[0] = 0;
            ScriptParams[1] = 0;
        }
        StoreParameters(2);
        return 0;
    }
    case 2039:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            if (pObj->m_nStoredCollisionDamageEffect)
            {
                pObj->m_nCollisionDamageEffect = pObj->m_nStoredCollisionDamageEffect;
                pObj->m_nStoredCollisionDamageEffect = 0;
            }
        }
        else
        {
            if (pObj->m_nCollisionDamageEffect)
            {
                pObj->m_nStoredCollisionDamageEffect = pObj->m_nCollisionDamageEffect;
                pObj->m_nCollisionDamageEffect = 0;
            }
        }
        return 0;
    case 2040:
        CollectParameters(3);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        pSecondVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[1]);
        CCarAI::TellCarToFollowOtherCar(pVehicle, pSecondVehicle, *(float *)&ScriptParams[2]);
        return 0;
    case 2041:
        CRopes::GetPlayerToControlQuarryCrane();
        return 0;
    case 2042:
        CRopes::GetPlayerToControlLasVegasCrane();
        CWaterLevel::ScriptWaterFogToggle(false);
        return 0;
    case 2043:
        ReadTextLabelFromScript(TextLabel, 8);
        CollectParameters(1);
        if (ScriptParams[0])
        {
            CEntryExitManager::SetEnabledByName(TextLabel, true);
        }
        else
        {
            CEntryExitManager::SetEnabledByName(TextLabel, false);
        }
        return 0;
    case 2044:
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
            temp_float = *(float *)&ScriptParams[0];
            temp_int = (Int32)temp_float;
            fraction = temp_float - temp_int;
            fraction_int = (Int32)(fraction * CMaths::Pow(10.0f, ScriptParams[1]));
            strncpy(CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextLabel,
                    TextLabel, 8);
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert1 = temp_int;
            CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].NumberToInsert2 = fraction_int;
            CTheScripts::NumberOfIntroTextLinesThisFrame++;
        }
        return 0;
    case 2045:
    {
        CollectParameters(1);
        const int iGroupID = CTheScripts::GetActualScriptThingIndex(ScriptParams[0], 8);
        UpdateCompareFlag(iGroupID >= 0 && iGroupID < 8);
        return 0;
    }
    case 2046:
        CollectParameters(3);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nExtraMeleeCombo != ScriptParams[1])
        {
            pPed->m_nExtraMeleeCombo = ScriptParams[1];
            pPed->m_nExtraMeleeComboFlags = 0;
        }
        switch (ScriptParams[2])
        {
        case 1:
            pPed->m_nExtraMeleeComboFlags = 0;
            break;
        case 2:
            pPed->m_nExtraMeleeComboFlags |= 0x1;
            break;
        case 3:
            pPed->m_nExtraMeleeComboFlags |= 0x2;
            break;
        case 4:
            pPed->m_nExtraMeleeComboFlags |= 0x4;
            break;
        case 5:
            pPed->m_nExtraMeleeComboFlags |= 0x8;
            break;
        case 6:
            pPed->m_nExtraMeleeComboFlags |= 0xf;
            break;
        }
        return 0;
    case 2047:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pVehicle->AddVehicleUpgrade(MI_HYDRAULICS);
        }
        else
        {
            pVehicle->RemoveVehicleUpgrade(MI_HYDRAULICS);
        }
        return 0;
    case 2048:
        UpdateCompareFlag(CGameLogic::IsCoopGameGoingOn());
        return 0;
    case 2049:
        *(float *)&ScriptParams[0] = TheCamera.Cams[TheCamera.ActiveCam].FOV;
        StoreParameters(1);
        return 0;
    case 2051:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pVehicle->GetVehicleType() == 0)
        {
            LatestCmpFlagResult = (pVehicle->hFlagsLocal >> 17) & 1;
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2052:
    {
        CollectParameters(6);
        const int iPedID = ScriptParams[0];
        const float x = *(float *)&ScriptParams[1];
        const float y = *(float *)&ScriptParams[2];
        const float z = *(float *)&ScriptParams[3];
        const float heading = *(float *)&ScriptParams[4] * PI / 180.0f;
        float speed = *(float *)&ScriptParams[5];
        if (speed < 0.0f)
        {
            speed = 0.1f;
        }
        ReadTextLabelFromScript(AnimName, 24);
        ReadTextLabelFromScript(AnimGroupName, 16);
        CollectParameters(6);
        const float fBlendDelta = *(float *)&ScriptParams[0];
        const int iTime = ScriptParams[5];
        Int32 flags = 0x10;
        if (ScriptParams[1] || iTime > 0)
        {
            flags |= 0x2;
        }
        if (ScriptParams[2])
        {
            flags |= 0x40;
        }
        if (ScriptParams[3])
        {
            flags |= 0x80;
        }
        if (ScriptParams[4] == 0)
        {
            flags |= 0x8;
        }
        bool bRunInSequence = false;
        if (CTaskSequences::ms_iActiveSequence > -1)
        {
            bRunInSequence = true;
        }
        CVector v(x, y, z);
        CTaskComplexSequence *pTask = new CTaskComplexSequence;
        pTask->AddTask(new CTaskComplexGoToPointAndStandStill(
            4, v, CTaskComplexGoToPointAndStandStill::ms_fTargetRadius,
            CTaskComplexGoToPointAndStandStill::ms_fSlowDownDistance, false, false));
        if (iTime > 0)
        {
            pTask->AddTask(new CTaskSimpleSlideToCoord(v, heading, speed, AnimName, AnimGroupName, flags, fBlendDelta,
                                                       bRunInSequence, iTime));
        }
        else
        {
            pTask->AddTask(new CTaskSimpleSlideToCoord(v, heading, speed, AnimName, AnimGroupName, flags, fBlendDelta,
                                                       bRunInSequence, -1));
        }
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 2053:
        return 0;
    case 2054:
        CollectParameters(1);
        ScriptParams[0] = CDarkel::FindTotalPedsKilledByPlayer(ScriptParams[0]);
        StoreParameters(1);
        return 0;
    case 2055:
        return 0;
    case 2056:
        return 0;
    case 2057:
        return 0;
    case 2058:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        TempCoors = pObj->FindTriggerPointCoors(ScriptParams[1]);
        ScriptParams[0] = *(Int32 *)&TempCoors.x;
        ScriptParams[1] = *(Int32 *)&TempCoors.y;
        ScriptParams[2] = *(Int32 *)&TempCoors.z;
        StoreParameters(3);
        return 0;
    case 2059:
        ReadTextLabelFromScript(LongTextLabel, 16);
        return 0;
    case 2060:
        return 0;
    case 2061:
        return 0;
    case 2062:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];
        pPed = CPools::GetPedPool().GetAt(iPedID);
        const int iEventType = pPed->GetPedIntelligence()->m_iHighestPriorityEventType;
        ScriptParams[0] = iEventType;
        StoreParameters(1);
        return 0;
    }
    case 2063:
        return 0;
    case 2064:
        CollectParameters(6);
        NewX = *(float *)&ScriptParams[0];
        NewY = *(float *)&ScriptParams[1];
        NewZ = *(float *)&ScriptParams[2];
        XComponent = *(float *)&ScriptParams[3];
        YComponent = *(float *)&ScriptParams[4];
        ZComponent = *(float *)&ScriptParams[5];
        MinX = MIN(NewX, XComponent);
        MaxX = MAX(NewX, XComponent);
        MinY = MIN(NewY, YComponent);
        MaxY = MAX(NewY, YComponent);
        MinZ = MIN(NewZ, ZComponent);
        MaxZ = MAX(NewZ, ZComponent);
        TempVec = ThePaths.FindParkingNodeInArea(MinX, MaxX, MinY, MaxY, MinZ, MaxZ);
        ScriptParams[0] = *(Int32 *)&TempVec.x;
        ScriptParams[1] = *(Int32 *)&TempVec.y;
        ScriptParams[2] = *(Int32 *)&TempVec.z;
        StoreParameters(3);
        return 0;
    case 2065:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (pPed->m_nPedFlags.bInVehicle)
        {
            pVehicle = pPed->m_pMyVehicle;
        }
        else
        {
            pTask = pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
            if (pTask == NULL)
            {
                pTask =
                    pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
            }
            if (pTask)
            {
                pVehicle = ((CTaskComplexEnterCar *)pTask)->GetTargetVehicle();
            }
            else
            {
                pVehicle = NULL;
            }
        }
        if (pVehicle)
        {
            ScriptParams[0] = CPools::GetVehiclePool().GetIndex(pVehicle);
        }
        else
        {
            ScriptParams[0] = -1;
        }
        StoreParameters(1);
        return 0;
    case 2066:
        PlayAnimScriptCommand(CurrCommand);
        return 0;
    case 2067:
        return 0;
    case 2068:
    {
        CollectParameters(16);
        CVector vStart(*(float *)&ScriptParams[0], *(float *)&ScriptParams[1], *(float *)&ScriptParams[2]);
        CVector vStartRadius(*(float *)&ScriptParams[3], *(float *)&ScriptParams[4], *(float *)&ScriptParams[5]);
        CBoundBox bbStartBox(vStart - vStartRadius, vStart + vStartRadius);
        CVector vEnd(*(float *)&ScriptParams[6], *(float *)&ScriptParams[7], *(float *)&ScriptParams[8]);
        CVector vEndRadius(*(float *)&ScriptParams[9], *(float *)&ScriptParams[10], *(float *)&ScriptParams[11]);
        CBoundBox bbEndBox(vEnd - vEndRadius, vEnd + vEndRadius);
        NewX = *(float *)&ScriptParams[12];
        NewY = *(float *)&ScriptParams[13];
        NewZ = *(float *)&ScriptParams[14];
        CStuntJumpManager::AddOne(bbStartBox, bbEndBox, CVector(NewX, NewY, NewZ), ScriptParams[15]);
        return 0;
    }
    case 2069:
        CollectParameters(4);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        NewX = *(float *)&ScriptParams[1];
        NewY = *(float *)&ScriptParams[2];
        NewZ = *(float *)&ScriptParams[3];
        if (NewZ <= -100.0f)
        {
            NewZ = CWorld::FindGroundZForCoord(NewX, NewY);
        }
        pObj->SetMoveSpeed((CVector(NewX, NewY, NewZ) - pObj->GetPosition()) / CTimer::GetTimeStep());
        if (pObj->m_vecMoveSpeed.x < -1.0f)
        {
            pObj->m_vecMoveSpeed.x = -1.0f;
        }
        else if (pObj->m_vecMoveSpeed.x > 1.0f)
        {
            pObj->m_vecMoveSpeed.x = 1.0f;
        }
        if (pObj->m_vecMoveSpeed.y < -1.0f)
        {
            pObj->m_vecMoveSpeed.y = -1.0f;
        }
        else if (pObj->m_vecMoveSpeed.y > 1.0f)
        {
            pObj->m_vecMoveSpeed.y = 1.0f;
        }
        if (pObj->m_vecMoveSpeed.z < -1.0f)
        {
            pObj->m_vecMoveSpeed.z = -1.0f;
        }
        else if (pObj->m_vecMoveSpeed.z > 1.0f)
        {
            pObj->m_vecMoveSpeed.z = 1.0f;
        }
        MarkSurroundingEntitiesForCollisionWithTrain(CVector(NewX, NewY, NewZ), 25.0f, pObj, false);
        pObj->Teleport(CVector(NewX, NewY, NewZ), false);
        CTheScripts::ClearSpaceForMissionEntity(CVector(NewX, NewY, NewZ), pObj);
        return 0;
    case 2070:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pPed->SetKindaStayInSamePlaceFlag(true);
        }
        else
        {
            pPed->SetKindaStayInSamePlaceFlag(false);
        }
        return 0;
    case 2071:
    {
        CollectParameters(3);
        const int iPedID = ScriptParams[0];
        const int iMoveState = ScriptParams[1];
        const int iMode = ScriptParams[2];
        CTask *pTask = new CTaskComplexFollowPatrolRoute(iMoveState, CTaskComplexFollowPatrolRoute::ms_patrolRoute,
                                                         iMode, CTaskComplexFollowPatrolRoute::ms_fTargetRadius,
                                                         CTaskComplexFollowPatrolRoute::ms_fSlowDownDistance);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 2072:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = TRUE;
        if (!pPed->m_nPedFlags.bIsInTheAir)
        {
            LatestCmpFlagResult = FALSE;
            if (!pPed->m_nPedFlags.bIsStanding &&
                (pPed->m_nPedFlags.bKnockedUpIntoAir || pPed->m_nPedFlags.bKnockedOffBike))
            {
                if (pPed->GetPedIntelligence()->GetTaskActiveSimplest() &&
                    pPed->GetPedIntelligence()->GetTaskActiveSimplest()->GetTaskType() == CTaskTypes::TASK_SIMPLE_FALL)
                {
                    LatestCmpFlagResult = TRUE;
                }
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    case 2073:
        CollectParameters(1);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        TempCoors = pPed->GetPosition();
        temp_float = CWorld::FindGroundZFor3DCoord(TempCoors.x, TempCoors.y, TempCoors.z, NULL, NULL);
        temp_float = TempCoors.z - temp_float;
        *(float *)&ScriptParams[0] = temp_float;
        StoreParameters(1);
        return 0;
    case 2074:
        CollectParameters(2);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pPed->m_nWeaponSkill = ScriptParams[1];
        return 0;
    case 2075:
        return 0;
    case 2076:
        CollectParameters(5);
        tempRGBA = CRGBA(ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4]);
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextDropShadowColour = tempRGBA;
        CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].ScriptTextEdge = ScriptParams[0];
        return 0;
    case 2077:
        CollectParameters(2);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        if (ScriptParams[1])
        {
            pVehicle->m_nVehicleFlags.bEngineBroken = TRUE;
            pVehicle->m_nVehicleFlags.bEngineOn = FALSE;
        }
        else
        {
            pVehicle->m_nVehicleFlags.bEngineBroken = FALSE;
        }
        return 0;
    case 2078:
        CollectParameters(1);
        UpdateCompareFlag(CModelInfo::IsBoatModel(ScriptParams[0]) != FALSE);
        return 0;
    case 2079:
        CollectParameters(1);
        UpdateCompareFlag(CModelInfo::IsPlaneModel(ScriptParams[0]) != FALSE);
        return 0;
    case 2080:
        CollectParameters(1);
        UpdateCompareFlag(CModelInfo::IsHeliModel(ScriptParams[0]) != FALSE);
        return 0;
    case 2081:
        return 0;
    case 2082:
        CollectParameters(1);
        if (ScriptParams[0])
        {
            TheCamera.m_bDisableFirstPersonInCar = FALSE;
        }
        else
        {
            TheCamera.m_bDisableFirstPersonInCar = TRUE;
            TheCamera.m_nCarZoom = 2;
        }
        return 0;
    case 2083:
        CollectParameters(4);
        pPed = CPools::GetPedPool().GetAt(ScriptParams[0]);
        pSecondPed = CPools::GetPedPool().GetAt(ScriptParams[1]);
        temp_float = *(float *)&ScriptParams[2];
        pTask = new CTaskComplexPartnerGreet((char *)"COMMAND_TASK_GREET_PARTNER", pSecondPed, true, temp_float,
                                             ScriptParams[3], CVector(0.0f, 0.0f, 0.0f));
        GivePedScriptedTask(ScriptParams[0], pTask, CurrCommand);
        pTask2 = new CTaskComplexPartnerGreet((char *)"COMMAND_TASK_GREET_PARTNER", pPed, false, temp_float,
                                              ScriptParams[3], CVector(0.0f, 0.0f, 0.0f));
        GivePedScriptedTask(ScriptParams[1], pTask2, CurrCommand);
        return 0;
    case 2084:
        return 0;
    case 2085:
        CollectParameters(1);
        pVehicle = CPools::GetVehiclePool().GetAt(ScriptParams[0]);
        switch (pVehicle->GetVehicleType())
        {
        case 3:
            ((CAutomobile *)pVehicle)->m_aWheelAngularVelocity[1] = 0.22f;
            break;
        case 4:
            ((CPlane *)pVehicle)->m_fEngineSpeed = 0.18f;
            break;
        }
        return 0;
    case 2086:
        CollectParameters(1);
        CTheScripts::bDisplayHud = (ScriptParams[0] != 0);
        return 0;
    case 2087:
        CollectParameters(2);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        pSecondObj = CPools::GetObjectPool().GetAt(ScriptParams[1]);
        CTheScripts::ScriptConnectLodsFunction(ScriptParams[0], ScriptParams[1]);
        CTheScripts::AddToListOfConnectedLodObjects(pObj, pSecondObj);
        return 0;
    case 2088:
        CollectParameters(1);
        gFireManager.m_nMaxGenerationsAllowed = ScriptParams[0];
        return 0;
    case 2089:
    {
        CollectParameters(1);
        const int iPedID = ScriptParams[0];
        ReadTextLabelFromScript(AnimName, 24);
        ReadTextLabelFromScript(AnimGroupName, 16);
        CollectParameters(2);
        const float fBlendDelta = *(float *)&ScriptParams[0];
        Int32 flags = 0x10;
        if (ScriptParams[1])
        {
            flags |= 0xc0;
        }
        pTask = new CTaskSimpleDie(AnimName, AnimGroupName, flags, fBlendDelta, 1.0f);
        GivePedScriptedTask(iPedID, pTask, CurrCommand);
        return 0;
    }
    case 2090:
        CollectParameters(2);
        CPad::GetPad(ScriptParams[0])->bDisablePlayerDuck = (ScriptParams[1] == 0);
        return 0;
    case 2096:
        CollectParameters(6);
        MinX = *(float *)&ScriptParams[0];
        MinY = *(float *)&ScriptParams[1];
        MinZ = *(float *)&ScriptParams[2];
        MaxX = *(float *)&ScriptParams[3];
        MaxY = *(float *)&ScriptParams[4];
        MaxZ = *(float *)&ScriptParams[5];
        CWorld::SnookerTableMax = CVector(MaxX, MaxY, MaxZ);
        CWorld::SnookerTableMin = CVector(MinX, MinY, MinZ);
        return 0;
    case 2097:
        UpdateCompareFlag(FALSE);
        return 0;
    case 2098:
        return 0;
    case 2099:
        CollectParameters(1);
        pObj = CPools::GetObjectPool().GetAt(ScriptParams[0]);
        LatestCmpFlagResult = FALSE;
        if (pObj)
        {
            if (pObj->m_nObjectFlags.bHasBeenPhotographed)
            {
                pObj->m_nObjectFlags.bHasBeenPhotographed = FALSE;
                LatestCmpFlagResult = TRUE;
            }
        }
        UpdateCompareFlag(LatestCmpFlagResult);
        return 0;
    }
    return -1;
}

// not decompiled yet
Int8 CRunningScript::ProcessCommands2100To2199(Int32 CurrCommand)
{
    return -1;
}
