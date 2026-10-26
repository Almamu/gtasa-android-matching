// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "PedType.h"

class CPed;
class CVector;
class CVehicle;

class CLoadedCarGroup
{
public:
    Int16 aMembers[23];
    Int32 PickRandomCar(bool bNotTooMany, const bool bOnlyPickNormalCars);
};

class CPopulation
{
public:
    static void RemovePed(CPed *pPed);
    static Int32 m_AllRandomPedsThisType;
    static float PedDensityMultiplier;
    static int32 ms_nNumCivMale;
    static int32 ms_nNumCivFemale;
    static int32 ms_nNumCop;
    static int32 ms_nNumGang[10];
    static int32 ms_nNumDealers;
    static int32 ms_nTotalMissionPeds;
    static bool m_bDontCreateRandomGangMembers;
    static bool m_bDontCreateRandomCops;
    static bool bInPoliceStation;
    static UInt8 m_CountDownToPedsAtStart;
    static bool m_bIsHospital;
    static Int32 MaxNumberOfPedsInUse;
    static bool m_bOnlyCreateRandomGangMembers;
    static UInt16 m_PedGroups[57][21];
    static Int16 m_nNumPedsInGroup[57];
    static UInt32 m_TranslationArray[33][3];
    static Int32 CurrentWorldZone;
    static CLoadedCarGroup m_AppropriateLoadedCars;
    static CPed *AddPed(ePedType PedType, UInt32 PedOcc, const CVector &vecPosition, bool bGiveDefaultTask);
    static CPed *AddPedInCar(CVehicle *pVehicle, bool bDriver, Int32 CarRating, int32 seat_num, bool bMustBeMale,
                             bool bCriminal);
    static bool PedMICanBeCreatedAtThisAttractor(Int32 MI, char *pBrain);
    static Int32 GetPedGroupPed(Int32 PedGroup, Int32 PedWithinGroup, Int32 WorldZone);
    static Int32 GetNumPedsInGroup(Int32 PedGroup, Int32 WorldZone);
    static Int32 PickRiotRoadBlockCar();
    static int32 ChoosePolicePedOccupation();
    static int32 ChooseCivilianOccupation(bool bMustBeMale, bool bMustBeFemale, Int32 MustHaveAnimGroup,
                                          Int32 AvoidThisOccupation, Int32 compatibleWithThisPedStat, bool bOnlyOnFoots,
                                          bool bTestForUsedOccupations, bool bAtAttractor, char *pAttractorScriptName);
    static int32 ChooseGangOccupation(int32 gang);
    static Int32 PickGangCar(Int32 Gang);
    static Int32 NumberOfPedsInUseInterior;
    static void ManageAllPopulation();
    static void RemoveAllRandomPeds();
    static void CreateWaitingCoppers(CVector SpawnCoors, float SpawnOrientation);
    static void PopulateInterior(Int32 NumPeds, CVector Coors);
};

// the bodies are from their inlined copies (CGangs::ChooseGangPedModel)
inline Int32 CPopulation::GetPedGroupPed(Int32 PedGroup, Int32 PedWithinGroup, Int32 WorldZone)
{
    Int32 Result = m_PedGroups[m_TranslationArray[PedGroup][WorldZone]][PedWithinGroup];
    return Result;
}

inline Int32 CPopulation::GetNumPedsInGroup(Int32 PedGroup, Int32 WorldZone)
{
    return m_nNumPedsInGroup[m_TranslationArray[PedGroup][WorldZone]];
}
