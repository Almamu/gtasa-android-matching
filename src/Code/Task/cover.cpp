#include "cover.h"
#include "TaskAllocator/formation.h"
#include "../Collision/ColModel.h"
#include "../Collision/ColTriangle.h"
#include "../Core/Pools.h"
#include "../Core/PtrList.h"
#include "../Core/Sector.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Maths/Maths.h"
#include "../Maths/matrix.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Objects/CutsceneObject.h"
#include "../Objects/Object.h"
#include "../Peds/Ped.h"
#include "../Renderer/2DEffect.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Vehicle.h"
#include "../Buildings/Building.h"

CCoverPoint CCover::m_aPoints[100];
Int32 CCover::m_NumPoints;
CPtrListDoubleLink CCover::m_ListOfProcessedBuildings;
bool CCover::bRenderCoverPoints;
Int32 CCover::LastTimeRecorded;
Int32 CCover::SlowestTimeRecorded;

void CCover::Init()
{
    m_NumPoints = 0;
    m_ListOfProcessedBuildings.Flush();

    for (Int32 C = 0; C < 100; C++)
    {
        m_aPoints[C].m_Type = 0;
    }
}

void CCover::Update()
{
    Int32 i;

    for (Int32 C = 0; C < 100; C++)
    {
        switch (m_aPoints[C].m_Type)
        {
        case 0:
            break;
        case 2:
            if (m_aPoints[C].m_pEntity == NULL)
            {
                m_aPoints[C].m_Type = 0;
                m_NumPoints--;
            }
            else if (((CPhysical *)m_aPoints[C].m_pEntity)->GetMoveSpeed().Magnitude() > 0.01f)
            {
                m_aPoints[C].m_Type = 0;
                m_NumPoints--;
            }
            break;
        case 1:
            if (m_aPoints[C].m_pEntity == NULL)
            {
                m_aPoints[C].m_Type = 0;
                m_NumPoints--;
            }
            else if (m_aPoints[C].m_pEntity->GetMatrix().GetUp().z < 0.9f)
            {
                m_aPoints[C].m_Type = 0;
                m_NumPoints--;
            }
            break;
        case 3:
            if (m_aPoints[C].m_pEntity == NULL)
            {
                m_aPoints[C].m_Type = 0;
                m_NumPoints--;
            }
            break;
        }
    }

    if ((CTimer::m_FrameCounter & 31) == 26)
    {
        CVehiclePool &VehiclePool = CPools::GetVehiclePool();
        i = VehiclePool.GetSize();
        while (i--)
        {
            CVehicle *pVeh = VehiclePool.GetSlot(i);
            if (pVeh && pVeh->GetBaseVehicleType() == VEHICLE_TYPE_CAR && pVeh->GetMoveSpeed().Magnitude() < 0.005f &&
                pVeh->m_nVehicleFlags.bDoesProvideCover)
            {
                if ((FindPlayerCoors(-1) - pVeh->GetPosition()).Magnitude2D() < 25.0f)
                {
                    AddCoverPoint(2, pVeh, NULL, 0, 255);
                }
            }
        }
    }
    else if ((CTimer::m_FrameCounter & 31) == 28)
    {
        CObjectPool &Pool = CPools::GetObjectPool();
        Int32 i = Pool.GetSize();
        while (i--)
        {
            CObject *pObject = Pool.GetSlot(i);
            if (pObject)
            {
                if (pObject->GetMatrix().GetUp().z > 0.95f)
                {
                    bool bCanBeUsed = pObject->CanBeUsedToTakeCoverBehind();
                    if (bCanBeUsed)
                    {
                        if ((FindPlayerCoors(-1) - pObject->GetPosition()).Magnitude2D() < 25.0f)
                        {
                            AddCoverPoint(1, pObject, NULL, 0, 255);
                        }
                    }
                }
            }
        }
    }
    else if ((CTimer::m_FrameCounter & 7) == 5)
    {
        CPtrNodeDoubleLink *pNode = m_ListOfProcessedBuildings.GetHeadPtr();
        while (pNode)
        {
            CBuilding *pBuilding = (CBuilding *)pNode->GetPtr();
            CPtrNodeDoubleLink *pNext = (CPtrNodeDoubleLink *)pNode->GetNextPtr();

            if (!ShouldThisBuildingHaveItsCoverPointsCreated(pBuilding))
            {
                RemoveCoverPointsForThisEntity(pBuilding);
                pNode->Remove(m_ListOfProcessedBuildings);
                delete pNode;
            }
            pNode = pNext;
        }

        if (FindPlayerVehicle(-1, false))
            return;

        float MinX = FindPlayerCoors(-1).x - 30.0f;
        float MinY = FindPlayerCoors(-1).y - 30.0f;
        float MaxX = FindPlayerCoors(-1).x + 30.0f;
        float MaxY = FindPlayerCoors(-1).y + 30.0f;

        Int32 MinSectorX = (Int32)CMaths::Floor(MinX / 50.0f + 60.0f);
        MinSectorX = MinSectorX > 0 ? MinSectorX : 0;
        Int32 MinSectorY = (Int32)CMaths::Floor(MinY / 50.0f + 60.0f);
        MinSectorY = MinSectorY > 0 ? MinSectorY : 0;
        Int32 MaxSectorX = (Int32)CMaths::Floor(MaxX / 50.0f + 60.0f);
        MaxSectorX = MaxSectorX < 119 ? MaxSectorX : 119;
        Int32 MaxSectorY = (Int32)CMaths::Floor(MaxY / 50.0f + 60.0f);
        MaxSectorY = MaxSectorY < 119 ? MaxSectorY : 119;

        CWorld::AdvanceCurrentScanCode();

        for (Int32 Y = MinSectorY; Y <= MaxSectorY; Y++)
        {
            for (Int32 X = MinSectorX; X <= MaxSectorX; X++)
            {
                CSector &Sector = CWorld::GetSector(X, Y);
                for (CPtrNodeSingleLink *pBNode = Sector.GetOverlapBuildingPtrList().GetHeadPtr(); pBNode;
                     pBNode = (CPtrNodeSingleLink *)pBNode->GetNextPtr())
                {
                    CBuilding *pBuilding = (CBuilding *)pBNode->GetPtr();
                    if (pBuilding->GetScanCode() != CWorld::GetCurrentScanCode())
                    {
                        pBuilding->SetScanCode(CWorld::GetCurrentScanCode());
                        if (ShouldThisBuildingHaveItsCoverPointsCreated(pBuilding))
                        {
                            if (!m_ListOfProcessedBuildings.IsMemberOfList(pBuilding))
                            {
                                FindCoverPointsForThisBuilding(pBuilding);
                                m_ListOfProcessedBuildings.Add(pBuilding);
                                return;
                            }
                        }
                    }
                }
            }
        }
    }
}

void CCover::AddCoverPoint(Int32 Type, CEntity *pEntity, CVector *pCoors, Int8 Usage, UInt8 CoverDir)
{
    if (m_NumPoints >= 100)
        return;

    for (Int32 C = 0; C < 100; C++)
    {
        if (m_aPoints[C].m_Type == Type)
        {
            switch (Type)
            {
            case 1:
                if (m_aPoints[C].m_pEntity == pEntity)
                    return;
                break;
            case 2:
                if (m_aPoints[C].m_pEntity == pEntity)
                    return;
                break;
            case 3:
                if (*pCoors == m_aPoints[C].m_Coors)
                    return;
                break;
            }
        }

        if (m_aPoints[C].m_Type != 0)
        {
            CVector Coors;
            if (pCoors)
                Coors = *pCoors;
            else if (pEntity)
                Coors = pEntity->GetPosition();

            float Dist = (m_aPoints[C].m_Coors - Coors).Magnitude();
            if (Dist < 0.8f)
                return;

            if (Dist < 2.0f)
            {
                UInt8 DirDiff = m_aPoints[C].m_CoverDirection - CoverDir;
                if (DirDiff < 32 || DirDiff > 223)
                    return;
            }
        }
    }

    Int32 Slot = 0;
    while (m_aPoints[Slot].m_Type != 0)
        Slot++;

    m_aPoints[Slot].m_Type = Type;
    m_aPoints[Slot].m_CoverDirection = CoverDir;
    m_aPoints[Slot].m_Usage = Usage;
    m_NumPoints++;

    m_aPoints[Slot].m_pPedsUsingThisCover[0] = m_aPoints[Slot].m_pPedsUsingThisCover[1] = NULL;

    m_aPoints[Slot].m_pEntity = pEntity;
    if (pEntity)
    {
        if (pEntity->GetIsTypeBuilding() && pEntity->GetIplIndex() == 0)
        {
        }
        else
        {
            pEntity->RegisterReference(&m_aPoints[Slot].m_pEntity);
        }
    }

    if (pCoors)
    {
        m_aPoints[Slot].m_Coors = *pCoors;
    }
}

void CCover::RemoveCoverPointsForThisEntity(CEntity *pEntity)
{
    for (Int32 C = 0; C < 100; C++)
    {
        if (m_aPoints[C].m_Type != 0)
        {
            if (m_aPoints[C].m_pEntity == pEntity)
            {
                if (m_aPoints[C].m_pEntity)
                    m_aPoints[C].m_pEntity->CleanUpOldReference(&m_aPoints[C].m_pEntity);
                m_aPoints[C].m_Type = 0;
                m_aPoints[C].m_pEntity = NULL;
                m_NumPoints--;
            }
        }
    }
}

void CCover::FindCoverPointsForThisBuilding(CBuilding *pBuilding)
{
    CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(pBuilding->GetModelIndex());

    Int32 NumEffects = pModelInfo->GetNum2dEffects();
    for (Int32 C = 0; C < NumEffects; C++)
    {
        C2dEffect *pEffect = pModelInfo->Get2dEffect(C);

        if (pEffect->m_type == ET_COVERPOINT)
        {
            CVector Dir(pEffect->attr.c.DirOfCoverX, pEffect->attr.c.DirOfCoverY, 0.0f);
            UInt8 CoverDir = FindDirFromVector(Multiply3x3(pBuilding->GetMatrix(), Dir));
            CVector Coors = pBuilding->GetMatrix() * pEffect->m_posn;
            AddCoverPoint(3, pBuilding, &Coors, pEffect->attr.c.Usage, CoverDir);
        }
    }
}

CVector CCover::FindVectorFromFirstToMissingVertex(CColTriangle *pTriangle, Int32 *pSharedVert, CVector *pVertices)
{
    Int32 MissingVert;

    if (pTriangle->m_nIndex1 != pSharedVert[0] && pTriangle->m_nIndex1 != pSharedVert[1])
    {
        MissingVert = pTriangle->m_nIndex1;
    }
    else if (pTriangle->m_nIndex2 != pSharedVert[0] && pTriangle->m_nIndex2 != pSharedVert[1])
    {
        MissingVert = pTriangle->m_nIndex2;
    }
    else
    {
        MissingVert = pTriangle->m_nIndex3;
    }

    return pVertices[MissingVert] - pVertices[pSharedVert[0]];
}

float CCover::CalculateHorizontalSize(CColTriangle *pTriangle, CVector *pVertices)
{
    float MinX, MinY, MaxX, MaxY;

    MinX = MaxX = pVertices[pTriangle->m_nIndex1].x;
    MinY = MaxY = pVertices[pTriangle->m_nIndex1].y;

    MinX = CMaths::Min(MinX, pVertices[pTriangle->m_nIndex2].x);
    MinY = CMaths::Min(MinY, pVertices[pTriangle->m_nIndex2].y);
    MinX = CMaths::Min(MinX, pVertices[pTriangle->m_nIndex3].x);
    MinY = CMaths::Min(MinY, pVertices[pTriangle->m_nIndex3].y);
    MaxX = CMaths::Max(MaxX, pVertices[pTriangle->m_nIndex2].x);
    MaxY = CMaths::Max(MaxY, pVertices[pTriangle->m_nIndex2].y);
    MaxX = CMaths::Max(MaxX, pVertices[pTriangle->m_nIndex3].x);
    MaxY = CMaths::Max(MaxY, pVertices[pTriangle->m_nIndex3].y);

    return CMaths::Sqrt((MaxX - MinX) * (MaxX - MinX) + (MaxY - MinY) * (MaxY - MinY));
}

void CCover::Find2HighestPoints(CColTriangle *pTriangle, CVector *pVertices, Int32 &Vertex1, Int32 &Vertex2)
{
    if (pVertices[pTriangle->m_nIndex1].z < pVertices[pTriangle->m_nIndex2].z &&
        pVertices[pTriangle->m_nIndex1].z < pVertices[pTriangle->m_nIndex3].z)
    {
        Vertex1 = pTriangle->m_nIndex2;
        Vertex2 = pTriangle->m_nIndex3;
    }
    else if (pVertices[pTriangle->m_nIndex2].z < pVertices[pTriangle->m_nIndex1].z &&
             pVertices[pTriangle->m_nIndex2].z < pVertices[pTriangle->m_nIndex3].z)
    {
        Vertex1 = pTriangle->m_nIndex1;
        Vertex2 = pTriangle->m_nIndex3;
    }
    else
    {
        Vertex1 = pTriangle->m_nIndex1;
        Vertex2 = pTriangle->m_nIndex2;
    }
}

bool CCover::DoLineCheckWithinObject(CColTriangle *pTriangles, Int32 NumTriangles, CVector *pVertices,
                                     CVector *pNormals, CVector Point1, CVector Point2)
{
    for (Int32 C = 0; C < NumTriangles; C++)
    {
        float Dist1 = DotProduct(Point1 - pVertices[pTriangles[C].m_nIndex1], pNormals[C]);
        float Dist2 = DotProduct(Point2 - pVertices[pTriangles[C].m_nIndex1], pNormals[C]);

        if (Dist1 * Dist2 < 0.0f)
        {
            float Ratio = CMaths::Abs(Dist1) / (CMaths::Abs(Dist1) + CMaths::Abs(Dist2));
            CVector Intersection = Ratio * Point2 + (1.0f - Ratio) * Point1;

            float Dot1 =
                DotProduct(CrossProduct(Intersection - pVertices[pTriangles[C].m_nIndex1],
                                        pVertices[pTriangles[C].m_nIndex2] - pVertices[pTriangles[C].m_nIndex1]),
                           pNormals[C]);
            float Dot2 =
                DotProduct(CrossProduct(Intersection - pVertices[pTriangles[C].m_nIndex2],
                                        pVertices[pTriangles[C].m_nIndex3] - pVertices[pTriangles[C].m_nIndex2]),
                           pNormals[C]);

            if (Dot1 * Dot2 > 0.0f)
            {
                float Dot3 =
                    DotProduct(CrossProduct(Intersection - pVertices[pTriangles[C].m_nIndex3],
                                            pVertices[pTriangles[C].m_nIndex1] - pVertices[pTriangles[C].m_nIndex3]),
                               pNormals[C]);

                if (Dot1 * Dot3 > 0.0f)
                {
                    return true;
                }
            }
        }
    }

    return false;
}

bool CCover::ShouldThisBuildingHaveItsCoverPointsCreated(CBuilding *pBuilding)
{
    float Dist = (pBuilding->GetBoundCentre() - FindPlayerCoors(-1)).Magnitude();

    if (Dist < CModelInfo::GetModelInfo(pBuilding->GetModelIndex())->GetColModel().GetBoundRadius() + 30.0f)
    {
        return true;
    }

    return false;
}

// The line table puts the non-attack test (895) before the attack one (903) and leaves lines 890-891 between the
// range test and the bForAttack test: the two target distances are computed there (PedToTarget first, the DWARF's
// order) and sunk into the attack arm; the macro ABS (no CMaths::Abs in the DWARF) at 884
CCoverPoint *CCover::FindAndReserveCoverPoint(CPed *pPed, CVector &TargetCoors, bool bForAttack)
{
    CVector PointCoors;
    Int32 BestCoverPoint = -1;
    float ClosestDist = 99999.9f;
    float Distance_PointToPed;
    float Distance_PedToTarget;
    float Distance_PointToTarget;

    for (Int32 C = 0; C < 100; C++)
    {
        RemoveCoverPointIfEntityLost(&m_aPoints[C]);

        if (m_aPoints[C].CanAccomodateAnotherPed())
        {
            switch (m_aPoints[C].m_Type)
            {
            case 1:
            case 2:
                PointCoors = m_aPoints[C].m_pEntity->GetPosition();
                break;
            case 3:
                PointCoors = m_aPoints[C].m_Coors;
                break;
            }

            if (m_aPoints[C].m_Type != 3 ||
                DotProduct(FindVectorFromDir(m_aPoints[C].m_CoverDirection), TargetCoors - m_aPoints[C].m_Coors) > 0.0f)
            {
                if (ABS(pPed->GetPosition().z - PointCoors.z) < 4.0f)
                {
                    Distance_PointToPed = (pPed->GetPosition() - PointCoors).Magnitude2D();
                    if (Distance_PointToPed < 15.0f)
                    {
                        Distance_PedToTarget = (pPed->GetPosition() - TargetCoors).Magnitude2D();
                        Distance_PointToTarget = (PointCoors - TargetCoors).Magnitude2D();

                        if (!bForAttack)
                        {
                            if (Distance_PointToPed < ClosestDist)
                            {
                                ClosestDist = Distance_PointToPed;
                                BestCoverPoint = C;
                            }
                        }
                        else
                        {
                            if (Distance_PointToPed < ClosestDist &&
                                (Distance_PointToTarget < Distance_PedToTarget + 4.0f))
                            {
                                ClosestDist = Distance_PointToPed;
                                BestCoverPoint = C;
                            }
                        }
                    }
                }
            }
        }
    }

    if (BestCoverPoint >= 0)
    {
        m_aPoints[BestCoverPoint].ReserveCoverPointForPed(pPed);
        return &m_aPoints[BestCoverPoint];
    }

    return NULL;
}

bool CCover::FindCoordinatesCoverPoint(CCoverPoint *pCoverPoint, CPed *pPed, CVector &TargetCoors, CVector &ResultCoors)
{
    bool bPedFound = false;
    for (Int32 C = 0; C < 2; C++)
    {
        if (pCoverPoint->m_pPedsUsingThisCover[C] == pPed)
            bPedFound = true;
    }

    if (!bPedFound)
        return false;

    switch (pCoverPoint->m_Type)
    {
    case 1:
    {
        CEntity *pEntity = pCoverPoint->m_pEntity;
        if (pEntity == NULL)
            return false;

        CColModel &ColModel = CModelInfo::GetModelInfo(pEntity->GetModelIndex())->GetColModel();
        float Size = CMaths::Max(ColModel.GetBoundBoxMax().x, ColModel.GetBoundBoxMax().y) + 0.4f;
        CVector Dir = TargetCoors - pEntity->GetPosition();
        Dir.z = 0.0f;
        Dir.Normalise();
        ResultCoors = pEntity->GetPosition() - Size * Dir;
        return true;
    }
    case 2:
    {
        CVehicle *pVehicle = (CVehicle *)pCoverPoint->m_pEntity;
        if (pVehicle == NULL)
            return false;

        CPointList PointList;
        CColModel &ColModel = CModelInfo::GetModelInfo(pVehicle->GetModelIndex())->GetColModel();
        CFormation::FindCoverPointsBehindBox(&PointList, TargetCoors, &pVehicle->GetMatrix(),
                                             &ColModel.GetBoundOffset(), &ColModel.GetBoundBoxMin(),
                                             &ColModel.GetBoundBoxMax(), 1000000.0f);
        if (PointList.m_nPoints == 2)
        {
            if ((PointList.m_aPoints[0] - pPed->GetPosition()).Magnitude2D() <
                (PointList.m_aPoints[1] - pPed->GetPosition()).Magnitude2D())
                ResultCoors = PointList.m_aPoints[0];
            else
                ResultCoors = PointList.m_aPoints[1];
            return true;
        }
        return false;
    }
    case 3:
        ResultCoors = pCoverPoint->m_Coors;
        return true;
    }

    return false;
}

UInt8 CCover::FindDirFromVector(CVector Dir)
{
    float Angle = CMaths::ATan2(-Dir.x, Dir.y);
    return (Angle > 0.0f ? Angle : Angle + TWOPI) * 255.0f / TWOPI;
}

CVector CCover::FindVectorFromDir(UInt8 Dir)
{
    CVector Result;

    Result.z = 0.0f;
    float Angle = Dir * (TWOPI / 256.0f);

    Result.x = -CMaths::Sin(Angle);
    Result.y = CMaths::Cos(Angle);

    return Result;
}

void CCover::RemoveCoverPointIfEntityLost(CCoverPoint *pPoint)
{
    switch (pPoint->m_Type)
    {
    case 1:
    case 2:
    case 3:
        if (pPoint->m_pEntity == NULL)
        {
            pPoint->m_Type = 0;
            m_NumPoints--;
        }
        break;
    }
}

bool CCover::DoesCoverPointStillProvideCover(CCoverPoint *pPoint, CVector TargetCoors)
{
    if (pPoint == NULL)
        return false;

    RemoveCoverPointIfEntityLost(pPoint);

    if (pPoint->m_Type == 0)
        return false;

    if (pPoint->m_Type == 3)
    {
        if (DotProduct(FindVectorFromDir(pPoint->m_CoverDirection), TargetCoors - pPoint->m_Coors) <= 0.0f)
            return false;
    }

    return true;
}

bool CCoverPoint::CanAccomodateAnotherPed()
{
    switch (m_Type)
    {
    case 0:
        return false;
    case 2:
        if (m_pPedsUsingThisCover[0] == NULL)
            return true;
        if (m_pPedsUsingThisCover[1])
            return true;
        return false;
    default:
        if (m_pPedsUsingThisCover[0] == NULL)
            return true;
        return false;
    }
}

void CCoverPoint::ReserveCoverPointForPed(CPed *pPed)
{
    for (Int32 C = 0; C < 2; C++)
    {
        if (m_pPedsUsingThisCover[C] == pPed)
            return;
        if (m_pPedsUsingThisCover[C] == NULL)
        {
            m_pPedsUsingThisCover[C] = pPed;
            pPed->RegisterReference((CEntity **)&m_pPedsUsingThisCover[C]);
            return;
        }
    }
}

void CCoverPoint::ReleaseCoverPointForPed(CPed *pPed)
{
    for (Int32 C = 0; C < 2; C++)
    {
        if (m_pPedsUsingThisCover[C] == pPed)
        {
            if (m_pPedsUsingThisCover[C])
                m_pPedsUsingThisCover[C]->CleanUpOldReference((CEntity **)&m_pPedsUsingThisCover[C]);
            m_pPedsUsingThisCover[C] = NULL;
        }
    }
}
