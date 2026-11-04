#include "formation.h"
#include "../TaskAttack.h"
#include "../TaskTypes.h"
#include "../../Collision/ColModel.h"
#include "../../Core/Pools.h"
#include "../../Maths/Maths.h"
#include "../../Maths/matrix.h"
#include "../../ModelInfo/ModelInfo.h"
#include "../../Objects/CutsceneObject.h"
#include "../../Objects/Object.h"
#include "../../Peds/Ped.h"
#include "../../Peds/copped.h"
#include "../../Peds/PedGroup.h"
#include "../../Peds/PedIntelligence.h"
#include "../../Vehicles/Heli.h"
#include "../../Vehicles/Planes.h"
#include "../../Vehicles/Vehicle.h"
#include "../../Weapons/Weapon.h"

CPointList CFormation::m_Destinations;
CPedList CFormation::m_DestinationPeds;
CPedList CFormation::m_Peds;
Int32 CFormation::m_aPedLinkToDestinations[8];
Int32 CFormation::m_aFinalPedLinkToDestinations[8];

void CPedList::Empty()
{
    m_nMembers = 0;
    for (Int32 C = 0; C < 30; C++)
        m_aMembers[C] = NULL;
}

void CPedList::BuildListFromGroup_NoLeader(CPedGroupMembership *pGroupMemberShip)
{
    Int32 C;

    m_nMembers = 0;

    for (C = 0; C < 7; C++)
    {
        if (pGroupMemberShip->GetMember(C))
        {
            m_aMembers[m_nMembers] = pGroupMemberShip->GetMember(C);
            m_nMembers++;
        }
    }

    for (C = m_nMembers; C < 30; C++)
    {
        m_aMembers[C] = NULL;
    }
}

void CPedList::BuildListFromGroup_NotInCar_NoLeader(CPedGroupMembership *pGroupMemberShip)
{
    Int32 C;

    m_nMembers = 0;

    for (C = 0; C < 7; C++)
    {
        CPed *pPed = pGroupMemberShip->GetMember(C);
        if (pPed && !pPed->GetPedIntelligence()->IsInACarOrEnteringOne())
        {
            AddMember(pGroupMemberShip->GetMember(C));
        }
    }

    for (C = m_nMembers; C < 30; C++)
    {
        m_aMembers[C] = NULL;
    }
}

void CPedList::BuildListOfPedsOfPedType(Int32 PedType)
{
    m_nMembers = 0;

    CPedPool &pool = CPools::GetPedPool();
    CPed *pPed;
    Int32 i = pool.GetSize();
    while (i--)
    {
        pPed = pool.GetSlot(i);
        if (pPed)
        {
            if (pPed->GetPedType() == PedType)
                AddMember(pPed);
        }
    }

    for (i = m_nMembers; i < 30; i++)
    {
        m_aMembers[i] = NULL;
    }
}

void CPedList::RemovePedsThatDontListenToPlayer()
{
    Int32 NumMembers = m_nMembers;

    for (Int32 C = 0; C < NumMembers; C++)
    {
        if (m_aMembers[C]->m_nPedFlags.bDoesntListenToPlayerGroupCommands)
        {
            m_aMembers[C] = NULL;
            m_nMembers--;
        }
    }

    FillUpHoles();
}

void CPedList::RemovePedsAttackingPedType(Int32 PedType)
{
    Int32 NumMembers = m_nMembers;

    for (Int32 C = 0; C < NumMembers; C++)
    {
        CTaskComplexKillPedOnFoot *pTask =
            (CTaskComplexKillPedOnFoot *)m_aMembers[C]->GetPedIntelligence()->FindTaskByType(
                CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT);
        if (pTask == NULL || pTask->GetTargetPed() == NULL || pTask->GetTargetPed()->GetPedType() != PedType)
        {
            m_aMembers[C] = NULL;
            m_nMembers--;
        }
    }

    FillUpHoles();
}

void CPedList::ExtractPedsWithGuns(CPedList &SourcePedList)
{
    for (Int32 C = 0; C < SourcePedList.m_nMembers; C++)
    {
        if (!SourcePedList.m_aMembers[C]->GetWeapon()->IsTypeMelee())
        {
            AddMember(SourcePedList.m_aMembers[C]);
            SourcePedList.m_aMembers[C] = NULL;
            SourcePedList.m_nMembers--;
        }
    }

    SourcePedList.FillUpHoles();
}

void CPedList::FillUpHoles()
{
    Int32 C, NewC = 0;

    for (C = 0; C < 30; C++)
    {
        if (m_aMembers[C])
        {
            m_aMembers[NewC] = m_aMembers[C];
            NewC++;
        }
    }

    for (C = NewC; C < 30; C++)
    {
        m_aMembers[C] = NULL;
    }
}

void CPedList::AddMember(CPed *pPed)
{
    if (m_nMembers < 30)
    {
        m_aMembers[m_nMembers] = pPed;
        m_nMembers++;
    }
}

void CPointList::Empty()
{
    m_nPoints = 0;
    for (Int32 C = 0; C < 24; C++)
    {
        m_aPointHasBeenClaimed[C] = false;
    }
}

void CPointList::AddPoint(CVector NewPoint)
{
    if (m_nPoints < 24)
    {
        m_aPoints[m_nPoints++] = NewPoint;
    }
}

void CPointList::MergeListsRemovingDoubles(CPointList *pMainList, CPointList *pToBeMergedList)
{
    Int32 C = 0;

    while (C < pToBeMergedList->m_nPoints && pMainList->m_nPoints < 24)
    {
        CVector Point = pToBeMergedList->m_aPoints[C];

        bool bAlreadyThere = false;
        for (Int32 C2 = 0; C2 < pMainList->m_nPoints; C2++)
        {
            if ((pMainList->m_aPoints[C2] - Point).Magnitude() < 1.5f)
            {
                bAlreadyThere = true;
                break;
            }
        }

        if (!bAlreadyThere)
        {
            pMainList->m_aPoints[pMainList->m_nPoints++] = Point;
        }

        C++;
    }
}

void CFormation::GenerateGatherDestinations(CPedList *pPedList, CPed *pLeader)
{
    float PlayerAngle, GatherRadius, Angle;
    Int32 i;

    m_Destinations.Empty();

    PlayerAngle = pLeader->m_fCurrentHeading;

    switch (pPedList->m_nMembers)
    {
    case 1:
        GatherRadius = 1.25f;
        break;
    case 2:
        GatherRadius = 1.5f;
        break;
    case 3:
        GatherRadius = 1.75f;
        break;
    case 4:
        GatherRadius = 2.125f;
        break;
    default:
        GatherRadius = 2.5f;
        break;
    }

    for (i = 0; i < pPedList->m_nMembers; i++)
    {
        if (pPedList->m_nMembers < 2)
        {
            Angle = PlayerAngle + HALFPI;
        }
        else
        {
            Angle = (float)i / pPedList->m_nMembers * TWOPI - PlayerAngle + PI / pPedList->m_nMembers;
        }

        CVector vOffset(GatherRadius * CMaths::Sin(Angle), GatherRadius * CMaths::Cos(Angle), 0.0f);
        m_Destinations.AddPoint(pLeader->GetPosition() + vOffset);
    }
}

void CFormation::GenerateGatherDestinations_AroundCar(CPedList *pPedList, CVehicle *pLeaderVehicle)
{
    Int32 i;
    float SideDist = CModelInfo::GetColModel(pLeaderVehicle->GetModelIndex()).GetBoundBoxMax().x + 1.5f;
    float CarLength = CModelInfo::GetColModel(pLeaderVehicle->GetModelIndex()).GetBoundBoxMax().y -
                      CModelInfo::GetColModel(pLeaderVehicle->GetModelIndex()).GetBoundBoxMin().y;
    Int32 PeopleRight, PeopleLeft;
    CVector NewPoint;
    CVector CarRight = pLeaderVehicle->GetMatrix().GetRight();
    CarRight.Normalise();
    CVector CarFront = pLeaderVehicle->GetMatrix().GetForward();
    CarFront.Normalise();

    CVector vOffset;

    m_Destinations.Empty();

    PeopleLeft = pPedList->m_nMembers / 2;
    PeopleRight = pPedList->m_nMembers - PeopleLeft;

    for (i = 0; i < PeopleLeft; i++)
    {
        NewPoint = pLeaderVehicle->GetPosition();
        NewPoint -= CarRight * SideDist;
        if (PeopleLeft != 0)
        {
            NewPoint += CarFront * CarLength * (0.5f - (float)i / PeopleLeft);
        }
        m_Destinations.AddPoint(NewPoint);
    }

    for (i = 0; i < PeopleRight; i++)
    {
        NewPoint = pLeaderVehicle->GetPosition();
        NewPoint += CarRight * SideDist;
        if (PeopleRight != 0)
        {
            NewPoint += CarFront * CarLength * (0.5f - (float)i / PeopleRight);
        }
        m_Destinations.AddPoint(NewPoint);
    }
}

Int32 CFormation::FindNearestAvailableDestination(CVector Coors, float &TotalDistance)
{
    float NearestDistance = 10000000.0f;
    Int32 NearestDest = -1;
    Int32 Dest;
    float Distance;

    for (Dest = 0; Dest < m_Destinations.m_nPoints; Dest++)
    {
        if (!m_Destinations.m_aPointHasBeenClaimed[Dest])
        {
            Distance = (m_Destinations.m_aPoints[Dest] - Coors).Magnitude();
            if (Distance < NearestDistance)
            {
                NearestDistance = Distance;
                NearestDest = Dest;
            }
        }
    }

    TotalDistance += NearestDistance;
    return NearestDest;
}

void CFormation::DistributeDestinations(CPedList *pPedList)
{
    CPointList PedCoors;
    Int32 i, CurrentPed;
    Int32 StartPed, NearestDestination;
    float ShortestTotalDistanceFound, TotalDistance;

    m_Peds = *pPedList;

    if (m_Peds.m_nMembers == 0)
        return;

    CVector COGForDestinations(0.0f, 0.0f, 0.0f);
    CVector COGForPeds(0.0f, 0.0f, 0.0f);

    for (i = 0; i < m_Destinations.m_nPoints; i++)
    {
        COGForDestinations += m_Destinations.m_aPoints[i];
    }
    COGForDestinations /= m_Destinations.m_nPoints;

    for (i = 0; i < m_Peds.m_nMembers; i++)
    {
        PedCoors.AddPoint(m_Peds.m_aMembers[i]->GetPosition());
        COGForPeds += PedCoors.m_aPoints[i];
    }
    COGForPeds /= m_Peds.m_nMembers;

    float AverageDistForDestinations = 0.0f;
    float AverageDistForPeds = 0.0f;
    for (i = 0; i < m_Destinations.m_nPoints; i++)
    {
        AverageDistForDestinations += (m_Destinations.m_aPoints[i] - COGForDestinations).Magnitude();
    }
    AverageDistForDestinations /= m_Destinations.m_nPoints;
    for (i = 0; i < m_Peds.m_nMembers; i++)
    {
        AverageDistForPeds += (PedCoors.m_aPoints[i] - COGForPeds).Magnitude();
    }
    AverageDistForPeds /= m_Peds.m_nMembers;

    AverageDistForDestinations = CMaths::Max(AverageDistForDestinations, 1.0f);
    AverageDistForPeds = CMaths::Max(AverageDistForPeds, 1.0f);

    for (i = 0; i < m_Peds.m_nMembers; i++)
    {
        PedCoors.m_aPoints[i] = COGForDestinations + (AverageDistForDestinations / AverageDistForPeds) *
                                                         (PedCoors.m_aPoints[i] - COGForPeds);
    }

    ShortestTotalDistanceFound = 999999.9f;
    for (StartPed = 0; StartPed < m_Peds.m_nMembers; StartPed++)
    {
        for (i = 0; i < 7; i++)
        {
            m_aPedLinkToDestinations[i] = -1;
        }
        for (i = 0; i < 24; i++)
        {
            m_Destinations.m_aPointHasBeenClaimed[i] = false;
        }

        TotalDistance = 0.0f;
        for (CurrentPed = 0; CurrentPed < m_Peds.m_nMembers; CurrentPed++)
        {
            NearestDestination = FindNearestAvailableDestination(PedCoors.m_aPoints[CurrentPed], TotalDistance);
            m_aPedLinkToDestinations[CurrentPed] = NearestDestination;
            m_Destinations.m_aPointHasBeenClaimed[NearestDestination] = true;
        }

        if (TotalDistance < ShortestTotalDistanceFound)
        {
            ShortestTotalDistanceFound = TotalDistance;
            for (i = 0; i < m_Peds.m_nMembers; i++)
            {
                m_aFinalPedLinkToDestinations[i] = m_aPedLinkToDestinations[i];
            }
        }
    }
}

void CFormation::DistributeDestinations_CoverPoints(CPedList *pPedList, CVector TargetCoors)
{
    m_Peds = *pPedList;

    if (m_Peds.m_nMembers == 0)
        return;

    for (Int32 C = 0; C < 8; C++)
    {
        m_aFinalPedLinkToDestinations[C] = -1;
    }

    for (Int32 Point = 0; Point < m_Destinations.m_nPoints; Point++)
    {
        float PointDistToTarget = (m_Destinations.m_aPoints[Point] - TargetCoors).Magnitude2D();

        Int32 BestPed = -1;
        float BestSuitability = 0.4f;
        for (Int32 Ped = 0; Ped < m_Peds.m_nMembers; Ped++)
        {
            CPed *pPed = m_Peds.m_aMembers[Ped];
            if (m_aFinalPedLinkToDestinations[Ped] < 0)
            {
                float PedDistToTarget = (pPed->GetPosition() - TargetCoors).Magnitude2D();
                if (PointDistToTarget <= PedDistToTarget + 1.0f)
                {
                    float DistFromPedToPoint = (pPed->GetPosition() - m_Destinations.m_aPoints[Point]).Magnitude2D();
                    float Wastage = (PointDistToTarget + DistFromPedToPoint - PedDistToTarget) / PedDistToTarget;
                    float Suitability = 1.0f - Wastage;

                    if (Suitability > BestSuitability)
                    {
                        BestSuitability = Suitability;
                        BestPed = Ped;
                    }
                }
            }
        }

        if (BestPed >= 0)
        {
            m_aFinalPedLinkToDestinations[BestPed] = Point;
        }
    }
}

void CFormation::DistributeDestinations_PedsToAttack(CPedList *pPedList)
{
    Int32 i;
    Int32 NumAttackers[30];

    m_Peds = *pPedList;

    if (m_Peds.m_nMembers == 0)
        return;

    for (i = 0; i < 8; i++)
    {
        m_aFinalPedLinkToDestinations[i] = -1;
    }

    Int32 MaxAttackers = CMaths::Ceil((float)pPedList->m_nMembers / m_DestinationPeds.m_nMembers);
    if (MaxAttackers < 2)
        MaxAttackers = 2;

    for (i = 0; i < m_DestinationPeds.m_nMembers; i++)
    {
        NumAttackers[i] = MaxAttackers;
    }

    for (Int32 Count = 0; Count < pPedList->m_nMembers; Count++)
    {
        float NearestDistance = 999999.9f;
        Int32 NearestPed, NearestDest;

        for (Int32 Ped = 0; Ped < pPedList->m_nMembers; Ped++)
        {
            if (m_aFinalPedLinkToDestinations[Ped] < 0)
            {
                for (Int32 Dest = 0; Dest < m_DestinationPeds.m_nMembers; Dest++)
                {
                    if (NumAttackers[Dest] > 0)
                    {
                        float Distance = (pPedList->m_aMembers[Ped]->GetPosition() -
                                          m_DestinationPeds.m_aMembers[Dest]->GetPosition())
                                             .Magnitude2D();
                        if (Distance < NearestDistance)
                        {
                            NearestDistance = Distance;
                            NearestDest = Dest;
                            NearestPed = Ped;
                        }
                    }
                }
            }
        }

        m_aFinalPedLinkToDestinations[NearestPed] = NearestDest;
        NumAttackers[NearestDest]--;
    }
}

void CFormation::ReturnTargetPedForPed(CPed *pPed, CPed **ppTargetPed)
{
    for (Int32 i = 0; i < m_Peds.m_nMembers; i++)
    {
        if (m_Peds.m_aMembers[i] == pPed)
        {
            if (m_aFinalPedLinkToDestinations[i] >= 0)
            {
                *ppTargetPed = m_DestinationPeds.m_aMembers[m_aFinalPedLinkToDestinations[i]];
                return;
            }
        }
    }
}

bool CFormation::ReturnDestinationForPed(CPed *pPed, CVector &Dest)
{
    for (Int32 i = 0; i < 24; i++)
    {
        if (m_Peds.m_aMembers[i] == pPed)
        {
            if (m_aFinalPedLinkToDestinations[i] >= 0)
            {
                Dest = m_Destinations.m_aPoints[m_aFinalPedLinkToDestinations[i]];
                return true;
            }
        }
    }

    return false;
}

void CFormation::FindCoverPoints(CVector Target, float CutoffDist)
{
    Int32 i;

    m_Destinations.Empty();

    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    i = VehiclePool.GetSize();
    while (i--)
    {
        CVehicle *pVeh = VehiclePool.GetSlot(i);
        if (pVeh && pVeh->GetBaseVehicleType() == VEHICLE_TYPE_CAR && pVeh->GetMoveSpeed().Magnitude() < 0.005f)
        {
            CColModel &ColModel = CModelInfo::GetColModel(pVeh->GetModelIndex());
            if (ColModel.GetBoundBoxMax().z < 1.5f)
            {
                CPointList PointList;
                const CVector *pBoxOffset;
                FindCoverPointsBehindBox(&PointList, Target, &pVeh->GetMatrix(), pBoxOffset, &ColModel.GetBoundBoxMin(),
                                         &ColModel.GetBoundBoxMax(), CutoffDist);

                for (Int32 C = 0; C < PointList.m_nPoints; C++)
                {
                    m_Destinations.AddPoint(PointList.m_aPoints[C]);
                }
            }
        }
    }

    CObjectPool &ObjectPool = CPools::GetObjectPool();
    i = ObjectPool.GetSize();
    while (i--)
    {
        CObject *pObj = ObjectPool.GetSlot(i);
        if (pObj && pObj->GetMatrix().GetUp().z > 0.95f)
        {
            bool bCanBeUsed = pObj->CanBeUsedToTakeCoverBehind();
            if (bCanBeUsed)
            {
                CVector ObjPos = pObj->GetPosition();

                if ((ObjPos - Target).Magnitude2D() < CutoffDist)
                {
                    CVector Dir = ObjPos - Target;
                    Dir.Normalise();
                    ObjPos += Dir;
                    m_Destinations.AddPoint(ObjPos);
                }
            }
        }
    }
}

void CFormation::FindCoverPointsBehindBox(CPointList *pPointList, CVector Target, CMatrix *pMat,
                                          const CVector *pBoxOffset, const CVector *pBoxMin, const CVector *pBoxMax,
                                          float CutoffDist)
{
    CVector aCornerCoors[4];
    float aCornerDist[4];
    float NearestDist;
    Int32 NearestPoint;
    Int32 C;

    if (CMaths::Abs(Target.z - pMat->tz) >= 7.0f)
        return;

    aCornerCoors[0] = *pMat * CVector(pBoxMin->x, pBoxMin->y, 0.0f);
    aCornerCoors[1] = *pMat * CVector(pBoxMin->x, pBoxMax->y, 0.0f);
    aCornerCoors[2] = *pMat * CVector(pBoxMax->x, pBoxMax->y, 0.0f);
    aCornerCoors[3] = *pMat * CVector(pBoxMax->x, pBoxMin->y, 0.0f);

    for (C = 0; C < 4; C++)
    {
        aCornerDist[C] = (aCornerCoors[C] - Target).Magnitude2D();
    }

    NearestDist = aCornerDist[0];
    NearestPoint = 0;
    for (C = 1; C < 4; C++)
    {
        if (aCornerDist[C] < NearestDist)
        {
            NearestDist = aCornerDist[C];
            NearestPoint = C;
        }
    }

    for (C = 0; C < 4; C++)
    {
        if (C != NearestPoint && ((C + 2) & 3) != NearestPoint)
        {
            if (pPointList->m_nPoints < 24)
            {
                if (aCornerDist[C] < CutoffDist)
                {
                    CVector NewPoint = aCornerCoors[C];

                    CVector Temp = aCornerCoors[(NearestPoint + 2) & 3] - NewPoint;
                    Temp.z = 0.0f;
                    Temp.Normalise();
                    NewPoint += Temp;

                    Temp = NewPoint - Target;
                    Temp.z = 0.0f;
                    Temp.Normalise();
                    NewPoint += Temp * 0.75f;

                    pPointList->AddPoint(NewPoint);
                }
            }
        }
    }
}
