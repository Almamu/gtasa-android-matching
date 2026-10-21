// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CPopulation
{
public:
    static Int32 MaxNumberOfPedsInUse;
    static bool m_bOnlyCreateRandomGangMembers;
    static UInt16 m_PedGroups[57][21];
    static Int16 m_nNumPedsInGroup[57];
    static UInt32 m_TranslationArray[33][3];
    static Int32 CurrentWorldZone;
    static bool PedMICanBeCreatedAtThisAttractor(Int32 MI, char *pBrain);
    static Int32 GetPedGroupPed(Int32 PedGroup, Int32 PedWithinGroup, Int32 WorldZone);
    static Int32 GetNumPedsInGroup(Int32 PedGroup, Int32 WorldZone);
    static Int32 PickRiotRoadBlockCar();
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
