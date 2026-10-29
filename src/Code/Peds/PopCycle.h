// Partial: declarations are added as decompiled units need them.
#pragma once

#include "PedType.h"
#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Core/zones.h"

class CPopCycle
{
public:
    static uint8 m_nMaxNumPeds[12][2][20];
    static uint8 m_nMaxNumCars[12][2][20];
    static uint8 m_nPercDealers[12][2][20];
    static uint8 m_nPercGang[12][2][20];
    static uint8 m_nPercCops[12][2][20];
    static uint8 m_nPercOther[12][2][20];
    static uint8 m_nPercTypeGroup[12][2][20][18];
    static Int32 m_nCurrentTimeIndex;
    static Int32 m_nCurrentTimeOfWeek;
    static Int32 m_nCurrentZoneType;
    static float m_fCurrentZoneDodgyness;
    static bool m_bCurrentZoneIsGangArea;
    static CZoneInfo *m_pCurrZoneInfo;
    static CZone *m_pCurrZone;
    static float m_fPercDealers;
    static float m_fPercGangs;
    static float m_fPercCops;
    static float m_fPercOther;
    static float m_NumDealers_Peds;
    static float m_NumGangs_Peds;
    static float m_NumCops_Peds;
    static float m_NumOther_Peds;
    static float m_NumDealers_Cars;
    static float m_NumGangs_Cars;
    static float m_NumCops_Cars;
    static float m_NumOther_Cars;
    static void Initialise();
    static void Update();
    static void Display();
    static ePedType PickGangToCreateMembersOf();
    static bool FindNewPedType(ePedType *pNewPedType, Int32 *pNewPedMI, bool bNoGangs, bool bNoCops);
    static void UpdatePercentages();
    static Int32 PickPedMIToStreamInForCurrentZone();
    static bool IsPedAppropriateForCurrentZone(Int32 PedMI);
    static bool IsPedInGroup(Int32 PedMI, Int32 PopGroup);
    static Int32 GetCurrentMaxNumPeds();
    static Int32 GetCurrentMaxNumCars();
    static Int32 GetCurrentPercDealers();
    static Int32 GetCurrentPercGangs();
    static Int32 GetCurrentPercCops();
    static Int32 GetCurrentPercOther_Peds();
    static Int32 GetCurrentPercOther_Cars();
    static Int32 GetCurrentPercTypeGroup(Int32 TypeGroup);
    // the body is from its inlined copy (CStreaming::StreamVehiclesAndPeds)
    static bool ShouldDealerBeStreamedIn() { return m_NumDealers_Peds > 0.03f; }
    static Int32 PickARandomGroupOfOtherPeds();
    static void PlayerKilledADealer();
    static void UpdateDealerStrengths();
    static void UpdateAreaDodgyness();
    static void UpdateIsGangArea();
    static bool PedIsAcceptableInCurrentZone(Int32 MI);
};
