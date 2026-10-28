// Not matching yet (chunk #89): 69 of the 72 functions are drafted and 58 match, plus the static initializer. Left:
// - not drafted: CGarage::Update (10.5 KB, the state machine of every garage type), CGarages::PrintMessages,
//   CStoredCar::RestoreCar
// - only a call's encoding differs (bl/b.w vs. their final reach), which should settle once the layout matches:
//   CGarage::IsPlayerOutsideGarage, IsPlayerEntirelyInsideGarage (2 bytes short), IsStaticPlayerCarEntirelyInside,
//   CGarages::IsThisCarWithinGarageArea, StoreCarInNearestImpoundingGarage, CGarages::Update (calls the undrafted
//   CGarage::Update)
// - CGarage::ThrowCarsNearDoorOutOfGarage: 20 bytes long; the original spills pool and i to the stack and keeps the
//   move-speed pointers in registers, ours does the reverse
// - StoreAndRemoveCarsForThisHideOut and ...ImpoundingGarage (same body): 8 bytes long; ours tests C < MaxNumStored
//   together with the sphere check before the created-by check, the original after it, and spills differently
// - TidyUpGarageClose: same size; the original tests IsEntityTouching3D's result with cmp #1/bne, ours with cmp #0
// - FindDoorsWithGarage: same size; the "second door" block is laid out before the "nearer than the first" one
#include "garages.h"
#include <string.h>
#include "../Audio/PC/GameAudioEvents.h"
#include "../Core/Camera.h"
#include "../Core/Timer.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/AtomicModelInfo.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Collision/ColModel.h"
#include "../Core/Pools.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/DummyObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/copped.h"
#include "../Peds/PedIntelligence.h"
#include "../Task/TaskTypes.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/handlingMgr.h"
#include "../Weapons/WeaponInfo.h"
#include "gamelogic.h"

CGarage CGarages::aGarages[50];
UInt32 CGarages::NumGarages;
UInt32 CGarages::MessageStartTime;
UInt32 CGarages::MessageEndTime;
char CGarages::MessageIDString[8];
Int32 CGarages::MessageNumberInString;
Int32 CGarages::MessageNumberInString2;
bool CGarages::PlayerInGarage;
bool CGarages::BombsAreFree;
bool CGarages::RespraysAreFree;
bool CGarages::NoResprays;
Int32 CGarages::CarsCollected;
Int32 CGarages::BankVansCollected;
Int32 CGarages::PoliceCarsCollected;
UInt32 CGarages::CarTypesCollected[4];
Int32 CGarages::CrushedCarId;
bool CGarages::bCamShouldBeOutside;
UInt32 CGarages::LastTimeHelpMessage;
Int32 CGarages::LastGaragePlayerWasIn;
bool CGarages::bDebugDisplayGarages;
extern "C" CGarage *pOldToGarageWeAreIn;
CGarage *pOldToGarageWeAreIn;
CStoredCar CGarages::aCarsInSafeHouse[20][4];

void CGarages::Init()
{
    NumGarages = 0;
    MessageEndTime = MessageStartTime = 0;
    PlayerInGarage = false;
    BombsAreFree = false;
    CarsCollected = 0;
    BankVansCollected = 0;
    PoliceCarsCollected = 0;
    for (Int32 i = 0; i < 4; i++)
        CarTypesCollected[i] = 0;
    CrushedCarId = -1;
    LastTimeHelpMessage = 0;
    LastGaragePlayerWasIn = -1;
    bDebugDisplayGarages = false;

    for (Int32 C = 0; C < 4; C++)
    {
        for (Int32 C2 = 0; C2 < 20; C2++)
        {
            aCarsInSafeHouse[C2][C].ModelIndex = 0;
        }
    }
}

void CGarages::Shutdown()
{
    NumGarages = 0;

    for (Int32 i = 0; i < 50; i++)
    {
        aGarages[i].m_DoorAudioEntity.Reset();
    }
}

void CGarages::Init_AfterRestart()
{
    for (UInt32 Garage = 0; Garage < NumGarages; Garage++)
    {
        aGarages[Garage].Type = aGarages[Garage].OriginalType;
        aGarages[Garage].InitDoorsAtStart();
        aGarages[Garage].m_DoorAudioEntity.Reset();
    }

    NoResprays = false;

    for (Int32 C = 0; C < 4; C++)
    {
        for (Int32 C2 = 0; C2 < 20; C2++)
        {
            aCarsInSafeHouse[C2][C].ModelIndex = 0;
        }
    }
}

void CGarages::Update()
{
    Int32 Index;
    static UInt32 GarageToBeTidied = 0;

    if (CGameLogic::IsCoopGameGoingOn())
        return;

    bCamShouldBeOutside = false;
    pOldToGarageWeAreIn = TheCamera.pToGarageWeAreIn;
    TheCamera.pToGarageWeAreIn = NULL;
    TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = NULL;
    for (Index = 0; Index < 50; Index++)
    {
        if (aGarages[Index].Type != CGarage::GARAGE_NONE)
        {
            aGarages[Index].Update(Index);
        }
    }

    if ((CTimer::m_FrameCounter & 0xf) == 12)
    {
        if (++GarageToBeTidied >= 50)
            GarageToBeTidied = 0;
        if (aGarages[GarageToBeTidied].Type != CGarage::GARAGE_NONE)
        {
            if (CMaths::Abs(TheCamera.GetPosition().x - aGarages[GarageToBeTidied].MinX) > 40.0f ||
                CMaths::Abs(TheCamera.GetPosition().y - aGarages[GarageToBeTidied].MinY) > 40.0f)
            {
                aGarages[GarageToBeTidied].TidyUpGarage();
            }
            else
            {
                aGarages[GarageToBeTidied].TidyUpGarageClose();
            }
        }
    }
}

Int16 CGarages::AddOne(float BaseX, float BaseY, float BaseZ, float Point1X, float Point1Y, float Point2X,
                       float Point2Y, float CeilingZ, UInt8 Type, UInt32 ModelIndexToBeCollected, char *pName,
                       UInt32 FlagsFromMax)
{
    aGarages[NumGarages].MinX = MIN(MIN(MIN(BaseX, Point1X), Point2X), Point1X + Point2X - BaseX);
    aGarages[NumGarages].MaxX = MAX(MAX(MAX(BaseX, Point1X), Point2X), Point1X + Point2X - BaseX);
    aGarages[NumGarages].MinY = MIN(MIN(MIN(BaseY, Point1Y), Point2Y), Point1Y + Point2Y - BaseY);
    aGarages[NumGarages].MaxY = MAX(MAX(MAX(BaseY, Point1Y), Point2Y), Point1Y + Point2Y - BaseY);

    aGarages[NumGarages].BaseX = BaseX;
    aGarages[NumGarages].BaseY = BaseY;
    aGarages[NumGarages].BaseZ = BaseZ;

    aGarages[NumGarages].Delta1X = Point1X - BaseX;
    aGarages[NumGarages].Delta1Y = Point1Y - BaseY;
    aGarages[NumGarages].Delta2X = Point2X - BaseX;
    aGarages[NumGarages].Delta2Y = Point2Y - BaseY;
    aGarages[NumGarages].CeilingZ = CeilingZ;

    aGarages[NumGarages].Delta1Length = CMaths::Sqrt(aGarages[NumGarages].Delta1X * aGarages[NumGarages].Delta1X +
                                                     aGarages[NumGarages].Delta1Y * aGarages[NumGarages].Delta1Y);
    aGarages[NumGarages].Delta1X /= aGarages[NumGarages].Delta1Length;
    aGarages[NumGarages].Delta1Y /= aGarages[NumGarages].Delta1Length;

    aGarages[NumGarages].Delta2Length = CMaths::Sqrt(aGarages[NumGarages].Delta2X * aGarages[NumGarages].Delta2X +
                                                     aGarages[NumGarages].Delta2Y * aGarages[NumGarages].Delta2Y);
    aGarages[NumGarages].Delta2X /= aGarages[NumGarages].Delta2Length;
    aGarages[NumGarages].Delta2Y /= aGarages[NumGarages].Delta2Length;
    aGarages[NumGarages].Type = Type;
    aGarages[NumGarages].OriginalType = Type;

    strncpy(aGarages[NumGarages].Name, pName, 7);

    if (FlagsFromMax & 1)
        aGarages[NumGarages].Flags.bRotatyDoor = true;
    else
        aGarages[NumGarages].Flags.bRotatyDoor = false;
    if (FlagsFromMax & 2)
        aGarages[NumGarages].Flags.bInvertRotation = true;
    else
        aGarages[NumGarages].Flags.bInvertRotation = false;
    if (FlagsFromMax & 4)
        aGarages[NumGarages].Flags.bLeaveCameraAlone = true;
    else
        aGarages[NumGarages].Flags.bLeaveCameraAlone = false;

    return NumGarages++;
}

void CGarage::InitDoorsAtStart()
{
    SetState(GSTATE_CLOSED);
    TimeOfNextEvent = 0;

    Flags.bDeActivated = false;
    Flags.bResprayHappened = false;
    Flags.bFreeResprays = false;
    Flags.bShouldDoorsHaveCollision = true;

    switch (Type)
    {
    case GARAGE_MISSION:
    case GARAGE_COLLECTORSITEMS:
    case GARAGE_COLLECTSPECIFICCARS:
    case GARAGE_COLLECTCARS_1:
    case GARAGE_COLLECTCARS_2:
    case GARAGE_COLLECTCARS_3:
    case GARAGE_FORCARTOCOMEOUTOF:
    case GARAGE_60SECONDS:
    case GARAGE_MISSION_KEEPCAR:
    case GARAGE_FOR_SCRIPT_TO_OPEN:
    case GARAGE_HIDEOUT_ONE:
    case GARAGE_HIDEOUT_TWO:
    case GARAGE_HIDEOUT_THREE:
    case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
    case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
    case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
    case GARAGE_COLLECTCARS_4:
    case GARAGE_FOR_SCRIPT_TO_OPEN_CLOSE_FOR_SPECIFIED_CAR:
    case GARAGE_HIDEOUT_FOUR:
    case GARAGE_HIDEOUT_FIVE:
    case GARAGE_HIDEOUT_SIX:
    case GARAGE_HIDEOUT_SEVEN:
    case GARAGE_HIDEOUT_EIGHT:
    case GARAGE_HIDEOUT_NINE:
    case GARAGE_HIDEOUT_TEN:
    case GARAGE_HIDEOUT_ELEVEN:
    case GARAGE_HIDEOUT_TWELVE:
    case GARAGE_POLICE_IMPOUND_LA:
    case GARAGE_POLICE_IMPOUND_SF:
    case GARAGE_POLICE_IMPOUND_LV:
    case GARAGE_OPEN_FOR_LOW_RIDERS:
    case GARAGE_OPEN_FOR_STREET_RACERS:
    case GARAGE_OPEN_FOR_NORMAL_CARS:
    case GARAGE_HIDEOUT_THIRTEEN:
    case GARAGE_HIDEOUT_FOURTEEN:
    case GARAGE_HIDEOUT_FIFTEEN:
    case GARAGE_HIDEOUT_SIXTEEN:
    case GARAGE_CLOSE_WHEN_EMPTY:
    case GARAGE_HIDEOUT_SEVENTEEN:
    case GARAGE_HIDEOUT_EIGHTEEN:
        SetState(GSTATE_CLOSED);
        Openness = 0.0f;
        break;
    case GARAGE_BOMBSHOP1:
    case GARAGE_BOMBSHOP2:
    case GARAGE_BOMBSHOP3:
    case GARAGE_RESPRAY:
        SetState(GSTATE_OPEN);
        Openness = 1.0f;
        break;
    case GARAGE_CRUSHER:
        break;
    }
}

bool CGarage::SlideDoorOpen()
{
    if (Type == GARAGE_HIDEOUT_SEVENTEEN)
        Openness += CTimer::GetTimeStep() * 0.0011f;
    else if (Type == GARAGE_HIDEOUT_EIGHTEEN)
        Openness += 0.0011f * CTimer::GetTimeStep();
    else
        Openness += 0.011f * CTimer::GetTimeStep();

    if (Openness >= 1.0f)
    {
        Openness = 1.0f;

        CObject *pDoor1 = NULL, *pDoor2 = NULL;
        FindDoorsWithGarage(&pDoor1, &pDoor2);
        if (pDoor1)
            m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_OPENED, pDoor1->GetPosition(), 0.0f, 1.0f);
        return true;
    }

    CObject *pDoor1 = NULL, *pDoor2 = NULL;
    FindDoorsWithGarage(&pDoor1, &pDoor2);
    if (pDoor1)
        m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_OPENING, pDoor1->GetPosition(), 0.0f, 1.0f);
    return false;
}

bool CGarage::SlideDoorClosed()
{
    if (Type == GARAGE_HIDEOUT_SEVENTEEN)
        Openness -= CTimer::GetTimeStep() * 0.0013f;
    else if (Type == GARAGE_HIDEOUT_EIGHTEEN)
        Openness -= 0.0013f * CTimer::GetTimeStep();
    else
        Openness -= 0.013f * CTimer::GetTimeStep();

    if (Openness <= 0.0f)
    {
        Openness = 0.0f;

        CObject *pDoor1 = NULL, *pDoor2 = NULL;
        FindDoorsWithGarage(&pDoor1, &pDoor2);
        if (pDoor1)
            m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_CLOSED, pDoor1->GetPosition(), 0.0f, 1.0f);
        return true;
    }

    CObject *pDoor1 = NULL, *pDoor2 = NULL;
    FindDoorsWithGarage(&pDoor1, &pDoor2);
    if (pDoor1)
        m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_CLOSING, pDoor1->GetPosition(), 0.0f, 1.0f);
    return false;
}

Int16 CGarages::FindGarageIndex(char *pName)
{
    for (Int16 C = 0; C < NumGarages; C++)
    {
        if (!strcasecmp(pName, aGarages[C].Name))
            return C;
    }
    return -1;
}

void CGarages::ChangeGarageType(Int16 NumGarage, UInt8 NewType, UInt32 ModelIndexToBeCollected)
{
    aGarages[NumGarage].Type = NewType;

    switch (NewType)
    {
    case CGarage::GARAGE_BOMBSHOP1:
    case CGarage::GARAGE_BOMBSHOP2:
    case CGarage::GARAGE_BOMBSHOP3:
    case CGarage::GARAGE_RESPRAY:
        if (aGarages[NumGarage].GetState() == CGarage::GSTATE_CLOSED)
        {
            aGarages[NumGarage].SetState(CGarage::GSTATE_OPEN);
            aGarages[NumGarage].Openness = 1.0f;
        }
        break;
    case CGarage::GARAGE_CLOSE_WHEN_EMPTY:
        break;
    default:
        aGarages[NumGarage].SetState(CGarage::GSTATE_CLOSED);
        aGarages[NumGarage].Openness = 0.0f;
        break;
    }
}

bool CGarage::RightModTypeForThisGarage(CVehicle *pVeh)
{
    if (!pVeh)
        return false;

    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVeh->GetModelIndex());
    Int32 nHandlingIndex = pModelInfo->GetHandlingId();
    tHandlingData *pHandling = mod_HandlingManager.GetPointer(nHandlingIndex);

    switch (Type)
    {
    case GARAGE_OPEN_FOR_LOW_RIDERS:
        if (pHandling->hFlags & HF_LOW_RIDER)
            return true;
        break;
    case GARAGE_OPEN_FOR_STREET_RACERS:
        if (pHandling->hFlags & HF_STREET_RACER)
            return true;
        break;
    case GARAGE_OPEN_FOR_NORMAL_CARS:
        if (!(pHandling->hFlags & (HF_LOW_RIDER | HF_STREET_RACER)))
            return true;
        break;
    }
    return false;
}

bool CGarage::IsStaticPlayerCarEntirelyInside()
{
    float SpeedX, SpeedY, SpeedZ, SpeedSqr;
    CAutomobile *pCar;

    if (!FindPlayerVehicle(-1, false))
        return false;
    if (FindPlayerVehicle(-1, false)->GetBaseVehicleType() != VEHICLE_TYPE_CAR &&
        FindPlayerVehicle(-1, false)->GetBaseVehicleType() != VEHICLE_TYPE_BIKE)
        return false;

    if (FindPlayerPed(-1)->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR))
        return false;

    pCar = (CAutomobile *)FindPlayerVehicle(-1, false);

    if (pCar->GetPosition().x < MinX || pCar->GetPosition().x > MaxX || pCar->GetPosition().y < MinY ||
        pCar->GetPosition().y > MaxY)
        return false;

    SpeedX = ABS(pCar->m_vecMoveSpeed.x);
    if (SpeedX > 0.01f)
        return false;
    SpeedY = ABS(pCar->m_vecMoveSpeed.y);
    if (SpeedY > 0.01f)
        return false;
    SpeedZ = ABS(pCar->m_vecMoveSpeed.z);
    if (SpeedZ > 0.01f)
        return false;

    SpeedSqr = SpeedX * SpeedX + SpeedY * SpeedY + SpeedZ * SpeedZ;

    if (SpeedSqr > 0.0001f)
        return false;

    return IsEntityEntirelyInside3D(pCar, 0.0f);
}

bool CGarage::IsEntityEntirelyInside3D(CEntity *pEntity, float Margin)
{
    if (pEntity->GetPosition().x < MinX - Margin || pEntity->GetPosition().x > MaxX + Margin ||
        pEntity->GetPosition().y < MinY - Margin || pEntity->GetPosition().y > MaxY + Margin ||
        pEntity->GetPosition().z < BaseZ - Margin || pEntity->GetPosition().z > CeilingZ + Margin)
        return false;

    Int16 ColSphere;
    CColModel *pColModel = &pEntity->GetColModel();
    CCollisionData *pColData = pColModel->GetCollisionData();
    CVector Center;

    if (pColData)
    {
        for (ColSphere = 0; ColSphere < pColData->GetNoOfSpheres(); ColSphere++)
        {
            Center = pEntity->GetMatrix() * pColData->GetSphere(ColSphere).m_vecCentre;

            if (!IsPointInsideGarage(Center, Margin - pColData->GetSphere(ColSphere).m_fRadius))
                return false;
        }
    }
    return true;
}

bool CGarage::IsEntityEntirelyOutside(CEntity *pEntity, float Margin)
{
    if (pEntity->GetPosition().x > MinX - Margin && pEntity->GetPosition().x < MaxX + Margin &&
        pEntity->GetPosition().y > MinY - Margin && pEntity->GetPosition().y < MaxY + Margin)
        return false;

    Int16 ColSphere;
    CColModel *pColModel = &pEntity->GetColModel();
    CCollisionData *pColData = pColModel->GetCollisionData();
    CVector Center;

    if (pColData)
    {
        for (ColSphere = 0; ColSphere < pColData->GetNoOfSpheres(); ColSphere++)
        {
            Center = pEntity->GetMatrix() * pColData->GetSphere(ColSphere).m_vecCentre;

            if (IsPointInsideGarage(Center, pColData->GetSphere(ColSphere).m_fRadius + Margin))
                return false;
        }
    }
    return true;
}

bool CGarage::IsGarageEmpty()
{
    Int16 Num;
    CEntity *apEnts[16];
    Int16 C;

    CWorld::FindObjectsIntersectingCube(CVector(MinX, MinY, BaseZ), CVector(MaxX, MaxY, CeilingZ), &Num, 16, apEnts,
                                        false, true, true, false, false);

    for (C = 0; C < Num; C++)
    {
        if (IsEntityTouching3D(apEnts[C]))
            return false;
    }
    return true;
}

bool CGarage::IsPlayerOutsideGarage(float Margin)
{
    if (FindPlayerVehicle(-1, false))
    {
        return IsEntityEntirelyOutside(FindPlayerVehicle(-1, false), Margin);
    }
    else
    {
        return IsEntityEntirelyOutside(FindPlayerPed(-1), Margin);
    }
}

bool CGarage::IsPlayerEntirelyInsideGarage()
{
    if (FindPlayerVehicle(-1, false))
    {
        return IsEntityEntirelyInside3D(FindPlayerVehicle(-1, false), 0.0f);
    }
    else
    {
        return IsEntityEntirelyInside3D(FindPlayerPed(-1), 0.0f);
    }
}

bool CGarage::IsEntityTouching3D(CEntity *pEntity)
{
    float Radius = pEntity->GetBoundRadius();

    if (pEntity->GetPosition().x < MinX - Radius || pEntity->GetPosition().x > MaxX + Radius ||
        pEntity->GetPosition().y < MinY - Radius || pEntity->GetPosition().y > MaxY + Radius ||
        pEntity->GetPosition().z < BaseZ - Radius || pEntity->GetPosition().z > CeilingZ + Radius)
        return false;

    Int32 ColSphere;
    CColModel *pColModel = &pEntity->GetColModel();
    CCollisionData *pColData = pColModel->GetCollisionData();
    CVector Center;

    for (ColSphere = 0; ColSphere < pColData->GetNoOfSpheres(); ColSphere++)
    {
        Center = pEntity->GetMatrix() * pColData->GetSphere(ColSphere).m_vecCentre;

        if (IsPointInsideGarage(Center, pColData->GetSphere(ColSphere).m_fRadius))
            return true;
    }
    return false;
}

bool CGarage::EntityHasASphereWayOutsideGarage(CEntity *pEntity, float Margin)
{
    Int32 ColSphere;
    CColModel *pColModel = &pEntity->GetColModel();
    CCollisionData *pColData = pColModel->GetCollisionData();
    CVector Center;

    for (ColSphere = 0; ColSphere < pColData->GetNoOfSpheres(); ColSphere++)
    {
        Center = pEntity->GetMatrix() * pColData->GetSphere(ColSphere).m_vecCentre;

        if (!IsPointInsideGarage(Center, pColData->GetSphere(ColSphere).m_fRadius + Margin))
            return true;
    }
    return false;
}

bool CGarage::IsAnyOtherCarTouchingGarage(CVehicle *pException)
{
    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = pool.GetSize();
    while (i--)
    {
        pVehicle = pool.GetSlot(i);
        if (pVehicle && pVehicle != pException && pVehicle->GetStatus() != STATUS_WRECKED)
        {
            if (IsEntityTouching3D(pVehicle))
            {
                Int32 ColSphere;
                CColModel *pColModel = &pVehicle->GetColModel();
                CCollisionData *pColData = pColModel->GetCollisionData();
                CVector Center;

                for (ColSphere = 0; ColSphere < pColData->GetNoOfSpheres(); ColSphere++)
                {
                    Center = pVehicle->GetMatrix() * pColData->GetSphere(ColSphere).m_vecCentre;

                    if (IsPointInsideGarage(Center, pColData->GetSphere(ColSphere).m_fRadius))
                        return true;
                }
            }
        }
    }
    return false;
}

void CGarage::ThrowCarsNearDoorOutOfGarage(CVehicle *pException)
{
    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = pool.GetSize();
    while (i--)
    {
        pVehicle = pool.GetSlot(i);
        if (pVehicle && pVehicle != pException)
        {
            if (IsEntityTouching3D(pVehicle))
            {
                Int32 ColSphere;
                CColModel *pColModel = &pVehicle->GetColModel();
                CCollisionData *pColData = pColModel->GetCollisionData();
                CVector Center;

                for (ColSphere = 0; ColSphere < pColData->GetNoOfSpheres(); ColSphere++)
                {
                    Center = pVehicle->GetMatrix() * pColData->GetSphere(ColSphere).m_vecCentre;

                    if (IsPointInsideGarage(Center, 0.0f))
                    {
                        CVector Diff;

                        Diff.x = pVehicle->GetPosition().x - (MinX + MaxX) * 0.5f;
                        Diff.y = pVehicle->GetPosition().y - (MinY + MaxY) * 0.5f;
                        Diff.z = 0.0f;
                        Diff.Normalise();
                        pVehicle->SetMoveSpeed(pVehicle->GetMoveSpeed() + Diff * 0.02f * CTimer::GetTimeStep());
                        ColSphere = pColData->GetNoOfSpheres();
                    }
                }
            }
        }
    }
}

bool CGarage::IsAnyOtherPedTouchingGarage(CPed *pException)
{
    CPedPool &pool = CPools::GetPedPool();
    CPed *pPed;
    int32 i = pool.GetSize();
    while (i--)
    {
        pPed = pool.GetSlot(i);
        if (pPed && pPed != pException)
        {
            if (IsEntityTouching3D(pPed))
            {
                Int32 ColSphere;
                CColModel *pColModel = &pPed->GetColModel();
                CCollisionData *pColData = pColModel->GetCollisionData();
                CVector Center;

                for (ColSphere = 0; ColSphere < pColData->GetNoOfSpheres(); ColSphere++)
                {
                    Center = pPed->GetMatrix() * pColData->GetSphere(ColSphere).m_vecCentre;

                    if (IsPointInsideGarage(Center, pColData->GetSphere(ColSphere).m_fRadius))
                        return true;
                }
            }
        }
    }
    return false;
}

bool CGarage::IsAnyCarBlockingDoor()
{
    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = pool.GetSize();
    while (i--)
    {
        pVehicle = pool.GetSlot(i);
        if (pVehicle)
        {
            if (IsEntityTouching3D(pVehicle))
            {
                Int32 ColSphere;
                CColModel *pColModel = &pVehicle->GetColModel();
                CCollisionData *pColData = pColModel->GetCollisionData();
                CVector Center;

                for (ColSphere = 0; ColSphere < pColData->GetNoOfSpheres(); ColSphere++)
                {
                    Center = pVehicle->GetMatrix() * pColData->GetSphere(ColSphere).m_vecCentre;

                    if (!IsPointInsideGarage(Center, pColData->GetSphere(ColSphere).m_fRadius))
                        return true;
                }
            }
        }
    }
    return false;
}

Int32 CGarage::CountCarsWithCenterPointWithinGarage(CEntity *pException)
{
    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = pool.GetSize();
    Int32 Result = 0;
    while (i--)
    {
        pVehicle = pool.GetSlot(i);
        if (pVehicle && pVehicle != pException)
        {
            if (IsPointInsideGarage(pVehicle->GetPosition()))
                Result++;
        }
    }
    return Result;
}

void CGarage::RemoveCarsBlockingDoorNotInside()
{
    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = pool.GetSize();
    while (i--)
    {
        pVehicle = pool.GetSlot(i);
        if (pVehicle)
        {
            if (IsEntityTouching3D(pVehicle))
            {
                if (!IsPointInsideGarage(pVehicle->GetPosition()))
                {
                    if (!pVehicle->m_nVehicleFlags.bIsLocked && pVehicle->CanBeDeleted())
                    {
                        CWorld::Remove(pVehicle);
                        delete pVehicle;
                        return;
                    }
                }
            }
        }
    }
}

bool CGarages::IsCarSprayable(CVehicle *pCar)
{
    if (pCar->m_nHealth < 250.0f)
        return false;

    if (pCar->IsLawEnforcementVehicle())
        return false;

    if (pCar->GetVehicleType() == VEHICLE_TYPE_BMX)
        return false;

    switch (pCar->GetModelIndex())
    {
    // model ids (the DWARF has no names for them): fire truck, ambulance, bus, coach
    case 407:
    case 416:
    case 431:
    case 437:
        return false;
    }
    return true;
}

void CGarage::BuildRotatedDoorMatrix(CEntity *pDoor, float RotationAmount)
{
    float Rotation = RotationAmount * -HALFPI;
    float SinRot = CMaths::Sin(Rotation);
    float CosRot = CMaths::Cos(Rotation);

    CVector UpVector(-SinRot * pDoor->GetMatrix().yy, SinRot * pDoor->GetMatrix().xy, CosRot);
    CVector SideVector = CrossProduct(pDoor->GetMatrix().GetForward(), UpVector);

    pDoor->GetMatrix().xx = SideVector.x;
    pDoor->GetMatrix().yx = SideVector.y;
    pDoor->GetMatrix().zx = SideVector.z;
    pDoor->GetMatrix().xz = UpVector.x;
    pDoor->GetMatrix().yz = UpVector.y;
    pDoor->GetMatrix().zz = UpVector.z;
}

void CGarages::TriggerMessage(char *pMessageID, Int16 NumberInString, UInt16 Duration, Int16 NumberInString2)
{
    if (strcmp(pMessageID, MessageIDString) == 0 && CTimer::GetTimeInMilliseconds() >= MessageStartTime &&
        CTimer::GetTimeInMilliseconds() <= MessageEndTime)
    {
        if (CTimer::GetTimeInMilliseconds() - MessageStartTime > 500)
        {
            MessageStartTime = CTimer::GetTimeInMilliseconds() - 500;
            MessageEndTime = MessageStartTime + Duration;
            MessageNumberInString = NumberInString;
            MessageNumberInString2 = NumberInString2;
        }
    }
    else
    {
        strcpy(MessageIDString, pMessageID);
        MessageStartTime = CTimer::GetTimeInMilliseconds();
        MessageEndTime = CTimer::GetTimeInMilliseconds() + Duration;
        MessageNumberInString = NumberInString;
        MessageNumberInString2 = NumberInString2;
    }
}

void CGarages::SetTargetCarForMissionGarage(Int16 NumGarage, CAutomobile *pCar)
{
    if (pCar == NULL)
    {
        aGarages[NumGarage].pCarToCollect = NULL;
    }
    else
    {
        aGarages[NumGarage].pCarToCollect = pCar;
        ((CEntity *)pCar)->RegisterReference((CEntity **)&aGarages[NumGarage].pCarToCollect);
        if (aGarages[NumGarage].GetState() == CGarage::GSTATE_MISSIONCOMPLETED)
            aGarages[NumGarage].SetState(CGarage::GSTATE_CLOSED);
    }
}

bool CGarages::HasCarBeenDroppedOffYet(Int16 NumGarage)
{
    return aGarages[NumGarage].GetState() == CGarage::GSTATE_MISSIONCOMPLETED;
}

void CGarages::DeActivateGarage(Int16 NumGarage)
{
    aGarages[NumGarage].Flags.bDeActivated = true;
}

void CGarages::ActivateGarage(Int16 NumGarage)
{
    aGarages[NumGarage].Flags.bDeActivated = false;

    if (aGarages[NumGarage].Type == CGarage::GARAGE_FORCARTOCOMEOUTOF)
    {
        if (aGarages[NumGarage].GetState() == CGarage::GSTATE_CLOSED)
            aGarages[NumGarage].SetState(CGarage::GSTATE_OPENING);
    }
}

bool CGarages::IsGarageOpen(Int16 NumGarage)
{
    if (aGarages[NumGarage].GetState() == CGarage::GSTATE_OPEN ||
        aGarages[NumGarage].GetState() == CGarage::GSTATE_OPENEDWAITINGTOBEREACTIVATED)
    {
        return true;
    }
    return false;
}

bool CGarages::IsGarageClosed(Int16 NumGarage)
{
    if (aGarages[NumGarage].GetState() == CGarage::GSTATE_CLOSED)
    {
        return true;
    }
    return false;
}

void CGarage::OpenThisGarage()
{
    if (State == GSTATE_CLOSED || State == GSTATE_CLOSING || State == GSTATE_MISSIONCOMPLETED)
    {
        SetState(GSTATE_OPENING);
    }
}

void CGarage::CloseThisGarage()
{
    if (State == GSTATE_OPEN || State == GSTATE_OPENING)
    {
        SetState(GSTATE_CLOSING);
    }
}

float CGarage::CalcDistToGarageRectangleSquared(float X, float Y)
{
    float DistX, DistY;

    if (X < MinX)
        DistX = X - MinX;
    else if (X > MaxX)
        DistX = X - MaxX;
    else
        DistX = 0.0f;

    if (Y < MinY)
        DistY = Y - MinY;
    else if (Y > MaxY)
        DistY = Y - MaxY;
    else
        DistY = 0.0f;

    return DistX * DistX + DistY * DistY;
}

bool CGarages::HasResprayHappened(Int16 NumGarage)
{
    bool ReturnVal = aGarages[NumGarage].Flags.bResprayHappened;

    aGarages[NumGarage].Flags.bResprayHappened = false;

    return ReturnVal;
}

bool CGarages::IsThisCarWithinGarageArea(Int16 NumGarage, CEntity *pEntity)
{
    return aGarages[NumGarage].IsEntityEntirelyInside3D(pEntity, 0.0f);
}

void CStoredCar::StoreCar(CVehicle *pCar)
{
    ModelIndex = pCar->GetModelIndex();
    CoorX = pCar->GetPosition().x;
    CoorY = pCar->GetPosition().y;
    CoorZ = pCar->GetPosition().z;
    iFrontX = pCar->GetMatrix().GetForward().x * 100.0f;
    iFrontY = pCar->GetMatrix().GetForward().y * 100.0f;
    iFrontZ = pCar->GetMatrix().GetForward().z * 100.0f;
    Colour1 = pCar->m_colour1;
    Colour2 = pCar->m_colour2;
    Colour3 = pCar->m_colour3;
    Colour4 = pCar->m_colour4;
    RadioStation = pCar->m_VehicleAudioEntity.m_VehicleAudioSetting.RadioStation;
    FlagsLocal = pCar->hFlagsLocal;
    Comp1 = pCar->m_comp1;
    Comp2 = pCar->m_comp2;
    Bits = 0;
    if (pCar->m_nPhysicalFlags.bNotDamagedByBullets)
        Bits |= 1;
    if (pCar->m_nPhysicalFlags.bNotDamagedByFlames)
        Bits |= 2;
    if (pCar->m_nPhysicalFlags.bIgnoresExplosions)
        Bits |= 4;
    if (pCar->m_nPhysicalFlags.bNotDamagedByCollisions)
        Bits |= 8;
    if (pCar->m_nPhysicalFlags.bNotDamagedByMelee)
        Bits |= 16;
    if (pCar->m_nVehicleFlags.bUpgradedStereo)
        Bits |= 32;
    if (pCar->hFlagsLocal & HF_HYDRAULICS_INSTALLED)
        Bits |= 64;
    if (pCar->hFlagsLocal & HF_NOS_INSTALLED)
        Bits |= 128;

    if (pCar->GetBaseVehicleType() == VEHICLE_TYPE_CAR || pCar->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        BombOnBoard = pCar->BombOnBoard;
    }

    for (int32 i = 0; i < 15; i++)
        CarMods[i] = pCar->m_upgrades[i];
    PaintJob = pCar->GetRemapIndex();

    m_nNitroBoosts = pCar->m_nNitroBoosts;
}

void CGarage::StoreAndRemoveCarsForThisHideOut(CStoredCar *aStoredCars, Int32 MaxNumStored)
{
    Int32 C;

    for (C = 0; C < 4; C++)
    {
        aStoredCars[C].ModelIndex = 0;
    }

    MaxNumStored = MIN(MaxNumStored, 4);

    C = 0;

    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = pool.GetSize();
    while (i--)
    {
        pVehicle = pool.GetSlot(i);
        if (pVehicle && IsPointInsideGarage(pVehicle->GetPosition()))
        {
            // the vehicle created-by values have no enum in the DWARF: 2 is a mission vehicle
            if (pVehicle->GetVehicleCreatedBy() != 2)
            {
                if (C < MaxNumStored && !EntityHasASphereWayOutsideGarage(pVehicle, 1.0f))
                {
                    aStoredCars[C].StoreCar(pVehicle);
                    C++;

                    CWorld::Players[CWorld::PlayerInFocus].CancelPlayerEnteringCars(pVehicle);

                    CWorld::Remove(pVehicle);
                    delete pVehicle;
                }
            }
        }
    }

    for (; C < 4; C++)
    {
        aStoredCars[C].ModelIndex = 0;
    }
}

void CGarage::StoreAndRemoveCarsForThisImpoundingGarage(CStoredCar *aStoredCars, Int32 MaxNumStored)
{
    Int32 C;

    for (C = 0; C < 4; C++)
    {
        aStoredCars[C].ModelIndex = 0;
    }

    MaxNumStored = MIN(MaxNumStored, 4);

    C = 0;

    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    int32 i = pool.GetSize();
    while (i--)
    {
        pVehicle = pool.GetSlot(i);
        if (pVehicle && IsPointInsideGarage(pVehicle->GetPosition()))
        {
            // the vehicle created-by values have no enum in the DWARF: 2 is a mission vehicle
            if (pVehicle->GetVehicleCreatedBy() != 2)
            {
                if (C < MaxNumStored && !EntityHasASphereWayOutsideGarage(pVehicle, 1.0f))
                {
                    aStoredCars[C].StoreCar(pVehicle);
                    C++;

                    CWorld::Players[CWorld::PlayerInFocus].CancelPlayerEnteringCars(pVehicle);

                    CWorld::Remove(pVehicle);
                    delete pVehicle;
                }
            }
        }
    }

    for (; C < 4; C++)
    {
        aStoredCars[C].ModelIndex = 0;
    }
}

void CGarage::NeatlyLineUpStoredCars(CStoredCar *aStoredCars)
{
    Int32 Cars;

    CVector Offset, StartCoors, Front;

    StartCoors = CVector(BaseX, BaseY, BaseZ + 0.5f);
    StartCoors += CVector(Delta1X, Delta1Y, 0.0f) * Delta1Length * 0.5f;
    StartCoors += CVector(Delta2X, Delta2Y, 0.0f) * Delta2Length * 0.5f;

    Offset = CVector(Delta1X, Delta1Y, 0.0f);
    Offset.Normalise();
    Front.x = Offset.y;
    Front.y = -Offset.x;
    Front.z = 0.0f;
    Offset *= 4.0f;
    StartCoors -= Offset;

    Cars = 0;
    while (aStoredCars[Cars].ModelIndex && Cars < 3)
    {
        aStoredCars[Cars].CoorX = StartCoors.x + Offset.x * Cars;
        aStoredCars[Cars].CoorY = StartCoors.y + Offset.y * Cars;
        aStoredCars[Cars].CoorZ = StartCoors.z + Offset.z * Cars;
        aStoredCars[Cars].iFrontX = Front.x * 100.0f;
        aStoredCars[Cars].iFrontY = Front.y * 100.0f;
        aStoredCars[Cars].iFrontZ = Front.z * 100.0f;

        Cars++;
    }
}

bool CGarage::RestoreCarsForThisHideOut(CStoredCar *aStoredCars)
{
    Int32 C;
    CVehicle *pVehicle;

    for (C = 0; C < 4; C++)
    {
        if (aStoredCars[C].ModelIndex)
        {
            pVehicle = aStoredCars[C].RestoreCar();

            if (pVehicle)
            {
                pVehicle->m_nVehicleFlags.bImpounded = false;
                CWorld::Add(pVehicle);
                aStoredCars[C].ModelIndex = 0;
            }
        }
    }

    for (C = 0; C < 4; C++)
    {
        if (aStoredCars[C].ModelIndex)
            return false;
    }
    return true;
}

bool CGarage::RestoreCarsForThisImpoundingGarage(CStoredCar *aStoredCars)
{
    Int32 C;
    CVehicle *pVehicle;

    for (C = 0; C < 3; C++)
    {
        if (aStoredCars[C].ModelIndex)
        {
            CVector Offset;

            pVehicle = aStoredCars[C].RestoreCar();

            if (pVehicle)
            {
                pVehicle->m_nVehicleFlags.bImpounded = true;
                CWorld::Add(pVehicle);
                switch (pVehicle->GetVehicleType())
                {
                case VEHICLE_TYPE_CAR:
                    ((CAutomobile *)pVehicle)->PlaceOnRoadProperly();
                    break;
                case VEHICLE_TYPE_BIKE:
                    ((CBike *)pVehicle)->PlaceOnRoadProperly();
                    break;
                }
                aStoredCars[C].ModelIndex = 0;
            }
        }
    }

    for (C = 0; C < 3; C++)
    {
        if (aStoredCars[C].ModelIndex)
            return false;
    }
    return true;
}

bool CGarages::IsPointInAGarageCameraZone(CVector Coors)
{
    Int32 Index;

    for (Index = 0; Index < 50; Index++)
    {
        switch (aGarages[Index].Type)
        {
        case CGarage::GARAGE_NONE:
            break;
        case CGarage::GARAGE_COLLECTCARS_1:
        case CGarage::GARAGE_COLLECTCARS_2:
        case CGarage::GARAGE_COLLECTCARS_3:
        case CGarage::GARAGE_COLLECTCARS_4:
            if (aGarages[Index].IsPointInsideGarage(Coors, 0.5f))
                return true;
            break;
        default:
            if (aGarages[Index].IsPointInsideGarage(Coors, 0.5f))
                return true;
            break;
        }
    }
    return false;
}

bool CGarages::CameraShouldBeOutside()
{
    return bCamShouldBeOutside;
}

void CGarages::GivePlayerDetonator()
{
    CPlayerPed *pPlayerPed = FindPlayerPed(-1);
    Int32 slot = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_DETONATOR, 1)->m_nWeaponSlot;

    pPlayerPed->GiveWeapon(WEAPONTYPE_DETONATOR, 1, true);
    pPlayerPed->m_WeaponSlots[slot].m_eState = WEAPONSTATE_READY;
    pPlayerPed->GetPlayerData()->m_nChosenWeapon = slot;

    if (pPlayerPed->m_eStoredWeapon != WEAPONTYPE_UNIDENTIFIED)
        pPlayerPed->m_eStoredWeapon = WEAPONTYPE_DETONATOR;
}

float CGarages::FindDoorHeightForMI(UInt32 MI)
{
    return CModelInfo::GetModelInfo(MI)->GetColModel().GetBoundBox().m_vecMax.z -
           CModelInfo::GetModelInfo(MI)->GetColModel().GetBoundBox().m_vecMin.z - 0.1f;
}

void CGarage::TidyUpGarage()
{
    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVeh;
    int32 i = pool.GetSize();

    while (--i)
    {
        pVeh = pool.GetSlot(i);
        if (pVeh && (pVeh->GetBaseVehicleType() == VEHICLE_TYPE_CAR || pVeh->GetBaseVehicleType() == VEHICLE_TYPE_BIKE))
        {
            if (IsPointInsideGarage(pVeh->GetPosition()))
            {
                if (pVeh->GetStatus() == STATUS_WRECKED || pVeh->GetMatrix().GetUp().z < 0.5f)
                {
                    CWorld::Remove(pVeh);
                    delete pVeh;
                }
            }
        }
    }
}

void CGarage::TidyUpGarageClose()
{
    CVehiclePool &pool = CPools::GetVehiclePool();
    CVehicle *pVeh;
    int32 i = pool.GetSize();
    Int32 ColSphere;
    CVector Center;
    bool bRemove;

    while (--i)
    {
        pVeh = pool.GetSlot(i);
        if (pVeh &&
            (pVeh->GetBaseVehicleType() == VEHICLE_TYPE_CAR || pVeh->GetBaseVehicleType() == VEHICLE_TYPE_BIKE) &&
            pVeh->GetStatus() == STATUS_WRECKED)
        {
            if (IsEntityTouching3D(pVeh))
            {
                bRemove = false;

                if (GetState() != GSTATE_CLOSED)
                {
                    CColModel *pColModel = &pVeh->GetColModel();
                    CCollisionData *pColData = pColModel->GetCollisionData();

                    for (ColSphere = 0; ColSphere < pColData->GetNoOfSpheres(); ColSphere++)
                    {
                        Center = pVeh->GetMatrix() * pColData->GetSphere(ColSphere).m_vecCentre;

                        if (!IsPointInsideGarage(Center, pColData->GetSphere(ColSphere).m_fRadius))
                            bRemove = true;
                    }
                }
                else
                {
                    bRemove = true;
                }

                if (bRemove)
                {
                    CWorld::Remove(pVeh);
                    delete pVeh;
                }
            }
        }
    }
}

void CGarages::PlayerArrestedOrDied()
{
    Int32 Index;
    UInt32 GarageToBeTidied;

    for (Index = 0; Index < 50; Index++)
    {
        if (aGarages[Index].Type != CGarage::GARAGE_NONE)
            aGarages[Index].PlayerArrestedOrDied();
    }

    MessageStartTime = MessageEndTime = 0;
}

void CGarage::PlayerArrestedOrDied()
{
    switch (Type)
    {
    case GARAGE_BOMBSHOP1:
    case GARAGE_BOMBSHOP2:
    case GARAGE_BOMBSHOP3:
    case GARAGE_RESPRAY:
    case GARAGE_CRUSHER:
        switch (GetState())
        {
        case GSTATE_CLOSED:
        case GSTATE_CLOSING:
        case GSTATE_OPENING:
            SetState(GSTATE_OPENING);
            break;
        }
        break;
    case GARAGE_MISSION:
    case GARAGE_COLLECTORSITEMS:
    case GARAGE_COLLECTSPECIFICCARS:
    case GARAGE_COLLECTCARS_1:
    case GARAGE_COLLECTCARS_2:
    case GARAGE_COLLECTCARS_3:
    case GARAGE_FORCARTOCOMEOUTOF:
    case GARAGE_60SECONDS:
    case GARAGE_MISSION_KEEPCAR:
    case GARAGE_FOR_SCRIPT_TO_OPEN:
    case GARAGE_HIDEOUT_ONE:
    case GARAGE_HIDEOUT_TWO:
    case GARAGE_HIDEOUT_THREE:
    case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
    case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
    case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
    case GARAGE_COLLECTCARS_4:
    case GARAGE_FOR_SCRIPT_TO_OPEN_CLOSE_FOR_SPECIFIED_CAR:
    case GARAGE_HIDEOUT_FOUR:
    case GARAGE_HIDEOUT_FIVE:
    case GARAGE_HIDEOUT_SIX:
    case GARAGE_HIDEOUT_SEVEN:
    case GARAGE_HIDEOUT_EIGHT:
    case GARAGE_HIDEOUT_NINE:
    case GARAGE_HIDEOUT_TEN:
    case GARAGE_HIDEOUT_ELEVEN:
    case GARAGE_HIDEOUT_TWELVE:
    case GARAGE_POLICE_IMPOUND_LA:
    case GARAGE_POLICE_IMPOUND_SF:
    case GARAGE_POLICE_IMPOUND_LV:
    case GARAGE_OPEN_FOR_LOW_RIDERS:
    case GARAGE_OPEN_FOR_STREET_RACERS:
    case GARAGE_OPEN_FOR_NORMAL_CARS:
    case GARAGE_HIDEOUT_THIRTEEN:
    case GARAGE_HIDEOUT_FOURTEEN:
    case GARAGE_HIDEOUT_FIFTEEN:
    case GARAGE_HIDEOUT_SIXTEEN:
    case GARAGE_CLOSE_WHEN_EMPTY:
    case GARAGE_HIDEOUT_SEVENTEEN:
    case GARAGE_HIDEOUT_EIGHTEEN:
        switch (GetState())
        {
        case GSTATE_OPEN:
        case GSTATE_CLOSING:
        case GSTATE_OPENING:
            SetState(GSTATE_CLOSING);
            break;
        }
        break;
    }
}

void CGarage::CenterCarInGarage(CVehicle *pVehicle)
{
    CVector CenterPoint, Diff;
    CVector OldCoors;
    float Dist;

    if (IsAnyOtherCarTouchingGarage(FindPlayerVehicle(-1, false)))
        return;
    if (IsAnyOtherPedTouchingGarage(FindPlayerPed(-1)))
        return;

    OldCoors = pVehicle->GetPosition();

    CenterPoint = CVector((MinX + MaxX) * 0.5f, (MinY + MaxY) * 0.5f, OldCoors.z);

    Diff = CenterPoint - OldCoors;
    Dist = Diff.Magnitude();

    if (Dist < 0.4f)
    {
        pVehicle->GetMatrix().tx = CenterPoint.x;
        pVehicle->GetMatrix().ty = CenterPoint.y;
    }
    else
    {
        pVehicle->GetMatrix().tx += Diff.x * (0.4f / Dist);
        pVehicle->GetMatrix().ty += Diff.y * (0.4f / Dist);
    }

    if (!IsEntityEntirelyInside3D(pVehicle, 0.3f))
    {
        pVehicle->SetPosition(OldCoors);
    }
}

void CGarage::FindDoorsWithGarage(CObject **ppDoor1, CObject **ppDoor2)
{
    *ppDoor1 = *ppDoor2 = NULL;

    Int8 OurIndex = this - CGarages::aGarages;

    float Dist1 = 99999.9f;
    float Dist2 = 99999.9f;
    CVector TestCoors = CVector(BaseX, BaseY, BaseZ);
    TestCoors += CVector(Delta1X, Delta1Y, 0.0f) * (Delta1Length * 0.5f);
    TestCoors += CVector(Delta2X, Delta2Y, 0.0f) * (Delta2Length * 0.5f);

    CObjectPool &ObjectPool = CPools::GetObjectPool();
    CObject *pObj;
    Int32 i = ObjectPool.GetSize();

    while (i--)
    {
        pObj = ObjectPool.GetSlot(i);

        if (pObj && pObj->m_Garage == OurIndex)
        {
            float Dist = (TestCoors - pObj->GetPosition()).Magnitude2D();

            if (*ppDoor1)
            {
                if (Dist < Dist1)
                {
                    *ppDoor2 = *ppDoor1;
                    Dist2 = Dist1;
                    *ppDoor1 = pObj;
                    Dist1 = Dist;
                }
                else if (Dist < Dist2 || *ppDoor2 == NULL)
                {
                    *ppDoor2 = pObj;
                    Dist2 = Dist;
                }
            }
            else
            {
                *ppDoor1 = pObj;
                Dist1 = Dist;
            }
        }
    }
}

bool CGarage::IsPointInsideGarage(CVector Point)
{
    float DotProd;

    if (Point.z < BaseZ)
        return false;
    if (Point.z > CeilingZ)
        return false;

    DotProd = (Point.x - BaseX) * Delta1X + (Point.y - BaseY) * Delta1Y;
    if (DotProd < 0.0f)
        return false;
    if (DotProd > Delta1Length)
        return false;

    DotProd = (Point.x - BaseX) * Delta2X + (Point.y - BaseY) * Delta2Y;
    if (DotProd < 0.0f)
        return false;
    if (DotProd > Delta2Length)
        return false;

    return true;
}

bool CGarage::IsPointInsideGarage(CVector Point, float Margin)
{
    float DotProd;

    if (Point.z < BaseZ - Margin)
        return false;
    if (Point.z > CeilingZ + Margin)
        return false;

    DotProd = (Point.x - BaseX) * Delta1X + (Point.y - BaseY) * Delta1Y;
    if (DotProd < -Margin)
        return false;
    if (DotProd > Delta1Length + Margin)
        return false;

    DotProd = (Point.x - BaseX) * Delta2X + (Point.y - BaseY) * Delta2Y;
    if (DotProd < -Margin)
        return false;
    if (DotProd > Delta2Length + Margin)
        return false;

    return true;
}

void CGarages::CloseHideOutGaragesBeforeSave()
{
    Int32 Index;

    for (Index = 0; Index < 50; Index++)
    {
        switch (aGarages[Index].Type)
        {
        case CGarage::GARAGE_HIDEOUT_ONE:
        case CGarage::GARAGE_HIDEOUT_TWO:
        case CGarage::GARAGE_HIDEOUT_THREE:
        case CGarage::GARAGE_HIDEOUT_FOUR:
        case CGarage::GARAGE_HIDEOUT_FIVE:
        case CGarage::GARAGE_HIDEOUT_SIX:
        case CGarage::GARAGE_HIDEOUT_SEVEN:
        case CGarage::GARAGE_HIDEOUT_EIGHT:
        case CGarage::GARAGE_HIDEOUT_NINE:
        case CGarage::GARAGE_HIDEOUT_TEN:
        case CGarage::GARAGE_HIDEOUT_ELEVEN:
        case CGarage::GARAGE_HIDEOUT_TWELVE:
        case CGarage::GARAGE_HIDEOUT_THIRTEEN:
        case CGarage::GARAGE_HIDEOUT_FOURTEEN:
        case CGarage::GARAGE_HIDEOUT_FIFTEEN:
        case CGarage::GARAGE_HIDEOUT_SIXTEEN:
        case CGarage::GARAGE_HIDEOUT_EIGHTEEN:
            if (aGarages[Index].GetState() != CGarage::GSTATE_CLOSED)
            {
                aGarages[Index].SetState(CGarage::GSTATE_CLOSED);
                aGarages[Index].StoreAndRemoveCarsForThisHideOut(
                    aCarsInSafeHouse[FindSafeHouseIndexForGarageType(aGarages[Index].Type)], 4);
                aGarages[Index].RemoveCarsBlockingDoorNotInside();
                aGarages[Index].Openness = 0.0f;
            }
            break;
        }
    }
}

Int32 CGarages::CountCarsInHideoutGarage(UInt8 Type)
{
    Int32 Result = 0, C;
    for (C = 0; C < 4; C++)
    {
        if (aCarsInSafeHouse[FindSafeHouseIndexForGarageType(Type)][C].ModelIndex)
            Result++;
    }
    return Result;
}

Int32 CGarage::FindMaxNumStoredCarsForGarage()
{
    if (Type == GARAGE_HIDEOUT_ONE)
        return 2;
    return 4;
}

void CGarages::StopCarFromBlowingUp(CAutomobile *pCar)
{
    pCar->m_BlowUpTimer = 0.0f;
    pCar->m_nHealth = MAX(pCar->m_nHealth, 300.0f);
    pCar->Damage.SetEngineStatus(MAX(275, pCar->Damage.GetEngineStatus()));
}

bool CGarages::IsPointWithinHideOutGarage(CVector &Point)
{
    Int32 Garage;

    for (Garage = 0; Garage < 50; Garage++)
    {
        switch (aGarages[Garage].Type)
        {
        case CGarage::GARAGE_HIDEOUT_ONE:
        case CGarage::GARAGE_HIDEOUT_TWO:
        case CGarage::GARAGE_HIDEOUT_THREE:
        case CGarage::GARAGE_HIDEOUT_FOUR:
        case CGarage::GARAGE_HIDEOUT_FIVE:
        case CGarage::GARAGE_HIDEOUT_SIX:
        case CGarage::GARAGE_HIDEOUT_SEVEN:
        case CGarage::GARAGE_HIDEOUT_EIGHT:
        case CGarage::GARAGE_HIDEOUT_NINE:
        case CGarage::GARAGE_HIDEOUT_TEN:
        case CGarage::GARAGE_HIDEOUT_ELEVEN:
        case CGarage::GARAGE_HIDEOUT_TWELVE:
        case CGarage::GARAGE_HIDEOUT_THIRTEEN:
        case CGarage::GARAGE_HIDEOUT_FOURTEEN:
        case CGarage::GARAGE_HIDEOUT_FIFTEEN:
        case CGarage::GARAGE_HIDEOUT_SIXTEEN:
        case CGarage::GARAGE_HIDEOUT_EIGHTEEN:
            if (aGarages[Garage].IsPointInsideGarage(Point))
                return true;
            break;
        }
    }
    return false;
}

bool CGarages::IsPointWithinAnyGarage(CVector &Point)
{
    Int32 Garage;

    for (Garage = 0; Garage < 50; Garage++)
    {
        switch (aGarages[Garage].Type)
        {
        case CGarage::GARAGE_NONE:
            break;
        default:
            if (aGarages[Garage].IsPointInsideGarage(Point))
                return true;
            break;
        }
    }
    return false;
}

Int32 CGarages::FindSafeHouseIndexForGarageType(Int32 GarageType)
{
    switch (GarageType)
    {
    case CGarage::GARAGE_HIDEOUT_ONE:
        return 0;
    case CGarage::GARAGE_HIDEOUT_TWO:
        return 1;
    case CGarage::GARAGE_HIDEOUT_THREE:
        return 2;
    case CGarage::GARAGE_HIDEOUT_FOUR:
        return 3;
    case CGarage::GARAGE_HIDEOUT_FIVE:
        return 4;
    case CGarage::GARAGE_HIDEOUT_SIX:
        return 5;
    case CGarage::GARAGE_HIDEOUT_SEVEN:
        return 6;
    case CGarage::GARAGE_HIDEOUT_EIGHT:
        return 7;
    case CGarage::GARAGE_HIDEOUT_NINE:
        return 8;
    case CGarage::GARAGE_HIDEOUT_TEN:
        return 9;
    case CGarage::GARAGE_HIDEOUT_ELEVEN:
        return 10;
    case CGarage::GARAGE_HIDEOUT_TWELVE:
        return 11;
    case CGarage::GARAGE_POLICE_IMPOUND_LA:
        return 12;
    case CGarage::GARAGE_POLICE_IMPOUND_SF:
        return 13;
    case CGarage::GARAGE_POLICE_IMPOUND_LV:
        return 14;
    case CGarage::GARAGE_HIDEOUT_THIRTEEN:
        return 15;
    case CGarage::GARAGE_HIDEOUT_FOURTEEN:
        return 16;
    case CGarage::GARAGE_HIDEOUT_FIFTEEN:
        return 17;
    case CGarage::GARAGE_HIDEOUT_SIXTEEN:
        return 18;
    case CGarage::GARAGE_HIDEOUT_EIGHTEEN:
        return 19;
    }
    return 0;
}

Int32 CGarages::FindGarageForObject(CObject *pObject)
{
    float ClosestDist = 99999.9f;
    Int32 ClosestGarage = -1;

    for (Int32 G = 0; G < NumGarages; G++)
    {
        if (aGarages[G].IsPointInsideGarage(pObject->GetPosition(), 7.0f))
        {
            CVector GarageCenter = CVector(aGarages[G].BaseX, aGarages[G].BaseY, aGarages[G].BaseZ);
            GarageCenter += CVector(aGarages[G].Delta1X, aGarages[G].Delta1Y, 0.0f) * (aGarages[G].Delta1Length * 0.5f);
            GarageCenter += CVector(aGarages[G].Delta2X, aGarages[G].Delta2Y, 0.0f) * (aGarages[G].Delta2Length * 0.5f);

            float Dist = (pObject->GetPosition() - GarageCenter).Magnitude();

            if (Dist < ClosestDist)
            {
                ClosestDist = Dist;
                ClosestGarage = G;
            }
        }
    }
    return ClosestGarage;
}

void CGarages::StoreCarInNearestImpoundingGarage(CVehicle *pVeh)
{
    Int32 ClosestGarage = -1;
    float ClosestDist = 99999.9f;

    for (Int32 Garage = 0; Garage < NumGarages; Garage++)
    {
        switch (aGarages[Garage].Type)
        {
        case CGarage::GARAGE_POLICE_IMPOUND_LA:
        case CGarage::GARAGE_POLICE_IMPOUND_SF:
        case CGarage::GARAGE_POLICE_IMPOUND_LV:
        {
            float Dist =
                (pVeh->GetPosition() - CVector(aGarages[Garage].BaseX, aGarages[Garage].BaseY, aGarages[Garage].BaseZ))
                    .Magnitude2D();

            if (Dist < ClosestDist)
            {
                ClosestDist = Dist;
                ClosestGarage = Garage;
            }
            break;
        }
        }
    }

    if (ClosestGarage >= 0)
    {
        Int32 NumCarsInGarage = 0;
        CStoredCar *aStoredCars = aCarsInSafeHouse[FindSafeHouseIndexForGarageType(aGarages[ClosestGarage].Type)];
        for (Int32 C = 0; C < 3; C++)
        {
            if (aStoredCars[C].ModelIndex)
                NumCarsInGarage++;
        }

        if (NumCarsInGarage == 3)
        {
            for (Int32 C = 0; C < 2; C++)
            {
                aStoredCars[C] = aStoredCars[C + 1];
            }
            NumCarsInGarage = 2;
        }

        aStoredCars[NumCarsInGarage].StoreCar(pVeh);
    }
}

void CObject::ProcessGarageDoorBehaviour()
{
    if (m_Garage < 0)
    {
        m_Garage = CGarages::FindGarageForObject(this);
    }

    if (m_Garage >= 0)
    {
        CVector BaseCoors = m_pRelatedDummy->GetPosition();
        float DoorHeight = CGarages::FindDoorHeightForMI(GetModelIndex());

        if (CGarages::aGarages[m_Garage].Flags.bRotatyDoor)
        {
            GetMatrix().tz = BaseCoors.z + DoorHeight * CGarages::aGarages[m_Garage].Openness * 0.48f;

            float Angle = CGarages::aGarages[m_Garage].Openness;
            if (CGarages::aGarages[m_Garage].Flags.bInvertRotation)
                Angle = -Angle;
            CGarage::BuildRotatedDoorMatrix(this, Angle);
        }
        else
        {
            switch (CGarages::aGarages[m_Garage].Type)
            {
            case CGarage::GARAGE_HIDEOUT_SEVENTEEN:
                GetMatrix().tz = BaseCoors.z - DoorHeight * CGarages::aGarages[m_Garage].Openness;
                break;
            case CGarage::GARAGE_HIDEOUT_EIGHTEEN:
                GetMatrix().tx = BaseCoors.x + CGarages::aGarages[m_Garage].Openness * GetMatrix().xx * -14.0f;
                break;
            default:
                GetMatrix().tz = BaseCoors.z + DoorHeight * CGarages::aGarages[m_Garage].Openness / 1.1f;
                break;
            }
        }

        m_nFlags.bUsesCollision = CGarages::aGarages[m_Garage].Flags.bShouldDoorsHaveCollision;

        UpdateRwMatrix();
        UpdateRwFrame();
    }
}

bool CGarages::IsModelIndexADoor(Int32 MI)
{
    if (MI < 0)
        return false;

    {
        CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(MI);
        if (!pModelInfo)
            return false;

        if (pModelInfo->AsAtomicModelInfoPtr() && pModelInfo->AsAtomicModelInfoPtr()->GetIsGarageDoor())
            return true;
    }
    return false;
}

void CGarages::AllRespraysCloseOrOpen(bool bOpen)
{
    for (Int32 Garage = 0; Garage < NumGarages; Garage++)
    {
        if (aGarages[Garage].Type == CGarage::GARAGE_RESPRAY)
        {
            if (bOpen)
                aGarages[Garage].State = CGarage::GSTATE_OPEN;
            else
                aGarages[Garage].State = CGarage::GSTATE_CLOSED;
        }
    }
}
