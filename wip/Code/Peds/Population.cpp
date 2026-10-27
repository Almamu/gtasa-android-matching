// Work in progress: 49 of the unit's functions match (counting header inlines); what's left:
// - not drafted: AddToPopulation (4204 bytes), AddPed, AddDeadPedInFrontOfCar, PedMICanBeCreatedAtThisAttractor,
//   CreateWaitingCoppers, AddPedInCar, PlaceMallPedsAsStationaryGroup, PlaceCouple, PopulateInterior,
//   GeneratePedsAtAttractors.
// - Update: only its tail call to GeneratePedsAtStartOfGame differs, an offset that follows the undrafted functions.
// - ManagePed: 692 bytes against 708, not compared in detail.
// - TestSafeForRealObject: 572 against 576.
// - ConvertAllObjectsToDummyObjects: the original's size; the original predicates the ConvertToDummyObject call
//   (itt eq; blxeq), ours branches.
// - PickRandomCar: the original's size; the original tests bOnlyPickNormalCars with cmp #1, ours with cbz.
// - PickRiotRoadBlockCar: ours inlines PickRandomCar (696 bytes against 268); the original calls it.
// - ChooseCivilianOccupation (464 against 540), ChooseCivilianCoupleOccupations (224 against 228),
//   ChooseCivilianOccupationForVehicle (432 against 436): first drafts.
// - UpdatePedCount (148 against 344): the original loads and stores all four ped flag words, and keeps one block per
//   counter; ours merges them.
// - AddPedAtAttractor: 388 against 376, first draft.
#include "population.h"
#include "../Animation/CutsceneMgr.h"
#include "../Control/darkel.h"
#include "../Control/gangwars.h"
#include "../Collision/ColPoint.h"
#include "../Collision/Collision.h"
#include "../Control/cheat.h"
#include "../Control/script.h"
#include "../Core/Camera.h"
#include "../Core/Clock.h"
#include "../Core/SurfaceTable.h"
#include "../Core/General.h"
#include "../Core/ModelIndices.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/DummyObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/copped.h"
#include "../Renderer/2DEffect.h"
#include "../Vehicles/Vehicle.h"
#include "../Peds/PopCycle.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/glass.h"
#include "../Renderer/specialfx.h"
#include "../Renderer/weather.h"
#include "../Renderer/zonecull.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../Task/TaskSecondary.h"
#include "../Task/TaskTypes.h"
#include "Gangs.h"
#include "../Event/Events.h"
#include "../Peds/PedAttractor.h"
#include "../Task/TaskGoTo.h"
#include <float.h>
#include <string.h>

int32 CPopulation::ms_nNumCivMale;
int32 CPopulation::ms_nNumCivFemale;
int32 CPopulation::ms_nNumCop;
int32 CPopulation::ms_nNumEmergency;
int32 CPopulation::ms_nNumGang[10];
int32 CPopulation::ms_nNumDealers;
int32 CPopulation::ms_nTotalCarPassengerPeds;
int32 CPopulation::ms_nTotalCivPeds;
int32 CPopulation::ms_nTotalGangPeds;
int32 CPopulation::ms_nTotalPeds;
int32 CPopulation::ms_nTotalMissionPeds;
UInt8 CPopulation::m_CountDownToPedsAtStart;
bool CPopulation::m_bIsHospital;
bool CPopulation::m_bDontCreateRandomGangMembers;
bool CPopulation::m_bOnlyCreateRandomGangMembers;
bool CPopulation::m_bDontCreateRandomCops;
bool CPopulation::m_bMoreCarsAndFewerPeds;
CVector CPopulation::RegenerationPoint_a;
CVector CPopulation::RegenerationPoint_b;
CVector CPopulation::RegenerationFront;
bool CPopulation::bZoneChangeHasHappened;
bool CPopulation::bInPoliceStation;
Int32 CPopulation::NumMiamiViceCops;
Int32 CPopulation::CurrentWorldZone;
UInt16 CPopulation::m_PedGroups[57][21];
UInt16 CPopulation::m_CarGroups[34][23];
Int16 CPopulation::m_nNumPedsInGroup[57];
Int16 CPopulation::m_nNumCarsInGroup[34];
CLoadedCarGroup CPopulation::m_LoadedGangCars[11];
CLoadedCarGroup CPopulation::m_AppropriateLoadedCars;
CLoadedCarGroup CPopulation::m_InAppropriateLoadedCars;
CLoadedCarGroup CPopulation::m_LoadedBoats;

float CPopulation::PedDensityMultiplier = 1.0f;
Int32 CPopulation::m_AllRandomPedsThisType = -1;
Int32 CPopulation::MaxNumberOfPedsInUse = 25;
Int32 CPopulation::NumberOfPedsInUseInterior = 40;
UInt32 CPopulation::m_TranslationArray[33][3] = {
    {0, 1, 2},    {3, 4, 5},    {6, 7, 8},    {9, 9, 9},    {10, 10, 10}, {11, 12, 13}, {14, 15, 16},
    {17, 18, 19}, {20, 21, 22}, {23, 24, 25}, {26, 27, 28}, {29, 29, 29}, {30, 31, 32}, {33, 34, 35},
    {36, 37, 38}, {39, 39, 39}, {40, 40, 40}, {41, 41, 41}, {42, 42, 42}, {43, 43, 43}, {44, 44, 44},
    {45, 45, 45}, {46, 46, 46}, {47, 47, 47}, {48, 48, 48}, {49, 49, 49}, {50, 50, 50}, {51, 51, 51},
    {52, 52, 52}, {53, 53, 53}, {54, 54, 54}, {55, 55, 55}, {56, 56, 56},
};

void CPopulation::Initialise()
{
    ms_nNumCivMale = 0;
    ms_nNumCivFemale = 0;
    ms_nNumCop = 0;
    ms_nNumEmergency = 0;
    for (Int32 C = 0; C < 10; C++)
    {
        ms_nNumGang[C] = 0;
    }
    ms_nTotalCarPassengerPeds = 0;
    ms_nTotalCivPeds = 0;
    ms_nTotalGangPeds = 0;
    ms_nTotalPeds = 0;
    ms_nTotalMissionPeds = 0;

    m_CountDownToPedsAtStart = 5;

    m_bIsHospital = false;

    bZoneChangeHasHappened = false;

    PedDensityMultiplier = 1.0f;
    m_AllRandomPedsThisType = -1;
    MaxNumberOfPedsInUse = 25;
    NumberOfPedsInUseInterior = 40;
    bInPoliceStation = false;
    m_bDontCreateRandomGangMembers = false;
    m_bOnlyCreateRandomGangMembers = false;
    m_bDontCreateRandomCops = false;
    m_bMoreCarsAndFewerPeds = false;

    LoadPedGroups();
    LoadCarGroups();
}

void CPopulation::Shutdown()
{
}

void CPopulation::Update(bool bAddPeds)
{
    switch (CWeather::WeatherRegion)
    {
    case WEATHER_REGION_DEFAULT:
    case WEATHER_REGION_LA:
    case WEATHER_REGION_DESERT:
        CurrentWorldZone = 0;
        break;
    case WEATHER_REGION_SF:
        CurrentWorldZone = 1;
        break;
    case WEATHER_REGION_VEGAS:
        CurrentWorldZone = 2;
        break;
    }

    ManagePopulation();
    RemovePedsIfThePoolGetsFull();

    if (m_CountDownToPedsAtStart)
    {
        if (--m_CountDownToPedsAtStart == 0)
            GeneratePedsAtStartOfGame();
    }
    else
    {
        ms_nTotalCivPeds = ms_nNumCivMale + ms_nNumCivFemale;
        ms_nTotalGangPeds = 0;
        for (Int32 C = 0; C < 10; C++)
        {
            ms_nTotalGangPeds += ms_nNumGang[C];
        }
        ms_nTotalPeds = ms_nTotalGangPeds + ms_nTotalCivPeds + ms_nNumCop + ms_nNumEmergency;

        if (!CCutsceneMgr::IsCutsceneProcessing() && bAddPeds)
        {
            bool bMorePedsNeeded =
                AddToPopulation(TheCamera.GenerationDistMultiplier * 42.5f * PedCreationDistMultiplier(),
                                TheCamera.GenerationDistMultiplier * 50.5f * PedCreationDistMultiplier(),
                                25.0f * PedCreationDistMultiplier() - 10.0f, 25.0f * PedCreationDistMultiplier());

            if (bMorePedsNeeded)
            {
                GeneratePedsAtAttractors(FindPlayerCentreOfWorld(CWorld::PlayerInFocus),
                                         TheCamera.GenerationDistMultiplier * 42.5f * PedCreationDistMultiplier(),
                                         TheCamera.GenerationDistMultiplier * 50.5f * PedCreationDistMultiplier(),
                                         25.0f * PedCreationDistMultiplier() - 10.0f,
                                         25.0f * PedCreationDistMultiplier(), CGame::currArea ? 7 : -1, 1);
            }
        }
    }
}

void CPopulation::GeneratePedsAtStartOfGame()
{
    Int16 Tries;

    for (Tries = 0; Tries < 100; Tries++)
    {
        ms_nTotalCivPeds = ms_nNumCivMale + ms_nNumCivFemale;
        ms_nTotalGangPeds = 0;
        for (Int32 C = 0; C < 10; C++)
        {
            ms_nTotalGangPeds += ms_nNumGang[C];
        }
        ms_nTotalPeds =
            ms_nTotalCivPeds + ms_nTotalGangPeds + ms_nNumCop + ms_nNumEmergency - ms_nTotalCarPassengerPeds;

        AddToPopulation(10.0f, 50.5f * PedCreationDistMultiplier(), 10.0f, 50.5f * PedCreationDistMultiplier());
    }

    m_bIsHospital = false;

    GeneratePedsAtAttractors(FindPlayerCentreOfWorld(CWorld::PlayerInFocus), 10.0f, 50.5f * PedCreationDistMultiplier(),
                             10.0f, 50.5f * PedCreationDistMultiplier(), -1, 1);
}

float CPopulation::FindDummyDistForModel(Int32 ModelIndex)
{
    if (ModelIndex == MI_SAMSITE || ModelIndex == MI_SAMSITE2)
        return 750.0f;
    return 80.0f;
}

void CPopulation::ManageObject(CObject *pObj, const CVector &vecCentre)
{
    if (pObj->CanBeDeleted())
    {
        CVector vecTargetObject = pObj->GetPosition() - vecCentre;
        float fDistance = vecTargetObject.Magnitude();

        if (pObj->ObjectCreatedBy == TEMP_OBJECT)
        {
            if (pObj->GetModelIndex() == MI_ROADWORKBARRIER1 || pObj->GetModelIndex() == MI_ROADBLOCKFUCKEDCAR1 ||
                pObj->GetModelIndex() == MI_ROADBLOCKFUCKEDCAR2 || pObj->GetModelIndex() == MI_BEACHBALL)
            {
                if (fDistance > 120.0f)
                {
                    CWorld::Remove(pObj);
                    delete pObj;
                }
            }
            else if (pObj->GetModelIndex() >= MI_BEACHTOWEL01 && pObj->GetModelIndex() <= MI_BEACHTOWEL04)
            {
                if (fDistance > 85.5f || (fDistance > 35.0f && !pObj->GetIsOnScreen()))
                {
                    CWorld::Remove(pObj);
                    delete pObj;
                }
            }
            else
            {
                if (fDistance > 75.5f || (fDistance > 25.0f && pObj->GetIsOnScreen() != true) ||
                    CTimer::GetTimeInMilliseconds() > pObj->m_nEndOfLifeTime)
                {
                    CWorld::Remove(pObj);
                    delete pObj;
                }
                else if (pObj->GetRwObject())
                {
                    if (RwObjectGetType(pObj->GetRwObject()) == rpCLUMP)
                    {
                        if (pObj->m_nObjectFlags.bFadeOut)
                        {
                            if (CVisibilityPlugins::GetClumpAlpha((RpClump *)pObj->GetRwObject()) == 0 ||
                                !pObj->IsVisible())
                            {
                                CWorld::Remove(pObj);
                                delete pObj;
                            }
                        }
                    }
                }
            }
        }
        else
        {
            float fResetDist;
            if (pObj->GetRelatedDummy())
            {
                CVector vecResetDist = pObj->GetRelatedDummy()->GetPosition() - vecCentre;
                fResetDist = vecResetDist.Magnitude();
            }
            else
            {
                fResetDist = 100000.0f;
            }

            if (fDistance > FindDummyDistForModel(pObj->GetModelIndex()) &&
                fResetDist > FindDummyDistForModel(pObj->GetModelIndex()))
            {
                ConvertToDummyObject(pObj);
            }
        }
    }
}

void CPopulation::ManageDummy(CDummy *pDummy, const CVector &vecCentre)
{
    if (pDummy->IsInCurrentArea())
    {
        if (pDummy->m_nFlags.bIsVisible)
        {
            float fDistance = (pDummy->GetPosition() - vecCentre).Magnitude();

            if (fDistance < FindDummyDistForModel(pDummy->GetModelIndex()))
            {
                ConvertToRealObject((CDummyObject *)pDummy);
            }
        }
    }
}

void CPopulation::ManagePed(CPed *pPed, const CVector &vecCentre)
{
    if (pPed->IsPlayer())
        return;

    if (pPed->CanBeDeleted() && !pPed->m_nPedFlags.bInVehicle &&
        !(pPed->m_pAttachToEntity && pPed->m_pAttachToEntity->GetType() == ENTITY_TYPE_VEHICLE))
    {
        int32 timeSinceDead = CTimer::GetTimeInMilliseconds() - pPed->m_nTimeOfDeath;
        if (pPed->GetPedState() == PED_DEAD &&
            (timeSinceDead > 30000 || (CDarkel::FrenzyOnGoing() && timeSinceDead > 15000) ||
             (timeSinceDead > 8000 && CGangWars::GangWarFightingGoingOn() == true)))
        {
            pPed->m_nPedFlags.bFadeOut = true;
        }

        if (pPed->m_nPedFlags.bFadeOut && CVisibilityPlugins::GetClumpAlpha((RpClump *)pPed->GetRwObject()) == 0)
        {
            RemovePed(pPed);
        }
        else
        {
            float DiffX = pPed->GetPosition().x - vecCentre.x;
            float DiffY = pPed->GetPosition().y - vecCentre.y;
            float Dist = CMaths::Sqrt(DiffX * DiffX + DiffY * DiffY);
            bool bRemovePed = false;

            {
                float fDist = pPed->fRemoveRangeMultiplier * Dist;
                if (pPed->GetPedType() >= PEDTYPE_GANG1 && pPed->GetPedType() <= PEDTYPE_GANG10)
                {
                    fDist -= 30.0f;
                }
                else if (pPed->m_nPedFlags.bDeadPedInFrontOfCar && pPed->m_pMyAccidentVehicle)
                {
                    fDist = 0.0f;
                }

                if (TheCamera.GenerationDistMultiplier <= 0.0001f)
                    return;

                if (fDist > 105.0f * TheCamera.GenerationDistMultiplier * PedCreationDistMultiplier())
                {
                    bRemovePed = true;
                }
                else if (!pPed->m_nPedFlags.bCullExtraFarAway &&
                         fDist > 75.5f * PedCreationDistMultiplier() * TheCamera.GenerationDistMultiplier)
                {
                    bRemovePed = true;
                }
                else if (fDist > 25.0f * PedCreationDistMultiplier())
                {
                    bool bPedIsOnScreen = pPed->GetIsOnScreen();

                    if (!bPedIsOnScreen && CTimer::GetTimeInMilliseconds() > pPed->DontUseSmallerRemovalRange)
                    {
                        // the camera modes are literals: no enum for them is in the DWARF
                        if (TheCamera.Cams[TheCamera.ActiveCam].Mode != 7 &&
                            TheCamera.Cams[TheCamera.ActiveCam].Mode != 39 &&
                            TheCamera.Cams[TheCamera.ActiveCam].Mode != 46)
                        {
                            if (!TheCamera.Cams[TheCamera.ActiveCam].LookingLeft &&
                                !TheCamera.Cams[TheCamera.ActiveCam].LookingRight &&
                                !TheCamera.Cams[TheCamera.ActiveCam].LookingBehind)
                            {
                                bRemovePed = true;
                            }
                        }
                    }

                    if (bPedIsOnScreen == true)
                    {
                        pPed->DontUseSmallerRemovalRange =
                            CTimer::GetTimeInMilliseconds() + (pPed->GetPedType() == PEDTYPE_COP ? 10000 : 4000);
                    }
                }
                else
                {
                    pPed->DontUseSmallerRemovalRange =
                        CTimer::GetTimeInMilliseconds() + (pPed->GetPedType() == PEDTYPE_COP ? 10000 : 4000);
                }
            }

            if (bRemovePed == true)
            {
                if (pPed->GetIsOnScreen() == true)
                    pPed->m_nPedFlags.bFadeOut = true;
                else
                    RemovePed(pPed);
            }
        }
    }
}

void CPopulation::ManageAllPopulation()
{
    CVector vecCentre = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);

    CObject *pObjHeld = NULL;
    CTask *pTask = FindPlayerPed(0)->GetPedIntelligence()->GetTaskHold(false);
    if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_HOLD_ENTITY)
    {
        if (((CTaskSimpleHoldEntity *)pTask)->GetEntityBeingHeld()->GetIsTypeObject())
            pObjHeld = (CObject *)((CTaskSimpleHoldEntity *)pTask)->GetEntityBeingHeld();
    }

    CObjectPool &objectPool = CPools::GetObjectPool();
    int32 i = objectPool.GetSize();
    while (i--)
    {
        CObject *pObject = objectPool.GetSlot(i);
        if (pObject && pObject != pObjHeld)
            ManageObject(pObject, vecCentre);
    }

    CDummyPool &dummyPool = CPools::GetDummyPool();
    i = dummyPool.GetSize();
    while (i--)
    {
        CDummy *pDummy = dummyPool.GetSlot(i);
        if (pDummy)
            ManageDummy(pDummy, vecCentre);
    }
}

void CPopulation::ManagePopulation()
{
    CVector vecCentre;
    CVector vecTargetObject, vecResetDist;
    CVector vecTargetPed;
    CPedPool &pPedPool = CPools::GetPedPool();
    CDummyPool &pDummyPool = CPools::GetDummyPool();
    CObjectPool &pObjPool = CPools::GetObjectPool();
    CPed *pPed;
    CDummy *pDummy;
    CObject *pObj;
    Int32 CurrSlot;
    Int16 Batch;
    int32 PoolSize;

    Batch = CTimer::m_FrameCounter & 31;

    vecCentre = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);

    PoolSize = pObjPool.GetSize();
    for (CurrSlot = PoolSize * Batch / 32; CurrSlot < PoolSize * (Batch + 1) / 32; CurrSlot++)
    {
        pObj = pObjPool.GetSlot(CurrSlot);
        if (pObj)
            ManageObject(pObj, vecCentre);
    }

    PoolSize = pDummyPool.GetSize();
    for (CurrSlot = PoolSize * Batch / 32; CurrSlot < PoolSize * (Batch + 1) / 32; CurrSlot++)
    {
        pDummy = pDummyPool.GetSlot(CurrSlot);
        if (pDummy)
            ManageDummy(pDummy, vecCentre);
    }

    CurrSlot = pPedPool.GetSize();
    while (CurrSlot--)
    {
        pPed = pPedPool.GetSlot(CurrSlot);
        if (pPed)
            ManagePed(pPed, vecCentre);
    }
}

Int32 CPopulation::FindNumberOfPedsWeCanPlaceOnBenches()
{
    Int32 ReturnVal;
    Int32 MaxNumCivilians = MIN(CPopCycle::m_NumOther_Peds, MaxNumberOfPedsInUse);
    MaxNumCivilians = PedDensityMultiplier * FindPedDensityMultiplierCullZone() * MaxNumCivilians;

    if (CGame::currArea)
    {
        MaxNumCivilians = NumberOfPedsInUseInterior;
    }

    ReturnVal = MaxNumCivilians - ms_nNumCivMale - ms_nNumCivFemale;

    ReturnVal += 2;

    return ReturnVal;
}

float CPopulation::FindPedDensityMultiplierCullZone()
{
    if (CCullZones::FewerPeds())
        return 0.6f;
    return 1.0f;
}

void CPopulation::RemovePedsIfThePoolGetsFull()
{
    if ((CTimer::m_FrameCounter & 7) == 5)
    {
        CPedPool &pool = CPools::GetPedPool();

        if (pool.GetNoOfFreeSpaces() < 8)
        {
            int32 i;
            CPed *pPed;
            float NearestDist, Dist;
            CPed *pNearestPed;

            NearestDist = 10000000.0f;
            pNearestPed = NULL;
            i = pool.GetSize();
            while (i--)
            {
                pPed = pool.GetSlot(i);
                if (pPed)
                {
                    if (pPed->CanBeDeleted())
                    {
                        Dist = (TheCamera.GetPosition() - pPed->GetPosition()).Magnitude();
                        if (Dist < NearestDist)
                        {
                            NearestDist = Dist;
                            pNearestPed = pPed;
                        }
                    }
                }
            }

            if (pNearestPed)
            {
                CWorld::Remove(pNearestPed);
                delete pNearestPed;
            }
        }
    }
}

void CPopulation::RemoveAllRandomPeds()
{
    CPedPool &pool = CPools::GetPedPool();

    int32 i = pool.GetSize();
    while (i--)
    {
        CPed *pPed = pool.GetSlot(i);
        if (pPed)
        {
            if (pPed->CanBeDeleted())
            {
                CWorld::Remove(pPed);
                delete pPed;
            }
        }
    }
}

void CPopulation::ConvertAllObjectsToDummyObjects()
{
    int32 i = CPools::GetObjectPool().GetSize();
    while (i--)
    {
        CObject *pObj = CPools::GetObjectPool().GetSlot(i);
        if (pObj && pObj->ObjectCreatedBy == GAME_OBJECT)
        {
            ConvertToDummyObject(pObj);
        }
    }
}

void CPopulation::ConvertToRealObject(CDummyObject *pDummyObject)
{
    CObject *pObject;

    if (TestSafeForRealObject(pDummyObject) == true)
    {
        pObject = pDummyObject->CreateObject();
        if (pObject)
        {
            CWorld::Remove(pDummyObject);
            pDummyObject->m_nFlags.bIsVisible = false;

            pDummyObject->ResolveReferences();

            pObject->SetRelatedDummy(pDummyObject);

            CWorld::Add(pObject);

            if (CGlass::IsObjectGlass(pObject) && !CGlass::GlassObjectKeepsOwnModel(pObject))
            {
                pObject->m_nFlags.bIsVisible = false;
            }
            else if (pObject->GetModelIndex() == MI_BUOY || pObject->m_nPhysicalFlags.bNeverGoStatic)
            {
                pObject->SetIsStatic(false);
                pObject->SetMoveSpeed(0.0f, 0.0f, -0.001f);
                pObject->m_nPhysicalFlags.bForceFullWaterCheck = true;
                pObject->AddToMovingList();
            }
        }
    }
}

void CPopulation::ConvertToDummyObject(CObject *pObject)
{
    CDummyObject *pDummyObject = pObject->GetRelatedDummy();

    if (pDummyObject)
    {
        if (!TestRoomForDummyObject(pObject))
            return;

        pDummyObject->m_nFlags.bIsVisible = true;
        pDummyObject->UpdateFromObject(pObject);
    }

    // a bug in the original: this runs without a related dummy too, and writes through the null pointer for glass
    if (CGlass::IsObjectGlass(pObject) && !CGlass::GlassObjectKeepsOwnModel(pObject))
    {
        pDummyObject->m_nFlags.bIsVisible = false;
    }

    CWorld::Remove(pObject);
    delete pObject;

    if (pDummyObject)
    {
        CWorld::Add(pDummyObject);
    }
}

bool CPopulation::TestRoomForDummyObject(CObject *pObject)
{
    Int16 Num;
    CVector Center;
    Center = pObject->GetRelatedDummy()->GetBoundCentre();
    float Radius = CModelInfo::GetModelInfo(pObject->GetModelIndex())->GetColModel().GetBoundRadius();

    CWorld::FindObjectsKindaColliding(Center, Radius, false, &Num, 2, NULL, false, true, true, false, false);

    if (Num)
        return false;

    return true;
}

bool CPopulation::TestSafeForRealObject(CDummyObject *pDummy)
{
    CColModel &cCol = CModelInfo::GetColModel(pDummy->GetModelIndex());
    int32 nLeft = MAX((Int32)CMaths::Floor((pDummy->GetPosition().x - cCol.GetBoundRadius()) / 50.0f + 60.0f), 0);
    int32 nBottom = MAX((Int32)CMaths::Floor((pDummy->GetPosition().y - cCol.GetBoundRadius()) / 50.0f + 60.0f), 0);
    int32 nRight = MIN((Int32)CMaths::Floor((pDummy->GetPosition().x + cCol.GetBoundRadius()) / 50.0f + 60.0f), 120);
    int32 nTop = MIN((Int32)CMaths::Floor((pDummy->GetPosition().y + cCol.GetBoundRadius()) / 50.0f + 60.0f), 120);

    CVector centre;
    float radius = cCol.GetBoundRadius();
    pDummy->GetBoundCentre(centre);

    int32 nNoOfCollisions;
    static CColPoint aTempColPoints[32];

    for (int32 y = nBottom; y <= nTop; y++)
    {
        for (int32 x = nLeft; x <= nRight; x++)
        {
            CPtrNode *pNode = CWorld::GetRepeatSector(x, y).GetOverlapVehiclePtrList().GetHeadPtr();
            while (pNode)
            {
                CEntity *pEntity = (CEntity *)pNode->GetPtr();
                pNode = pNode->GetNextPtr();

                if (pEntity->GetScanCode() != CWorld::GetCurrentScanCode() && pEntity->GetIsTouching(centre, radius))
                {
                    pEntity->SetScanCode(CWorld::GetCurrentScanCode());
                    nNoOfCollisions =
                        CCollision::ProcessColModels(pDummy->GetMatrix(), cCol, pEntity->GetMatrix(),
                                                     pEntity->GetColModel(), aTempColPoints, NULL, NULL, false);
                    if (nNoOfCollisions > 0)
                        return false;
                }
            }
        }
    }

    return true;
}

int32 CPopulation::ChoosePolicePedOccupation()
{
    return 0;
}

bool8 CPopulation::ArePedStatsCompatible(int32 pedStat1, int32 pedStat2)
{
    // FAKEMATCH (#570): the low-stat test only compiles to the original's unsigned compare with these casts (a range test
    // gives the right compare but a signed one)
    if ((UInt32)pedStat1 < PEDSTAT_GANG1 || (UInt32)pedStat2 < PEDSTAT_GANG1 || pedStat1 == PEDSTAT_TRAMP_MALE ||
        pedStat2 == PEDSTAT_TRAMP_MALE || pedStat1 == PEDSTAT_TRAMP_FEMALE || pedStat2 == PEDSTAT_TRAMP_FEMALE ||
        pedStat1 == PEDSTAT_TOURIST || pedStat2 == PEDSTAT_TOURIST || pedStat1 == PEDSTAT_PROSTITUTE ||
        pedStat2 == PEDSTAT_PROSTITUTE || pedStat1 == PEDSTAT_CRIMINAL || pedStat2 == PEDSTAT_CRIMINAL ||
        pedStat1 == PEDSTAT_BUSKER || pedStat2 == PEDSTAT_BUSKER || pedStat1 == PEDSTAT_TAXIDRIVER ||
        pedStat2 == PEDSTAT_TAXIDRIVER || pedStat1 == PEDSTAT_PSYCHO || pedStat2 == PEDSTAT_PSYCHO ||
        pedStat1 == PEDSTAT_STEWARD || pedStat2 == PEDSTAT_STEWARD || pedStat1 == PEDSTAT_SPORTSFAN ||
        pedStat2 == PEDSTAT_SPORTSFAN || pedStat1 == PEDSTAT_SHOPPER || pedStat2 == PEDSTAT_SHOPPER ||
        pedStat1 == PEDSTAT_OLDSHOPPER || pedStat2 == PEDSTAT_OLDSHOPPER || pedStat1 == PEDSTAT_BEACH_GUY ||
        pedStat2 == PEDSTAT_BEACH_GUY || pedStat1 == PEDSTAT_BEACH_GIRL || pedStat2 == PEDSTAT_BEACH_GIRL ||
        pedStat1 == PEDSTAT_SKATER || pedStat2 == PEDSTAT_SKATER || pedStat1 == PEDSTAT_STD_MISSION ||
        pedStat2 == PEDSTAT_STD_MISSION || pedStat1 == PEDSTAT_COWARD || pedStat2 == PEDSTAT_COWARD)
        return false;

    if ((pedStat1 >= PEDSTAT_GANG1 && pedStat1 <= PEDSTAT_GANG7) ||
        (pedStat2 >= PEDSTAT_GANG1 && pedStat2 <= PEDSTAT_GANG7))
        return false;

    if (pedStat1 == PEDSTAT_OLD_GUY || pedStat1 == PEDSTAT_OLD_GIRL)
    {
        if (pedStat2 == PEDSTAT_OLD_GUY || pedStat2 == PEDSTAT_OLD_GIRL)
            return true;
        return false;
    }

    return true;
}

bool CPopulation::PedMICanBeCreatedAtAttractor(Int32 MI)
{
    switch (((CPedModelInfo *)CModelInfo::GetModelInfo(MI))->GetDefaultPedType())
    {
    case PEDTYPE_DEALER:
    case PEDTYPE_MEDIC:
    case PEDTYPE_FIRE:
    case PEDTYPE_CRIMINAL:
    case PEDTYPE_BUM:
    case PEDTYPE_PROSTITUTE:
        return false;
    default:
        return true;
    }
}

bool CPopulation::PedMICanBeCreatedInInterior(Int32 MI)
{
    switch (((CPedModelInfo *)CModelInfo::GetModelInfo(MI))->GetDefaultPedType())
    {
    case PEDTYPE_COP:
    case PEDTYPE_GANG1:
    case PEDTYPE_GANG2:
    case PEDTYPE_GANG3:
    case PEDTYPE_GANG4:
    case PEDTYPE_GANG5:
    case PEDTYPE_GANG6:
    case PEDTYPE_GANG7:
    case PEDTYPE_GANG8:
    case PEDTYPE_GANG9:
    case PEDTYPE_GANG10:
    case PEDTYPE_DEALER:
    case PEDTYPE_MEDIC:
    case PEDTYPE_FIRE:
    case PEDTYPE_CRIMINAL:
    case PEDTYPE_BUM:
    case PEDTYPE_PROSTITUTE:
        return false;
    default:
        return true;
    }
}

int32 CPopulation::ChooseCivilianOccupation(bool bMustBeMale, bool bMustBeFemale, Int32 MustHaveAnimGroup,
                                            Int32 AvoidThisOccupation, Int32 compatibleWithThisPedStat,
                                            bool bOnlyOnFoots, bool bTestForUsedOccupations, bool bAtAttractor,
                                            char *pAttractorScriptName)
{
    Int32 MaxUsage = (CGame::currArea && NumberOfPedsInUseInterior > 20) ? 5 : 3;

    if (!bTestForUsedOccupations)
        MaxUsage = 7;

    for (Int32 Usage = 0; Usage < MaxUsage; Usage++)
    {
        for (Int32 i = 0; i < 8; i++)
        {
            Int32 MI = CStreaming::ms_pedsLoaded[i];
            if (MI >= 0 && CStreaming::HasModelLoaded(MI) && MI != AvoidThisOccupation &&
                CModelInfo::GetModelInfo(MI)->GetNumRefs() == Usage)
            {
                CPedModelInfo *pModelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(MI);
                if (!CPopCycle::PedIsAcceptableInCurrentZone(MI) && CGame::currArea == 0)
                    continue;
                if (bOnlyOnFoots == true && !pModelInfo->GetFlag(0x1000))
                    continue;
                if (bMustBeMale == true && pModelInfo->GetDefaultPedType() != PEDTYPE_CIVMALE)
                    continue;
                if (bMustBeFemale == true && pModelInfo->GetDefaultPedType() != PEDTYPE_CIVFEMALE)
                    continue;
                if (MustHaveAnimGroup >= 0 && pModelInfo->GetMotionAnimGroup() != MustHaveAnimGroup)
                    continue;
                if (bAtAttractor == true && (!PedMICanBeCreatedAtAttractor(MI) ||
                                             PedMICanBeCreatedAtThisAttractor(MI, pAttractorScriptName) != true))
                    continue;
                if (CGame::currArea && !PedMICanBeCreatedInInterior(MI))
                    continue;
                if (compatibleWithThisPedStat >= 0 &&
                    !ArePedStatsCompatible(pModelInfo->GetDefaultPedStats(), compatibleWithThisPedStat))
                    continue;
                if (CWeather::Rain < 0.1f || !IsSunbather(MI))
                    return MI;
            }
        }
    }

    return bTestForUsedOccupations ? -1 : 7;
}

void CPopulation::ChooseCivilianCoupleOccupations(Int32 &iPedMaleOccupation, Int32 &iPedFemaleOccupation)
{
    bool bFirstIsMale = true;
    bool bSecondIsMale = false;

    if (CWeather::WeatherRegion == WEATHER_REGION_SF && (CGeneral::GetRandomNumber() & 16))
    {
        bFirstIsMale = bSecondIsMale = (CGeneral::GetRandomNumber() & 32) != 0;
    }

    iPedMaleOccupation = ChooseCivilianOccupation(bFirstIsMale, bSecondIsMale, -1, -1, -1, false, true, false, NULL);

    if (iPedMaleOccupation >= 0)
    {
        iPedFemaleOccupation = ChooseCivilianOccupation(
            bSecondIsMale, bFirstIsMale, -1, iPedMaleOccupation,
            ((CPedModelInfo *)CModelInfo::GetModelInfo(iPedMaleOccupation))->GetDefaultPedStats(), false, true, false,
            NULL);
    }

    if (iPedFemaleOccupation > -1)
    {
        CPedModelInfo *pMaleModelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(iPedMaleOccupation);
        CPedModelInfo *pFemaleModelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(iPedFemaleOccupation);

        if (pMaleModelInfo->GetDefaultPedStats() == PEDSTAT_SKATER)
        {
            if (pFemaleModelInfo->GetDefaultPedStats() != PEDSTAT_SKATER)
            {
                iPedFemaleOccupation = -1;
                iPedMaleOccupation = -1;
            }
        }
        else if (pFemaleModelInfo->GetDefaultPedStats() == PEDSTAT_SKATER)
        {
            iPedFemaleOccupation = -1;
            iPedMaleOccupation = -1;
        }
    }
}

int32 CPopulation::ChooseCivilianOccupationForVehicle(bool bMustBeMale, CVehicle *pVeh)
{
    Int32 Usage, i;
    Int32 MI;

    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVeh->GetModelIndex());
    Int32 VehicleList = pModelInfo->GetVehicleList();

    if (VehicleList != -1)
    {
        for (Int32 Pass = 0; Pass < 2; Pass++)
        {
            for (Usage = 0; Usage < 5; Usage++)
            {
                for (i = 0; i < 8; i++)
                {
                    MI = CStreaming::ms_pedsLoaded[i];
                    if (MI >= 0 && CStreaming::HasModelLoaded(MI) &&
                        (Usage == 4 || CModelInfo::GetModelInfo(MI)->GetNumRefs() == Usage))
                    {
                        CPedModelInfo *pModelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(MI);
                        if (CCheat::IsPopulationCheatActive() || (CPopCycle::PedIsAcceptableInCurrentZone(MI) == true &&
                                                                  pModelInfo->CanPedDriveCars(1 << VehicleList)))
                        {
                            if (bMustBeMale == true && pModelInfo->GetDefaultPedType() != PEDTYPE_CIVMALE)
                                continue;
                            if (Pass == 1)
                                return MI;
                            bool bAlreadyInCar = pVeh->pDriver && MI == pVeh->pDriver->GetModelIndex();
                            bAlreadyInCar |= (pVeh->pPassengers[0] && MI == pVeh->pPassengers[0]->GetModelIndex()) |
                                             (pVeh->pPassengers[1] && MI == pVeh->pPassengers[1]->GetModelIndex()) |
                                             (pVeh->pPassengers[2] && MI == pVeh->pPassengers[2]->GetModelIndex());
                            if (!bAlreadyInCar)
                                return MI;
                        }
                    }
                }
            }
        }
    }

    return 7;
}

bool CPopulation::IsMale(const Int32 iOccupation)
{
    return ((CPedModelInfo *)CModelInfo::GetModelInfo(iOccupation))->GetDefaultPedType() == PEDTYPE_CIVMALE;
}

bool CPopulation::IsFemale(const Int32 iOccupation)
{
    return ((CPedModelInfo *)CModelInfo::GetModelInfo(iOccupation))->GetDefaultPedType() == PEDTYPE_CIVFEMALE;
}

bool CPopulation::IsSecurityGuard(const ePedType pedType)
{
    return false;
}

bool CPopulation::IsSkateable(const CVector &vPos)
{
    CColPoint colPoint;
    CEntity *pEntity = NULL;

    CWorld::ProcessVerticalLine(vPos + CVector(0.0f, 0.0f, 2.0f), vPos.z - 2.0f, colPoint, pEntity, true, false, false,
                                false, false, false, NULL);
    if (pEntity)
    {
        return g_surfaceInfos.IsSkateable(colPoint.GetSurfaceTypeB());
    }

    return false;
}

int32 CPopulation::ChooseGangOccupation(int32 gang)
{
    return CGangs::ChooseGangPedModel(gang);
}

CPed *CPopulation::AddExistingPedInCar(CPed *pPed, CVehicle *pVehicle)
{
}

void CPopulation::UpdatePedCount(CPed *pPed, UInt8 AddOrSub)
{
    if (AddOrSub == 0)
    {
        if (pPed->m_nPedFlags.bHasBeenAddedToPopulation)
            return;
        pPed->m_nPedFlags.bHasBeenAddedToPopulation = true;
        switch (pPed->GetPedType())
        {
        case PEDTYPE_CIVMALE:
            ms_nNumCivMale++;
            break;
        case PEDTYPE_CIVFEMALE:
            ms_nNumCivFemale++;
            break;
        case PEDTYPE_COP:
            ms_nNumCop++;
            break;
        case PEDTYPE_MEDIC:
        case PEDTYPE_FIRE:
            ms_nNumEmergency++;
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
        case PEDTYPE_GANG10:
            ms_nNumGang[pPed->GetPedType() - PEDTYPE_GANG1]++;
            break;
        case PEDTYPE_DEALER:
            ms_nNumDealers++;
            break;
        case PEDTYPE_CRIMINAL:
            ms_nNumCivMale++;
            break;
        case PEDTYPE_PROSTITUTE:
            ms_nNumCivFemale++;
            break;
        }
    }
    else
    {
        if (!pPed->m_nPedFlags.bHasBeenAddedToPopulation)
            return;
        pPed->m_nPedFlags.bHasBeenAddedToPopulation = false;
        switch (pPed->GetPedType())
        {
        case PEDTYPE_CIVMALE:
            ms_nNumCivMale--;
            break;
        case PEDTYPE_CIVFEMALE:
            ms_nNumCivFemale--;
            break;
        case PEDTYPE_COP:
            ms_nNumCop--;
            break;
        case PEDTYPE_MEDIC:
        case PEDTYPE_FIRE:
            ms_nNumEmergency--;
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
        case PEDTYPE_GANG10:
            ms_nNumGang[pPed->GetPedType() - PEDTYPE_GANG1]--;
            break;
        case PEDTYPE_DEALER:
            ms_nNumDealers--;
            break;
        case PEDTYPE_CRIMINAL:
            ms_nNumCivMale--;
            break;
        case PEDTYPE_PROSTITUTE:
            ms_nNumCivFemale--;
            break;
        }
    }
}

void CPopulation::MoveCarsAndPedsOutOfAbandonedZones()
{
}

void CPopulation::DealWithZoneChange(eLevelName OldLevel, eLevelName NewLevel, bool bAtStart)
{
}

float CPopulation::PedCreationDistMultiplier()
{
    if (FindPlayerVehicle(-1, false))
    {
        float Speed = CMaths::Sqrt(
            FindPlayerVehicle(-1, false)->m_vecMoveSpeed.x * FindPlayerVehicle(-1, false)->m_vecMoveSpeed.x +
            FindPlayerVehicle(-1, false)->m_vecMoveSpeed.y * FindPlayerVehicle(-1, false)->m_vecMoveSpeed.y);

        float Mult = Speed - 0.1f + 1.0f;
        Mult = MAX(Mult, 1.0f);
        Mult = MIN(Mult, 1.5f);
        return Mult;
    }

    return 1.0f;
}

bool CPopulation::IsSunbather(const Int32 iModelID)
{
    if (((CPedModelInfo *)CModelInfo::GetModelInfo(iModelID))->GetDefaultPedStats() == PEDSTAT_BEACH_GUY ||
        ((CPedModelInfo *)CModelInfo::GetModelInfo(iModelID))->GetDefaultPedStats() == PEDSTAT_BEACH_GIRL)
    {
        return true;
    }
    return false;
}

bool CPopulation::CanSolicitPlayerOnFoot(const Int32 iModelID)
{
    return false;
}

bool CPopulation::CanSolicitPlayerInCar(const Int32 iModelID)
{
    return ((CPedModelInfo *)CModelInfo::GetModelInfo(iModelID))->GetDefaultPedType() == PEDTYPE_PROSTITUTE;
}

bool CPopulation::CanJeerAtStripper(const Int32 iModelID)
{
    return ((CPedModelInfo *)CModelInfo::GetModelInfo(iModelID))->GetDefaultPedType() == PEDTYPE_CIVMALE;
}

void CPopulation::PlaceGangMembers(const ePedType eGangPedType, const int iNoOfGangMembers, const CVector &vCentrePos)
{
    CPedGroupPlacer placer;
    placer.PlaceGroup(eGangPedType, iNoOfGangMembers, vCentrePos, 5);
}

void CPopulation::LoadSpecificDriverModelsForCar(Int32 CarMI)
{
    // the model indices are literals: the DWARF has no names for them
    switch (CarMI)
    {
    case 481:
        CStreaming::RequestModel(23, 10);
        break;
    case 448:
        CStreaming::RequestModel(155, 10);
        break;
    case 420:
    case 438:
        CStreaming::RequestModel(CStreaming::GetDefaultCabDriverModel(), 10);
        break;
    case 463:
        CStreaming::RequestModel(247, 10);
        CStreaming::RequestModel(248, 10);
        break;
    case 409:
        CStreaming::RequestModel(255, 10);
        break;
    case 423:
        CStreaming::RequestModel(264, 10);
        break;
    case 428:
        CStreaming::RequestModel(71, 10);
        break;
    }
}

Int32 CPopulation::FindSpecificDriverModelForCar_ToUse(Int32 CarMI)
{
    switch (CarMI)
    {
    case 481:
        return 23;
    case 448:
        return 155;
    case 420:
    case 438:
        return CStreaming::GetDefaultCabDriverModel();
    case 463:
        switch (CGeneral::GetRandomNumberInRange(0, 3))
        {
        case 0:
            return 247;
        case 1:
            return 248;
        }
        break;
    case 409:
        return 255;
    case 423:
        return 264;
    case 428:
        return 71;
    }
    return -1;
}

void CPopulation::RemoveSpecificDriverModelsForCar(Int32 CarMI)
{
    switch (CarMI)
    {
    case 481:
        CStreaming::SetModelIsDeletable(23);
        CStreaming::SetModelTxdIsDeletable(23);
        break;
    case 448:
        CStreaming::SetModelIsDeletable(155);
        CStreaming::SetModelTxdIsDeletable(155);
        break;
    case 420:
    case 438:
    {
        Int32 MI = CStreaming::GetDefaultCabDriverModel();
        CStreaming::SetModelIsDeletable(MI);
        CStreaming::SetModelTxdIsDeletable(MI);
        break;
    }
    case 463:
        CStreaming::SetModelIsDeletable(247);
        CStreaming::SetModelTxdIsDeletable(247);
        CStreaming::SetModelIsDeletable(248);
        CStreaming::SetModelTxdIsDeletable(248);
        break;
    case 409:
        CStreaming::SetModelIsDeletable(255);
        CStreaming::SetModelTxdIsDeletable(255);
        break;
    case 423:
        CStreaming::SetModelIsDeletable(264);
        CStreaming::SetModelTxdIsDeletable(264);
        break;
    case 428:
        CStreaming::SetModelIsDeletable(71);
        CStreaming::SetModelTxdIsDeletable(71);
        break;
    }
}

bool CPopulation::IsCorrectTimeOfDayForEffect(const C2dEffect *pEffect)
{
    // the attractor types are literals: the DWARF has no enum for them
    switch (pEffect->attr.q.m_type)
    {
    case 0:
    case 1:
    case 2:
    case 8:
    {
        Int32 iTime = CClock::GetGameClockHours();
        return iTime >= 9 && iTime < 20;
    }
    }
    return true;
}

bool8 CPopulation::AddPedAtAttractor(int32 pedModelIndex, C2dEffect *pEffect, CVector effectPos, CEntity *pEntity,
                                     int32 decisionMaker)
{
    CPed *pClosestPed = NULL;
    float fClosest2 = FLT_MAX;
    CPedPool &pool = CPools::GetPedPool();
    CPed *pPed;
    int32 i = pool.GetSize();
    while (i--)
    {
        pPed = pool.GetSlot(i);
        if (pPed)
        {
            CVector Diff = effectPos - pPed->GetPosition();
            Diff.z = 0.0f;
            fClosest2 = MIN(Diff.MagnitudeSqr(), fClosest2);
        }
    }

    if (fClosest2 > 0.35f * 0.35f)
    {
        if (GetPedAttractorManager()->HasQueueTailArrivedAtSlot(pEffect, pEntity) == true)
        {
            pPed = AddPed(((CPedModelInfo *)CModelInfo::GetModelInfo(pedModelIndex))->GetDefaultPedType(),
                          pedModelIndex, effectPos, false);
            if (pPed)
            {
                pPed->SetCharCreatedBy(RANDOM_CHAR);
                if (decisionMaker == -1)
                    decisionMaker = 2;
                pPed->GetPedIntelligence()->SetPedDecisionMakerType(decisionMaker);
                pPed->GetPedIntelligence()->AddTaskDefault(CTaskComplexWander::GetWanderTaskByPedType(*pPed), false);
                CPedAttractorPedPlacer::PlacePedAtEffect(*pEffect, pEntity, pPed, 0.02f);
                pPed->m_nPedFlags.bUseAttractorInstantly = true;

                CEventAttractor event(pEffect, pEntity, true);
                pPed->GetPedIntelligence()->AddEvent(event, false);
                pPed->GetPedIntelligence()->ProcessEventHandler();
                pPed->GetPedIntelligence()->Process();
                return true;
            }
        }
    }

    return false;
}

float CPopulation::FindDistanceToNearestPedOfType(ePedType PedType, CVector TestCoors)
{
    CPedPool &pool = CPools::GetPedPool();
    float NearestDist, Dist;
    CPed *pPed, *pNearestPed;

    NearestDist = 10000000.0f;
    pNearestPed = NULL;
    int32 i = pool.GetSize();
    while (i--)
    {
        pPed = pool.GetSlot(i);
        if (pPed && pPed->GetPedType() == PedType)
        {
            Dist = (TestCoors - pPed->GetPosition()).Magnitude();
            if (Dist < NearestDist)
            {
                NearestDist = Dist;
                pNearestPed = pPed;
            }
        }
    }

    return NearestDist;
}

Int32 CPopulation::PickGangCar(Int32 Gang)
{
    return m_LoadedGangCars[Gang].PickRandomCar(false, false);
}

Int32 CPopulation::PickRiotRoadBlockCar()
{
    Int32 MI;
    Int32 RandomGang = CGeneral::GetRandomNumberInRange(0, 10);

    for (Int32 C = 0; C < 10; C++)
    {
        MI = m_LoadedGangCars[(RandomGang + C) % 10].PickRandomCar(false, false);
        if (MI >= 0)
            return MI;
    }

    // the vehicle lists are literals: the DWARF has no enum for them
    for (Int32 C = 0; C < 23; C++)
    {
        MI = m_AppropriateLoadedCars.GetMember(C);
        switch (((CVehicleModelInfo *)CModelInfo::GetModelInfo(MI))->GetVehicleList())
        {
        case 5:
        case 7:
        case 8:
            break;
        default:
            return MI;
        }
    }

    for (Int32 C = 0; C < 23; C++)
    {
        MI = m_InAppropriateLoadedCars.GetMember(C);
        switch (((CVehicleModelInfo *)CModelInfo::GetModelInfo(MI))->GetVehicleList())
        {
        case 5:
        case 7:
        case 8:
            break;
        default:
            return MI;
        }
    }

    return CStreaming::GetDefaultCopCarModel(true);
}

float CPopulation::FindCarMultiplierMotorway()
{
    if (m_bMoreCarsAndFewerPeds)
        return 1.7f;
    return 1.0f;
}

float CPopulation::FindPedMultiplierMotorway()
{
    return 1.0f;
}

void CLoadedCarGroup::Clear()
{
    memset(aMembers, 0xff, sizeof(aMembers));
}

void CLoadedCarGroup::AddMember(Int32 NewMember)
{
    for (Int32 C = 0; C < 23; C++)
    {
        if (aMembers[C] < 0)
        {
            aMembers[C] = NewMember;
            return;
        }
    }
}

void CLoadedCarGroup::RemoveMember(Int32 OldMember)
{
    for (Int32 C = 0; C < 23; C++)
    {
        if (aMembers[C] == OldMember)
        {
            for (Int32 K = C; K < 22; K++)
            {
                aMembers[K] = aMembers[K + 1];
            }
            aMembers[22] = -1;
            return;
        }
    }
}

Int32 CLoadedCarGroup::GetMember(Int32 Member)
{
    return aMembers[Member];
}

Int32 CLoadedCarGroup::CountMembers()
{
    Int32 Result = 0;

    for (Int32 C = 0; C < 23; C++)
    {
        if (aMembers[C] >= 0)
            Result++;
        else
            break;
    }

    return Result;
}

Int32 CLoadedCarGroup::PickRandomCar(bool bNotTooMany, const bool bOnlyPickNormalCars)
{
    Int32 Num = CountMembers();
    if (Num == 0)
        return -1;

    Int32 TotalFreq;
    Int32 C;
    Int16 aNormalMembers[23];
    Int32 NumberOfNormalCars;
    int32 VehicleClass;

    if (bOnlyPickNormalCars == true)
    {
        memset(aNormalMembers, 0xff, sizeof(aNormalMembers));
        TotalFreq = 0;
        NumberOfNormalCars = 0;
        for (C = 0; C < Num; C++)
        {
            VehicleClass = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(aMembers[C]))->GetVehicleList();
            switch (VehicleClass)
            {
            case 0:
            case 1:
            case 2:
            case 8:
                aNormalMembers[NumberOfNormalCars] = aMembers[C];
                TotalFreq += ((CVehicleModelInfo *)CModelInfo::GetModelInfo(aMembers[C]))->GetVehicleFreq();
                NumberOfNormalCars++;
                break;
            }
        }
    }
    else
    {
        TotalFreq = 0;
        for (C = 0; C < Num; C++)
        {
            TotalFreq += ((CVehicleModelInfo *)CModelInfo::GetModelInfo(aMembers[C]))->GetVehicleFreq();
        }
    }

    if (TotalFreq == 0)
        return -1;

    for (Int32 Tries = 0; Tries < 10; Tries++)
    {
        Int32 Rand = CGeneral::GetRandomNumberInRange(0, TotalFreq);
        C = 0;
        Int32 MI = bOnlyPickNormalCars ? aNormalMembers[C] : aMembers[C];
        while (Rand > ((CVehicleModelInfo *)CModelInfo::GetModelInfo(MI))->GetVehicleFreq())
        {
            Rand -= ((CVehicleModelInfo *)CModelInfo::GetModelInfo(MI))->GetVehicleFreq();
            C++;
            MI = bOnlyPickNormalCars ? aNormalMembers[C] : aMembers[C];
        }

        if (!CTheScripts::HasCarModelBeenSuppressed(MI) && !CTheScripts::HasVehicleModelBeenBlockedByScript(MI))
        {
            if (!CStreaming::WeAreTryingToPhaseVehicleOut(MI))
            {
                if (!bNotTooMany || CModelInfo::GetModelInfo(MI)->GetNumRefs() < 3)
                    return MI;
            }
        }
    }

    return -1;
}

void CLoadedCarGroup::SortBasedOnUsage()
{
    Int32 Num = CountMembers();

    bool bChangeMade = true;
    while (bChangeMade)
    {
        bChangeMade = false;
        for (Int32 C = 0; C < Num - 1; C++)
        {
            if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(aMembers[C]))->GetNumTimesUsed() <
                ((CVehicleModelInfo *)CModelInfo::GetModelInfo(aMembers[C + 1]))->GetNumTimesUsed())
            {
                Int32 Temp = aMembers[C];
                aMembers[C] = aMembers[C + 1];
                aMembers[C + 1] = Temp;
                bChangeMade = true;
            }
        }
    }
}

Int32 CLoadedCarGroup::PickLeastUsedModel(Int32 MaxUsage)
{
    Int32 Num = CountMembers();

    Int32 MI = -1;
    Int32 BestRefs = 999;
    Int32 BestUsage = 999;

    for (Int32 C = 0; C < Num; C++)
    {
        if (CModelInfo::GetModelInfo(aMembers[C])->GetNumRefs() < BestRefs ||
            (CModelInfo::GetModelInfo(aMembers[C])->GetNumRefs() == BestRefs &&
             ((CVehicleModelInfo *)CModelInfo::GetModelInfo(aMembers[C]))->GetNumTimesUsed() < BestUsage))
        {
            MI = aMembers[C];
            BestRefs = CModelInfo::GetModelInfo(aMembers[C])->GetNumRefs();
            BestUsage = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(aMembers[C]))->GetNumTimesUsed();
        }
    }

    if (BestUsage > MaxUsage)
        MI = -1;

    return MI;
}

void CPopulation::RemovePed(CPed *pPed)
{
    CWorld::Remove(pPed);
    delete pPed;
}
