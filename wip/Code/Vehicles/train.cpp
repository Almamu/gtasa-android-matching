// Work in progress: 50 of the unit's 53 functions (both constructors counted) are drafted and 42 match
// (tools/funcdiff.py on the compiled draft). Not drafted yet: CTrain::ProcessControl (5588 bytes),
// CTrain::DoTrainGenerationAndRemoval (2888) and CTrain::AddNearbyPedAsRandomPassenger (1112).
// Drafted, not matching:
// - CTrain::CTrain: 604 bytes against 612. The original hoists CTimer::m_snTimeInMilliseconds' GOT load above the
//   second GetRandomNumber() (zero lives in fp, one more callee-saved register), and SetUsesCollision is a 64-bit
//   read-modify-write (ldr/ldr/strd) where ours narrows it to 32 bits.
// - ReadAndInterpretTrackFile: 676 against 680. The `TrackType == 0` test is a cmp/bne in the original, a cbnz in
//   ours, and Node/NumStations get each other's registers (r10/r11).
// - CreateMissionTrain: 908 against 920. The original computes !bIsMissionTrain and the flag bits once before the
//   loop and lays the engine block (bEngine, *ppEngine) out right after the loop head; ours reloads them in the loop
//   and also loads m_nVehicleFlags' second word. A do-while and the line table's statement order didn't change it.
// - FindPositionOnTrackFromCoors: 1044 against 1076, a first draft. Which branch sets the lighting (the one where
//   the train is more than 3 units from the segment) is read from the branch layout and may be wrong.
// - FindClosestTrackNode: the original's size; in the if-converted update the ClosestNode move comes before the
//   ClosestDist one in the original. No statement order changed it.
// - FindMaximumSpeedToStopAtStations: the original's size; constant loads are scheduled differently and the +-40
//   select's condition is inverted.
// - SetNewTrainPosition: its tail call to FindPositionOnTrackFromCoors is a b.w in the original, where the callee is
//   further away; this should follow once DoTrainGenerationAndRemoval is drafted.
#include "train.h"
#include "handlingMgr.h"
#include "Heli.h"
#include "../Collision/ColPoint.h"
#include "../Collision/ColTriangle.h"
#include "../Core/Debug.h"
#include "../Core/General.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/fileMgr.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/ClumpModelInfo.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Core/ModelIndices.h"
#include "../Core/Pools.h"
#include "../Core/Stats.h"
#include "../Core/player.h"
#include "../Core/zones.h"
#include "../Control/gamelogic.h"
#include "../Pipes/MBR/CustomBuildingDNPipeline.h"
#include "../Renderer/Streaming.h"
#include "../Event/EventGroup.h"
#include "../Event/Events.h"
#include "../Peds/Ped.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/population.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskTypes.h"
#include <stdio.h>
#include <string.h>

bool CTrain::bHelpToSetStations;
bool CTrain::bDisableRandomTrains;
Int32 CTrain::GenTrain_Status;
Int32 CTrain::GenTrain_GenerationNode;
bool CTrain::GenTrain_Direction;
UInt32 CTrain::GenTrain_TrainConfig;
Int32 CTrain::GenTrain_Track;

Int32 NumTrackNodes[4];
CTrainNode *pTrackNodes[4];
float StationDist[6];
static float TotalLengthOfTrack[4];

void TrainHitStuff(CPtrList &list, CEntity *pException);

uint8 CTrainNode::GetLightingFromCollision()
{
    // FAKEMATCH (#544): the DWARF lists TestColPoint, TestEntity, TestCoors; only the reverse gives the original's stack
    // layout (the same as in IsInTunnel)
    uint8 ReturnValue;
    CVector TestCoors;
    CColPoint TestColPoint;
    CEntity *TestEntity;

    if (bLightingHasBeenCalculated)
        return lighting;

    TestCoors.x = CoorX / 8.0f;
    TestCoors.y = CoorY / 8.0f;
    TestCoors.z = CoorZ / 8.0f + 1.0f;
    if (CWorld::ProcessVerticalLine(TestCoors, -1000.0f, TestColPoint, TestEntity, true, false, false, false, false,
                                    false, NULL))
    {
        ReturnValue = TestColPoint.GetLightingB();
        lighting = ReturnValue;
        bLightingHasBeenCalculated = true;
    }
    else
        ReturnValue = 72;
    return ReturnValue;
}

CTrain::CTrain(int nModelIndex, UInt8 CreatedBy)
    : CVehicle(CreatedBy)
{
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(nModelIndex);

    m_baseVehicleType = VEHICLE_TYPE_TRAIN;
    m_vehicleType = VEHICLE_TYPE_TRAIN;

    int32 nHandlingIndex = pModelInfo->GetHandlingId();

    pHandling = mod_HandlingManager.GetPointer(nHandlingIndex);

    hFlagsLocal = pHandling->hFlags;

    CTrain::SetModelIndex(nModelIndex);

    if (GetModelIndex() == 570)
    {
        Door[2].Init(1.25f, 0.25f, 4, 2, 16);
        Door[3].Init(1.25f, 0.25f, 4, 2, 16);
    }
    else
    {
        Door[2].Init(-PI * 0.4f, 0.0f, 4, 2, 16);
        Door[3].Init(PI * 0.4f, 0.0f, 4, 2, 16);
    }

    m_nTrainFlags.bDoorsReady = true;
    m_nTrainFlags.bAtStation = false;
    m_nTrainFlags.bPassengersCanBoard = false;
    m_nTrainFlags.bMissionTrain = false;
    m_nTrainFlags.bStopForStations = true;
    m_nTrainFlags.bDerailed = false;
    m_nTrainFlags.bIsForcedToSlowDown = true;
    m_nTrainFlags.bHasPassengerCarriages = false;

    m_PassengersMode = 0;
    m_NumPassengersOnTrain = CGeneral::GetRandomNumber() & 3;
    m_NumPassengersToBoard = (CGeneral::GetRandomNumber() & 3) + 1;
    m_pRandomPedForTrain = NULL;
    SetUsesCollision(true);
    m_nMaxPassengers = 5;
    m_nDoorTimer = CTimer::GetTimeInMilliseconds();
    DoorState = 0;
    TrainType = 0;
    PositionOnTrack = 0.0f;
    LinearSpeed = 0.0f;

    m_StopAtStationTimer = 0;
    m_nPhysicalFlags.bDontProcessCollisionOurSelves = true;

    pModelInfo->ChooseVehicleColour(m_colour1, m_colour2, m_colour3, m_colour4, 1);

    m_fMass = pHandling->fMass;
    m_fTurnMass = pHandling->fTurnMass;
    m_vecCOM = pHandling->CentreOfMass;
    m_fElasticity = 0.05f;
    m_fBuoyancyConstant = pHandling->fBuoyancyConstant;

    if (pHandling->fDragCoeff > 0.01f)
        m_fAirResistance = pHandling->fDragCoeff * 0.5f / 1000.0f;
    else
        m_fAirResistance = pHandling->fDragCoeff;

    m_nPhysicalFlags.bInfiniteMass = true;
    m_nPhysicalFlags.bInfiniteMassFixed = false;

    m_nFlags.bTunnelTransition = true;

    pLinkedToForward = NULL;
    pLinkedToBackward = NULL;

    AutoPilot.ActualSpeed = 0.0f;
    AutoPilot.CruiseSpeed = 0;
    SetStatus(STATUS_TRAIN_MOVING);

    m_VehicleAudioEntity.Initialise(this);
}

CTrain::~CTrain()
{
    m_VehicleAudioEntity.Terminate();
}

void CTrain::SetModelIndex(uint32 index)
{
    CVehicle::SetModelIndex(index);

    for (int32 i = 0; i < 17; i++)
        m_aTrainNodes[i] = NULL;
    CClumpModelInfo::FillFrameArray((RpClump *)m_pRwObject, m_aTrainNodes);
}

bool CTrain::IsInTunnel()
{
    // FAKEMATCH (#544): the DWARF lists TestEntity before TestColPoint; only the reverse gives the original's stack layout
    CColPoint TestColPoint;
    CEntity *TestEntity;

    return CWorld::ProcessVerticalLine(GetPosition(), GetPosition().z + 100.0f, TestColPoint, TestEntity, true, false,
                                       false, false, false, false, NULL);
}

void CTrain::PreRender()
{
    CVehicle::PreRender();

    if (m_nTrainFlags.bEngine)
    {
        if (GetModelIndex() == 449)
            DoVehicleLights(GetMatrix(), 5);
        else
            DoVehicleLights(GetMatrix(), 37);
    }
    else if (m_nTrainFlags.bCaboose)
        DoVehicleLights(GetMatrix(), 21);
}

void CTrain::Render()
{
    CVehicle::Render();
}

void CTrain::ReadAndInterpretTrackFile(char *pFileName, CTrainNode **ppTrackNodes, Int32 *pNumTrackNodes,
                                       float *pTotalLengthOfTrack, Int32 TrackType)
{
    Int32 nFileSize;
    Int32 NumStations, Node;
    float RunningLength, Length;
    Int32 C;
    int32 pos, fpos;
    bool bFreshFile, bProcessed;
    UInt8 *pFileBuffer;

    NumStations = 0;
    if (*ppTrackNodes == NULL)
    {
        pFileBuffer = new UInt8[46384];
        CFileMgr::LoadFile(pFileName, pFileBuffer, 46384, "rb");

        fpos = 0;
        pos = 0;
        while (pFileBuffer[fpos] != '\n')
            gString[pos++] = pFileBuffer[fpos++];
        gString[pos] = 0;
        fpos++;

        if (strcmp(gString, "processed") == 0)
        {
            pos = 0;
            while (pFileBuffer[fpos] != '\n')
                gString[pos++] = pFileBuffer[fpos++];
            gString[pos] = 0;
            fpos++;
        }

        sscanf(gString, "%d", pNumTrackNodes);
        *ppTrackNodes = new CTrainNode[*pNumTrackNodes];

        for (Node = 0; Node < *pNumTrackNodes; Node++)
        {
            float X, Y, Z;
            Int32 Station;

            pos = 0;
            while (pFileBuffer[fpos] != '\n')
                gString[pos++] = pFileBuffer[fpos++];
            fpos++;

            sscanf(gString, "%f %f %f %d", &X, &Y, &Z, &Station);
            (*ppTrackNodes)[Node].SetCoorsX(X);
            (*ppTrackNodes)[Node].SetCoorsY(Y);
            (*ppTrackNodes)[Node].SetCoorsZ(Z);
            if (TrackType == 0 && Station)
            {
                aStationCoors[NumStations++] = CVector(X, Y, Z);
            }
        }
        delete[] pFileBuffer;
    }

    RunningLength = 0.0f;
    for (Node = 0; Node < *pNumTrackNodes; Node++)
    {
        (*ppTrackNodes)[Node].SetLengthFromStart(RunningLength);
        C = (Node + 1) % *pNumTrackNodes;
        Length = CMaths::Sqrt(((*ppTrackNodes)[Node].GetCoorsX() - (*ppTrackNodes)[C].GetCoorsX()) *
                                  ((*ppTrackNodes)[Node].GetCoorsX() - (*ppTrackNodes)[C].GetCoorsX()) +
                              ((*ppTrackNodes)[Node].GetCoorsY() - (*ppTrackNodes)[C].GetCoorsY()) *
                                  ((*ppTrackNodes)[Node].GetCoorsY() - (*ppTrackNodes)[C].GetCoorsY()));
        RunningLength += Length;
    }
    *pTotalLengthOfTrack = RunningLength;
}

void CTrain::InitTrains()
{
    bDisableRandomTrains = false;
    GenTrain_Status = 0;

    if (pTrackNodes[0] == NULL)
        ReadAndInterpretTrackFile("data\\paths\\tracks.dat", &pTrackNodes[0], &NumTrackNodes[0], &TotalLengthOfTrack[0],
                                  0);
    if (pTrackNodes[1] == NULL)
        ReadAndInterpretTrackFile("data\\paths\\tracks3.dat", &pTrackNodes[1], &NumTrackNodes[1],
                                  &TotalLengthOfTrack[1], 1);
    if (pTrackNodes[2] == NULL)
        ReadAndInterpretTrackFile("data\\paths\\tracks2.dat", &pTrackNodes[2], &NumTrackNodes[2],
                                  &TotalLengthOfTrack[2], 2);
    if (pTrackNodes[3] == NULL)
        ReadAndInterpretTrackFile("data\\paths\\tracks4.dat", &pTrackNodes[3], &NumTrackNodes[3],
                                  &TotalLengthOfTrack[3], 3);

    for (Int32 St = 0; St < 6; St++)
    {
        Int32 Temp;
        Int32 StationNode = FindClosestTrackNode(aStationCoors[St], &Temp);
        StationDist[St] = pTrackNodes[0][StationNode].GetLengthFromStart();
    }
}

void CTrain::Shutdown()
{
    for (Int32 C = 0; C < 4; C++)
    {
        delete[] pTrackNodes[C];
        pTrackNodes[C] = NULL;
    }
}

void CTrain::UpdateTrains()
{
}

void ProcessTrainAnnouncements()
{
}

void PlayAnnouncement(UInt8 Event, UInt8 iStation)
{
}

Int32 CTrain::FindClosestTrackNode(CVector Coors, Int32 *pTrackType)
{
    float ClosestDist = 99999.9f;
    Int32 TestNode;
    float Dist;
    Int32 ClosestNode;

    for (Int32 TrackType = 0; TrackType < 4; TrackType++)
    {
        for (TestNode = 0; TestNode < NumTrackNodes[TrackType]; TestNode++)
        {
            Dist = (Coors - pTrackNodes[TrackType][TestNode].GetCoors()).Magnitude();
            if (Dist < ClosestDist)
            {
                ClosestNode = TestNode;
                *pTrackType = TrackType;
                ClosestDist = Dist;
            }
        }
    }
    return ClosestNode;
}

float CTrain::GetDooorAngleOpenRatio(uint32 iDoorIndex) const
{
    float f;

    switch (iDoorIndex)
    {
    case 10:
        f = GetDooorAngleOpenRatio(FRONT_LEFT_DOOR);
        break;
    case 8:
        f = GetDooorAngleOpenRatio(FRONT_RIGHT_DOOR);
        break;
    case 11:
        f = GetDooorAngleOpenRatio(REAR_LEFT_DOOR);
        break;
    case 9:
        f = GetDooorAngleOpenRatio(REAR_RIGHT_DOOR);
        break;
    default:
        f = 0.0f;
        break;
    }
    return f;
}

float CTrain::GetDooorAngleOpenRatio(const eDoors DoorId) const
{
    return Door[DoorId].GetAngleOpenRatio();
}

void CTrain::OpenDoor(CPed *pPed, int32 index, eDoors DoorID, float timeRatio, bool bPlaySoundSample)
{
    if (DoorID != FRONT_LEFT_DOOR && DoorID != FRONT_RIGHT_DOOR)
        return;

    if (m_aTrainNodes[DoorID == FRONT_LEFT_DOOR ? 1 : 2] == NULL)
        return;

    CMatrix matrix(RwFrameGetMatrix(m_aTrainNodes[DoorID == FRONT_LEFT_DOOR ? 1 : 2]), false);
    CVector posn = matrix.GetTranslate();
    float orien[3] = {0.0f, 0.0f, 0.0f};
    bool bClosedAtStart = Door[DoorID].IsClosed();

    if (bClosedAtStart)
    {
        RwFrameForAllObjects(m_aTrainNodes[DoorID == FRONT_LEFT_DOOR ? 1 : 2], CVehicleModelInfo::ClearAtomicFlagCB,
                             (void *)0x400);
        Door[DoorID].Open(timeRatio);
        if (Door[DoorID].RetDoorAngle() != Door[DoorID].RetAngleWhenClosed())
        {
            RwFrameForAllObjects(m_aTrainNodes[DoorID == FRONT_LEFT_DOOR ? 1 : 2], CVehicleModelInfo::SetAtomicFlagCB,
                                 (void *)0x400);
            if (pPed)
            {
                CEventSoundQuiet eventFootstepNoise(pPed, 60.0f, -1, CVector(0.0f, 0.0f, 0.0f));
                GetEventGlobalGroup()->Add(eventFootstepNoise, false);
            }
        }
    }
    else
    {
        Door[DoorID].Open(timeRatio);
        if (pPed && timeRatio == 0.0f)
        {
            CEventSoundQuiet eventFootstepNoise(pPed, 120.0f, -1, CVector(0.0f, 0.0f, 0.0f));
            GetEventGlobalGroup()->Add(eventFootstepNoise, false);
        }
    }

    if (GetModelIndex() == 570)
    {
        matrix.SetTranslate(posn.x,
                            Door[DoorID].RetAngleWhenClosed() +
                                (Door[DoorID].RetAngleWhenOpen() - Door[DoorID].RetAngleWhenClosed()) * timeRatio,
                            posn.z);
        matrix.UpdateRW();
    }
    else
    {
        orien[Door[DoorID].m_nAxis] = Door[DoorID].RetDoorAngle();
        matrix.SetRotate(orien[0], orien[1], orien[2]);
        matrix.Translate(posn);
        matrix.UpdateRW();
    }
}

void CTrain::FindCoorsFromPositionOnTrack(float Position, Int32 Track, CVector *pCoors)
{
    for (Int32 Node = 0; Node < NumTrackNodes[Track]; Node++)
    {
        Int32 NextNode = (Node + 1) % NumTrackNodes[Track];
        float Dist1 = Position - pTrackNodes[Track][Node].GetLengthFromStart();
        float Dist2 = pTrackNodes[Track][NextNode].GetLengthFromStart() - Position;
        if (Dist1 >= 0.0f && Dist2 >= 0.0f)
        {
            *pCoors = (pTrackNodes[Track][Node].GetCoors() * Dist2 + pTrackNodes[Track][NextNode].GetCoors() * Dist1) /
                      (Dist1 + Dist2);
            return;
        }
    }
}

void MarkSurroundingEntitiesForCollisionWithTrain(CVector CenterPoint, float Size, CEntity *pException,
                                                  bool bOnlyVehicles)
{
    float MinX, MaxX, MinY, MaxY;
    Int32 nTop, nRight, nBottom, nLeft;
    Int32 LoopY, LoopX;

    MinX = CenterPoint.x - Size;
    MaxX = CenterPoint.x + Size;
    MinY = CenterPoint.y - Size;
    MaxY = CenterPoint.y + Size;

    nLeft = MAX((Int32)CMaths::Floor(MinX / 50.0f + 60.0f), 0);
    nTop = MAX((Int32)CMaths::Floor(MinY / 50.0f + 60.0f), 0);
    nRight = MIN((Int32)CMaths::Floor(MaxX / 50.0f + 60.0f), 119);
    nBottom = MIN((Int32)CMaths::Floor(MaxY / 50.0f + 60.0f), 119);

    CWorld::AdvanceCurrentScanCode();

    for (LoopY = nTop; LoopY <= nBottom; LoopY++)
    {
        for (LoopX = nLeft; LoopX <= nRight; LoopX++)
        {
            CRepeatSector &sector = CWorld::GetRepeatSector(LoopX, LoopY);
            TrainHitStuff(sector.GetOverlapVehiclePtrList(), pException);
            if (!bOnlyVehicles)
            {
                TrainHitStuff(sector.GetOverlapPedPtrList(), pException);
                TrainHitStuff(sector.GetOverlapObjectPtrList(), pException);
            }
        }
    }
}

bool CTrain::FindMaximumSpeedToStopAtStations(float *pMaxSpeed)
{
    float MinDistToStation, DistToStation;

    *pMaxSpeed = 50.0f;
    if (TrainType != 0)
        return false;

    MinDistToStation = 10000.0f;
    for (Int32 Station = 0; Station < 6; Station++)
    {
        DistToStation = StationDist[Station] - PositionOnTrack + (m_nTrainFlags.bDirection ? 40.0f : -40.0f);
        while (DistToStation > TotalLengthOfTrack[0] * 0.5f)
            DistToStation -= TotalLengthOfTrack[0];
        while (DistToStation < -TotalLengthOfTrack[0] * 0.5f)
            DistToStation += TotalLengthOfTrack[0];

        if (m_nTrainFlags.bDirection)
        {
            if (DistToStation > 0.0f)
                MinDistToStation = MIN(DistToStation, MinDistToStation);
        }
        else
        {
            if (DistToStation < 0.0f)
                MinDistToStation = MIN(-DistToStation, MinDistToStation);
        }
    }

    if (MinDistToStation < 500.0f)
        *pMaxSpeed = (1.0f - (500.0f - MinDistToStation) / 500.0f) * 50.0f;
    else
        *pMaxSpeed = 100000.0f;

    return MinDistToStation < 5.0f;
}

Int32 CTrain::FindNumCarriagesPulled()
{
    CTrain *pTrain = this;
    Int32 Number = -1;

    do
    {
        Number++;
        pTrain = pTrain->pLinkedToBackward;
    } while (pTrain);
    return Number;
}

void TrainHitStuff(CPtrList &list, CEntity *pException)
{
    CPtrNode *pNode;
    CPhysical *pPhysical;

    pNode = list.GetHeadPtr();
    while (pNode)
    {
        pPhysical = (CPhysical *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();
        if (pPhysical != pException)
        {
            pPhysical->m_nPhysicalFlags.bTrainForceCol = true;
            if (pPhysical->GetIsTypeObject() && pPhysical->GetIsStatic() &&
                (pPhysical->GetModelIndex() == MI_OBJECTFORMAGNOCRANE1 ||
                 pPhysical->GetModelIndex() == MI_OBJECTFORMAGNOCRANE2 ||
                 pPhysical->GetModelIndex() == MI_OBJECTFORMAGNOCRANE3))
            {
                pPhysical->SetIsStatic(false);
                pPhysical->AddToMovingList();
                pPhysical->m_nNoOfStaticFrames = 0;
            }
        }
    }
}

void CTrain::OpenTrainDoor(float timeRatio)
{
}

void CTrain::AddPassenger(CPed *pPed)
{
}

void CTrain::RemovePassenger(CPed *pPed)
{
}

void CTrain::RemoveRandomPassenger()
{
    CPlayerPed *pPlayerPed = FindPlayerPed(-1);

    if (pPlayerPed->m_pMyVehicle == this)
        return;

    CTask *pTaskPlayer = pPlayerPed->GetPedIntelligence()->GetTaskPrimary();
    if (pTaskPlayer && (pTaskPlayer->GetTaskType() == CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER ||
                        pTaskPlayer->GetTaskType() == CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER))
    {
        CTaskComplexEnterCar *pTaskEnterCar = (CTaskComplexEnterCar *)pTaskPlayer;
        if (pTaskEnterCar->GetTargetVehicle() == this)
            return;
    }

    int iSide = FindSideStationIsOn();
    CPlayerPed *player = FindPlayerPed(-1);
    if (player->m_nPedFlags.bInVehicle && player->m_pMyVehicle == this)
    {
        if (iSide)
        {
            if (pDriver == player)
                return;
        }
        else if (pDriver != player)
            return;
    }

    if (m_NumPassengersOnTrain == 0)
        return;

    if (m_pRandomPedForTrain)
    {
        if (m_pRandomPedForTrain->m_nPedFlags.bInVehicle)
            return;
        m_pRandomPedForTrain->CleanUpOldReference((CEntity **)&m_pRandomPedForTrain);
        m_pRandomPedForTrain = NULL;
    }

    int iCarRating = CGeneral::GetRandomNumberInRange(0, 12);
    if (iCarRating == 12)
        iCarRating = 11;
    if ((CGeneral::GetRandomNumber() & 0xFFFF) < 100)
        iCarRating = 25;

    CPed *pPed = CPopulation::AddPedInCar(this, iSide == 0, iCarRating, 0, false, false);
    if (pPed)
    {
        pPed->m_nPedFlags.bJustGotOffTrain = true;
        m_pRandomPedForTrain = pPed;
        m_NumPassengersOnTrain--;
        pPed->RegisterReference((CEntity **)&m_pRandomPedForTrain);

        CTaskComplexLeaveCarAndWander *pTaskLeaveCarAndWander = new CTaskComplexLeaveCarAndWander(this, 0, 0, true);
        CPedIntelligence *pPedAI = pPed->GetPedIntelligence();
        pPedAI->AddTaskPrimary(pTaskLeaveCarAndWander, false);
    }
}

void CTrain::DisableRandomTrains(bool bDisable)
{
    bDisableRandomTrains = bDisable;
}

static const Int32 TrainConfigs[16][16] = {
    {537, 569, 569, 569, 569},
    {538, 570, 570},
    {538, 570, 570},
    {537, 569, 569, 569},
    {538, 570, 570},
    {538, 570, 570, 570},
    {537, 569, 569},
    {538, 570, 570},
    {449, 449},
    {449},
    {537, 569},
    {538, 570, 570},
    {537, 569, 569, 569, 537},
    {537, 569, 569, 569, 569, 569},
    {449},
    {538},
};

void CTrain::CreateMissionTrain(CVector StartCoors, bool bDirection, UInt32 TrainConfig, CTrain **ppEngine,
                                CTrain **ppLastCarriage, Int32 Node, Int32 TrackType, bool bIsMissionTrain)
{
    Int32 CarriageIndex;
    const Int32 *pTrainConfig;
    CTrain *pTrainsToBeAdded[16];
    UInt32 NumTrainsToBeAdded;
    float TrackDist;
    CTrain *pPreviousTrain, *pNewTrain;

    if (Node < 0)
        Node = FindClosestTrackNode(StartCoors, &TrackType);

    TrackDist = pTrackNodes[TrackType][Node].GetLengthFromStart();

    pPreviousTrain = NULL;
    NumTrainsToBeAdded = 0;
    pTrainConfig = TrainConfigs[TrainConfig];
    do
    {
        pNewTrain = new CTrain(*pTrainConfig, 4);
        pNewTrain->GetMatrix().SetTranslate(0.0f, 0.0f, 0.0f);
        pNewTrain->m_nVehicleFlags.bIsLocked = true;
        pNewTrain->CurrentNode = Node;
        pNewTrain->PositionOnTrack = TrackDist;
        pNewTrain->m_nTrainFlags.bMissionTrain = bIsMissionTrain;
        pNewTrain->m_nTrainFlags.bDirection = bDirection;
        pNewTrain->TrainType = TrackType;
        pNewTrain->SetStatus(STATUS_ABANDONED);
        if (bIsMissionTrain)
            pNewTrain->m_nTrainFlags.bStopForStations = false;

        if (bIsMissionTrain && pPreviousTrain == NULL)
        {
            pNewTrain->SetPosition(StartCoors);
            pNewTrain->FindPositionOnTrackFromCoors();
        }

        if (pPreviousTrain == NULL)
            pNewTrain->OffsetFromLeader = 0.0f;
        else
        {
            if (bDirection == true)
            {
                float Offset =
                    CModelInfo::GetModelInfo(pNewTrain->GetModelIndex())->GetColModel().GetBoundBox().m_vecMax.y -
                    CModelInfo::GetModelInfo(pNewTrain->GetModelIndex())->GetColModel().GetBoundBox().m_vecMin.y;
                pNewTrain->OffsetFromLeader = -Offset;
                TrackDist -= Offset;
            }
            else
            {
                float Offset =
                    CModelInfo::GetModelInfo(pPreviousTrain->GetModelIndex())->GetColModel().GetBoundBox().m_vecMax.y -
                    CModelInfo::GetModelInfo(pPreviousTrain->GetModelIndex())->GetColModel().GetBoundBox().m_vecMin.y;
                pNewTrain->OffsetFromLeader = Offset;
                TrackDist += Offset;
            }
        }

        pTrainsToBeAdded[NumTrainsToBeAdded++] = pNewTrain;

        if (pPreviousTrain == NULL)
        {
            pNewTrain->m_nTrainFlags.bEngine = true;
            if (ppEngine)
                *ppEngine = pNewTrain;
        }
        else
        {
            pNewTrain->m_nTrainFlags.bEngine = false;
            pNewTrain->m_nVehicleFlags.bHasBeenOwnedByPlayer = true;
            pPreviousTrain->m_nTrainFlags.bCaboose = false;
        }
        pNewTrain->m_nTrainFlags.bCaboose = true;
        if (ppLastCarriage)
            *ppLastCarriage = pNewTrain;

        pNewTrain->pLinkedToForward = pPreviousTrain;
        if (pPreviousTrain)
        {
            pPreviousTrain->RegisterReference((CEntity **)&pNewTrain->pLinkedToForward);
            pNewTrain->pLinkedToBackward = NULL;
            pPreviousTrain->pLinkedToBackward = pNewTrain;
            pNewTrain->RegisterReference((CEntity **)&pPreviousTrain->pLinkedToBackward);
        }
        else
            pNewTrain->pLinkedToBackward = NULL;

        pNewTrain->ProcessControl();
        pPreviousTrain = pNewTrain;
        pTrainConfig++;
    } while (*pTrainConfig);

    for (CarriageIndex = NumTrainsToBeAdded - 1; CarriageIndex >= 0; CarriageIndex--)
    {
        CWorld::Remove(pTrainsToBeAdded[CarriageIndex]);
        CWorld::Add(pTrainsToBeAdded[CarriageIndex]);
    }

    if ((*ppEngine)->GetModelIndex() != 449)
    {
        CPopulation::AddPedInCar(*ppEngine, true, -1, 0, false, false);
        if (*ppEngine && (*ppEngine)->pDriver)
            (*ppEngine)->pDriver->GetPedIntelligence()->SetPedDecisionMakerType(6);
    }

    bool bPassenger = false;
    CTrain *pHead;
    for (pHead = *ppEngine; pHead; pHead = pHead->pLinkedToBackward)
    {
        if (pHead->GetModelIndex() == 538)
        {
            bPassenger = true;
            break;
        }
    }
    for (pHead = *ppEngine; pHead; pHead = pHead->pLinkedToBackward)
        pHead->m_nTrainFlags.bHasPassengerCarriages = bPassenger;
}

void CTrain::RemoveMissionTrains()
{
    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    Int32 i;
    CVehicle *pVeh;

    i = VehiclePool.GetSize();
    while (i--)
    {
        pVeh = VehiclePool.GetSlot(i);
        if (pVeh && pVeh->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN && pVeh != FindPlayerVehicle(-1, false) &&
            ((CTrain *)pVeh)->m_nTrainFlags.bMissionTrain)
        {
            CWorld::Remove(pVeh);
            delete pVeh;
        }
    }
}

void CTrain::RemoveOneMissionTrain(CTrain *pEngine)
{
    CTrain *pThisCar, *pNextCar;

    if (pEngine == NULL)
        return;

    pThisCar = pEngine;
    while (pThisCar)
    {
        pNextCar = pThisCar->pLinkedToBackward;
        CWorld::Remove(pThisCar);
        delete pThisCar;
        pThisCar = pNextCar;
    }
}

void CTrain::RemoveAllTrains()
{
    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    Int32 i;
    CVehicle *pVeh;

    i = VehiclePool.GetSize();
    while (i--)
    {
        pVeh = VehiclePool.GetSlot(i);
        if (pVeh && pVeh->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN)
        {
            bool bPartOfPlayerTrain = false;
            CTrain *pTrain;

            for (pTrain = (CTrain *)pVeh; pTrain; pTrain = pTrain->pLinkedToForward)
                bPartOfPlayerTrain |= pTrain == FindPlayerVehicle(-1, false);
            for (pTrain = (CTrain *)pVeh; pTrain; pTrain = pTrain->pLinkedToBackward)
                bPartOfPlayerTrain |= pTrain == FindPlayerVehicle(-1, false);

            if (!bPartOfPlayerTrain)
            {
                CWorld::Remove(pVeh);
                delete pVeh;
            }
        }
    }
}

void CTrain::ReleaseMissionTrains()
{
    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    Int32 i;
    CVehicle *pVeh;
    CTrain *pTrain;

    i = VehiclePool.GetSize();
    while (i--)
    {
        pVeh = VehiclePool.GetSlot(i);
        if (pVeh && pVeh->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN)
        {
            pTrain = (CTrain *)pVeh;
            if (pTrain != FindPlayerVehicle(-1, false))
                pTrain->m_nTrainFlags.bMissionTrain = false;
        }
    }
}

void CTrain::ReleaseOneMissionTrain(CTrain *pEngine)
{
    if (pEngine == NULL)
        return;

    while (pEngine)
    {
        pEngine->m_nTrainFlags.bMissionTrain = false;
        pEngine = pEngine->pLinkedToBackward;
    }
}

void CTrain::SetTrainSpeed(CTrain *pTrain, float NewSpeed)
{
    pTrain->LinearSpeed = NewSpeed / 50.0f;
    if (!pTrain->m_nTrainFlags.bDirection)
        pTrain->LinearSpeed = -pTrain->LinearSpeed;
}

void CTrain::SetTrainCruiseSpeed(CTrain *pTrain, float NewSpeed)
{
    pTrain->AutoPilot.CruiseSpeed = (UInt8)NewSpeed;
}

CTrain *CTrain::FindCaboose(CTrain *pEngine)
{
    CTrain *pTrain = pEngine;

    while (pTrain->pLinkedToBackward)
        pTrain = pTrain->pLinkedToBackward;
    return pTrain;
}

CTrain *CTrain::FindEngine(CTrain *pEngine)
{
    CTrain *pTrain = pEngine;

    while (pTrain->pLinkedToForward)
        pTrain = pTrain->pLinkedToForward;
    return pTrain;
}

CTrain *CTrain::FindCarriage(CTrain *pEngine, UInt8 CarriageNumber)
{
    CTrain *pTrain = pEngine;
    UInt8 CurrentCarriageNumber = 0;

    while (CurrentCarriageNumber < CarriageNumber)
    {
        pTrain = pTrain->pLinkedToBackward;
        if (pTrain == NULL)
            return NULL;
        CurrentCarriageNumber++;
    }
    return pTrain;
}

bool CTrain::IsRoomForPedToLeaveCar(uint32 nDoor, CVector *pvecCarJackOffset)
{
    return true;
}

void CTrain::FindPositionOnTrackFromCoors()
{
    Int32 TrackNode;
    float Length, DistAlongSegment;
    Int32 OtherTrackNode;
    CVector Coors1, Coors2, TrainCoors, PointOnLine;

    for (TrackNode = 0; TrackNode < NumTrackNodes[TrainType]; TrackNode++)
    {
        OtherTrackNode = (TrackNode + 1) % NumTrackNodes[TrainType];
        Coors1 = pTrackNodes[TrainType][TrackNode].GetCoors();
        Coors2 = pTrackNodes[TrainType][OtherTrackNode].GetCoors();
        Coors1.z = 0.0f;
        Coors2.z = 0.0f;
        TrainCoors = GetPosition();
        TrainCoors.z = 0.0f;

        Length = (Coors2 - Coors1).Magnitude();
        DistAlongSegment = DotProduct(TrainCoors - Coors1, Coors2 - Coors1) / (Length * Length);
        if (DistAlongSegment > 0.0f && DistAlongSegment < 1.0f)
        {
            PointOnLine = Coors1 + (Coors2 - Coors1) * DistAlongSegment;
            if ((PointOnLine - TrainCoors).Magnitude() < 3.0f)
            {
                float WagonLength;
                bool bDir;

                PositionOnTrack = pTrackNodes[TrainType][TrackNode].GetLengthFromStart() +
                                  (pTrackNodes[TrainType][OtherTrackNode].GetLengthFromStart() -
                                   pTrackNodes[TrainType][TrackNode].GetLengthFromStart()) *
                                      DistAlongSegment;
                WagonLength = CModelInfo::GetModelInfo(GetModelIndex())->GetColModel().GetBoundBox().m_vecMax.y -
                              CModelInfo::GetModelInfo(GetModelIndex())->GetColModel().GetBoundBox().m_vecMin.y;
                PositionOnTrack += WagonLength * -0.5f;
                if (PositionOnTrack < 0.0f)
                    PositionOnTrack += TotalLengthOfTrack[TrainType];

                LinearSpeed = m_vecMoveSpeed.Magnitude();
                bDir = DotProduct(m_vecMoveSpeed, Coors2 - Coors1) > 0.0f;
                if (bDir == m_nTrainFlags.bDirection)
                    LinearSpeed = -LinearSpeed;
                return;
            }
            else
            {
                float light1, light2;

                light1 =
                    CColTriangle::CalculateLighting(pTrackNodes[TrainType][TrackNode].GetLightingFromCollision(), 0.5f);
                light2 = CColTriangle::CalculateLighting(
                    pTrackNodes[TrainType][OtherTrackNode].GetLightingFromCollision(), 0.5f);
                m_lightingFromCollision = light1 + (light2 - light1) * DistAlongSegment;
            }
        }
    }
}

CTrain *CTrain::FindNearestTrain(CVector Coors, bool bOnlyEngine)
{
    float NearestDist = 10000000.0f;
    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    Int32 i;
    CVehicle *pResult = NULL;
    CVehicle *pVeh;

    i = VehiclePool.GetSize();
    while (i--)
    {
        pVeh = VehiclePool.GetSlot(i);
        if (pVeh && pVeh->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN)
        {
            float Dist = (pVeh->GetPosition() - Coors).Magnitude2D();
            if (Dist < NearestDist && (!bOnlyEngine || ((CTrain *)pVeh)->m_nTrainFlags.bEngine))
            {
                NearestDist = Dist;
                pResult = pVeh;
            }
        }
    }
    return (CTrain *)pResult;
}

void CTrain::SetNewTrainPosition(CTrain *pEngine, CVector NewCoors)
{
    pEngine->SetPosition(NewCoors);
    pEngine->FindPositionOnTrackFromCoors();
}

void CTrain::Teleport(CVector NewCoors, Bool8 bClearOrientation)
{
    CWorld::Remove(this);

    SetPosition(NewCoors);
    if (bClearOrientation)
        SetOrientation(0.0f, 0.0f, 0.0f);

    SetMoveSpeed(0.0f, 0.0f, 0.0f);
    m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);

    CWorld::Add(this);
}

bool CTrain::FindSideStationIsOn()
{
    return m_nTrainFlags.bDirection;
}

bool CTrain::IsNextStationAllowed(CTrain *pTrain)
{
    float PosOnTrack;
    Int32 Station;
    eLevelName Level;
    CTrain *pEngine;

    pEngine = FindEngine(pTrain);
    PosOnTrack = pEngine->PositionOnTrack;
    FindNextStationPositionInDirection(pEngine->m_nTrainFlags.bDirection, PosOnTrack, &PosOnTrack, &Station);
    Level = CTheZones::GetLevelFromPosition(&aStationCoors[Station]);
    return CStats::GetStatValue(181) + 1.0f >= Level;
}

void CTrain::SkipToNextAllowedStation(CTrain *pTrain)
{
    float PosOnTrack;
    CTrain *pEngine;
    Int32 Station;

    pEngine = FindEngine(pTrain);
    PosOnTrack = pEngine->PositionOnTrack;
    while (true)
    {
        eLevelName Level;

        FindNextStationPositionInDirection(pEngine->m_nTrainFlags.bDirection, PosOnTrack, &PosOnTrack, &Station);
        Level = CTheZones::GetLevelFromPosition(&aStationCoors[Station]);
        if (CStats::GetStatValue(181) + 1.0f >= Level)
            break;
    }

    if (pEngine->m_nTrainFlags.bDirection)
    {
        pEngine->PositionOnTrack = PosOnTrack - 20.0f;
        pEngine->LinearSpeed = 0.1f;
    }
    else
    {
        pEngine->PositionOnTrack = PosOnTrack + 20.0f;
        pEngine->LinearSpeed = -0.1f;
    }

    CStreaming::LoadScene(aStationCoors[Station]);
    CStreaming::LoadAllRequestedModels(false);
    {
        float Distance = (aStationCoors[Station] - pEngine->GetPosition()).Magnitude2D();
        CGameLogic::PassTime((UInt32)(Distance / 20.0f + 23.0f));
    }
}

void CTrain::FindNextStationPositionInDirection(bool bDir, float PosOnTrack, float *pResultPosOnTrack, Int32 *pStation)
{
    Int32 Station;

    for (Station = 0; Station < 6; Station++)
    {
        if (StationDist[Station] > PosOnTrack)
            break;
    }
    if (Station > 5)
        Station = 0;

    if (!bDir)
    {
        Station--;
        if (Station < 0)
            Station += 6;
    }

    if (ABS(PosOnTrack - StationDist[Station]) < 100.0f)
    {
        if (bDir)
            Station++;
        else
            Station--;
        if (Station < 0)
            Station += 6;
        if (Station > 5)
            Station = 0;
    }

    *pStation = Station;
    *pResultPosOnTrack = StationDist[Station];
}

CVector CTrain::aStationCoors[6] = {
    CVector(1741.0f, -1954.0f, 15.0f), CVector(1297.0f, -1898.0f, 3.0f), CVector(-1945.0f, 128.0f, 29.0f),
    CVector(1434.0f, 2632.0f, 13.0f),  CVector(2783.0f, 1758.0f, 12.0f), CVector(2865.0f, 1281.0f, 12.0f),
};
