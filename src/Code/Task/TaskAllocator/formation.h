#pragma once

#include "../../Core/dma.h"
#include "../../Maths/Vector.h"

class CMatrix;
class CPed;
class CPedGroupMembership;
class CPedList;
class CPointList;
class CVector;
class CVehicle;

class CPedList
{
public:
    Int32 m_nMembers;
    CPed *m_aMembers[30];
    // inline: the static initialiser of CFormation's lists inlines Empty
    CPedList() { Empty(); }
    ~CPedList() {}
    void Empty();
    void BuildListFromGroup_NoLeader(CPedGroupMembership *pGroupMemberShip);
    void BuildListFromGroup_NotInCar_NoLeader(CPedGroupMembership *pGroupMemberShip);
    void BuildListOfPedsOfPedType(Int32 PedType);
    void RemovePedsThatDontListenToPlayer();
    void RemovePedsAttackingPedType(Int32 PedType);
    void ExtractPedsWithGuns(CPedList &SourcePedList);
    void AddMember(CPed *pPed);
    void FillUpHoles();
};

class CPointList
{
public:
    Int32 m_nPoints;
    CVector m_aPoints[24];
    bool m_aPointHasBeenClaimed[24];
    // inline at formation.h:58 (CCover::FindCoordinatesCoverPoint calls Empty in its place)
    CPointList() { Empty(); }
    ~CPointList() {}
    void Empty();
    void AddPoint(CVector NewPoint);
    void MergeListsRemovingDoubles(CPointList *pMainList, CPointList *pToBeMergedList);
};

class CFormation
{
public:
    static CPointList m_Destinations;
    static CPedList m_DestinationPeds;
    static CPedList m_Peds;
    static Int32 m_aPedLinkToDestinations[8];
    static Int32 m_aFinalPedLinkToDestinations[8];
    CFormation();
    ~CFormation();
    static void GenerateGatherDestinations(CPedList *pPedList, CPed *pLeader);
    static void GenerateGatherDestinations_AroundCar(CPedList *pPedList, CVehicle *pLeaderVehicle);
    static Int32 FindNearestAvailableDestination(CVector Coors, float &TotalDistance);
    static void DistributeDestinations(CPedList *pPedList);
    static void DistributeDestinations_CoverPoints(CPedList *pPedList, CVector TargetCoors);
    static void DistributeDestinations_PedsToAttack(CPedList *pPedList);
    static bool ReturnDestinationForPed(CPed *pPed, CVector &Dest);
    static void ReturnTargetPedForPed(CPed *pPed, CPed **ppTargetPed);
    static void FindCoverPoints(CVector Target, float CutoffDist);
    static void FindCoverPointsBehindBox(CPointList *pPointList, CVector Target, CMatrix *pMat,
                                         const CVector *pBoxOffset, const CVector *pBoxMin, const CVector *pBoxMax,
                                         float CutoffDist);
};
