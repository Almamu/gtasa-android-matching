#include "pedpath.h"
#include "../Collision/ColModel.h"
#include "../Core/Entity.h"
#include "../Core/PtrList.h"
#include "../Core/Sector.h"
#include "../Core/World.h"
#include "../Maths/Maths.h"
#include "../Maths/Vector.h"
#include "../ModelInfo/ModelInfo.h"

// A route for a ped round vehicles and objects (not with PPFLG_CANJUMPCARS) over a 40x40 grid of 0.7 m cells, centred halfway
// between the two points; the target has to be within 85% of the grid's 28 m. aNodes[x][y]: a node pointer's
// +-40 is the next cell in x and +-1 in y. The search spreads out from the target with a queue bucketed by distance
// (aDistList; a straight step costs 5, a diagonal 7) until it reaches the start, then walks back down the distances
// from the start, writing up to NumNodesRequested points
UInt8 CPedPath::CalcPedRoute(UInt8 Flag, CVector StartCoors, CVector TargetCoors, CVector *pCoorsList,
                             Int16 *pNumNodesGiven, Int16 NumNodesRequested)
{
    CPedPathNode aNodes[40][40];
    Int16 CountX, CountY, StartX, StartY, TargetX, TargetY;
    CVector TopLeftPoint, BottomRightPoint;
    CVector Diff, NodeCoors;
    Int16 CurrentDist, C;
    CPedPathNode aDistList[416];
    CPedPathNode *pStartNode, *pTargetNode, *pCurrentNode, *pNextNode;
    Int32 nLeft, nRight, nTop, nBottom;
    UInt8 Done;
    Int32 LoopX, LoopY;

    *pNumNodesGiven = 0;

    Diff = TargetCoors - StartCoors;

    if (ABS(Diff.x) > 28.0f * 0.85f || ABS(Diff.y) > 28.0f * 0.85f || ABS(Diff.z) > 28.0f * 0.85f)
        return false;

    TopLeftPoint = (StartCoors + TargetCoors) * 0.5f - CVector(14.0f, 14.0f, 0.0f);
    BottomRightPoint = TopLeftPoint + CVector(28.0f, 28.0f, 0.0f);

    StartX = (StartCoors.x - TopLeftPoint.x) / 0.7f;
    StartY = (StartCoors.y - TopLeftPoint.y) / 0.7f;
    TargetX = (TargetCoors.x - TopLeftPoint.x) / 0.7f;
    TargetY = (TargetCoors.y - TopLeftPoint.y) / 0.7f;

    if (StartX == TargetX && StartY == TargetY)
        return false;

    for (CountX = 0; CountX < 40; CountX++)
    {
        for (CountY = 0; CountY < 40; CountY++)
        {
            aNodes[CountX][CountY].BlockedState = false;
            aNodes[CountX][CountY].DistanceToTarget = CPedPathNode::LARGESTPOSSIBLEDISTANCE;
            aNodes[CountX][CountY].X = CountX;
            aNodes[CountX][CountY].Y = CountY;
        }
    }

    CWorld::AdvanceCurrentScanCode();

    nLeft = MAX((Int32)CMaths::Floor(TopLeftPoint.x / 50.0f + 60.0f), 0);
    nTop = MAX((Int32)CMaths::Floor(TopLeftPoint.y / 50.0f + 60.0f), 0);
    nRight = MIN((Int32)CMaths::Floor(BottomRightPoint.x / 50.0f + 60.0f), 119);
    nBottom = MIN((Int32)CMaths::Floor(BottomRightPoint.y / 50.0f + 60.0f), 119);

    if (Flag != PPFLG_CANJUMPCARS)
    {
        for (LoopY = nTop; LoopY <= nBottom; LoopY++)
        {
            for (LoopX = nLeft; LoopX <= nRight; LoopX++)
            {
                CRepeatSector &rsector = CWorld::GetRepeatSector(LoopX, LoopY);
                AddBlockadeSectorList(rsector.GetOverlapVehiclePtrList(), aNodes, &TopLeftPoint);
                AddBlockadeSectorList(rsector.GetOverlapObjectPtrList(), aNodes, &TopLeftPoint);
            }
        }
    }

    for (C = 0; C < 416; C++)
    {
        aDistList[C].pNext = NULL;
        aDistList[C].pPrevious = NULL;
    }

    pStartNode = &aNodes[StartX][StartY];
    pTargetNode = &aNodes[TargetX][TargetY];

    pTargetNode->BlockedState = false;

    aDistList[0].pNext = pTargetNode;
    pTargetNode->DistanceToTarget = 0;
    pTargetNode->pNext = NULL;
    pTargetNode->pPrevious = &aDistList[0];

    CurrentDist = 0;
    Done = false;
    while (!Done)
    {
        for (pCurrentNode = aDistList[CurrentDist].pNext; pCurrentNode; pCurrentNode = pCurrentNode->pNext)
        {
            if (pCurrentNode == pStartNode)
            {
                Done = true;
                break;
            }
            if (pCurrentNode->X > 0)
            {
                PossiblyAddThisNode(pCurrentNode - 40, CurrentDist + 5, aDistList);
                if (pCurrentNode->Y > 0)
                    PossiblyAddThisNode(pCurrentNode - 41, CurrentDist + 7, aDistList);
                if (pCurrentNode->Y < 39)
                    PossiblyAddThisNode(pCurrentNode - 39, CurrentDist + 7, aDistList);
            }
            if (pCurrentNode->X < 39)
            {
                PossiblyAddThisNode(pCurrentNode + 40, CurrentDist + 5, aDistList);
                if (pCurrentNode->Y > 0)
                    PossiblyAddThisNode(pCurrentNode + 39, CurrentDist + 7, aDistList);
                if (pCurrentNode->Y < 39)
                    PossiblyAddThisNode(pCurrentNode + 41, CurrentDist + 7, aDistList);
            }
            if (pCurrentNode->Y > 0)
                PossiblyAddThisNode(pCurrentNode - 1, CurrentDist + 5, aDistList);
            if (pCurrentNode->Y < 39)
                PossiblyAddThisNode(pCurrentNode + 1, CurrentDist + 5, aDistList);
        }
        if (Done)
            break;
        if (CurrentDist == 414)
            return false;
        CurrentDist++;
    }

    *pNumNodesGiven = 0;
    NodeCoors.z = StartCoors.z;

    while (*pNumNodesGiven < NumNodesRequested && pCurrentNode != pTargetNode)
    {
        if (pCurrentNode->X > 0 && (pCurrentNode - 40)->DistanceToTarget + 5 == pCurrentNode->DistanceToTarget)
            pNextNode = pCurrentNode - 40;
        else if (pCurrentNode->X < 39 && (pCurrentNode + 40)->DistanceToTarget + 5 == pCurrentNode->DistanceToTarget)
            pNextNode = pCurrentNode + 40;
        else if (pCurrentNode->Y > 0 && (pCurrentNode - 1)->DistanceToTarget + 5 == pCurrentNode->DistanceToTarget)
            pNextNode = pCurrentNode - 1;
        else if (pCurrentNode->Y < 39 && (pCurrentNode + 1)->DistanceToTarget + 5 == pCurrentNode->DistanceToTarget)
            pNextNode = pCurrentNode + 1;
        else if (pCurrentNode->X > 0 && pCurrentNode->Y > 0 &&
                 (pCurrentNode - 41)->DistanceToTarget + 7 == pCurrentNode->DistanceToTarget)
            pNextNode = pCurrentNode - 41;
        else if (pCurrentNode->X > 0 && pCurrentNode->Y < 39 &&
                 (pCurrentNode - 39)->DistanceToTarget + 7 == pCurrentNode->DistanceToTarget)
            pNextNode = pCurrentNode - 39;
        else if (pCurrentNode->X < 39 && pCurrentNode->Y > 0 &&
                 (pCurrentNode + 39)->DistanceToTarget + 7 == pCurrentNode->DistanceToTarget)
            pNextNode = pCurrentNode + 39;
        else if (pCurrentNode->X < 39 && pCurrentNode->Y < 39 &&
                 (pCurrentNode + 41)->DistanceToTarget + 7 == pCurrentNode->DistanceToTarget)
            pNextNode = pCurrentNode + 41;
        else
            pNextNode = NULL;

        pCoorsList[*pNumNodesGiven] = TopLeftPoint;
        pCoorsList[*pNumNodesGiven].x += pNextNode->X * 0.7f;
        pCoorsList[*pNumNodesGiven].y += pNextNode->Y * 0.7f;
        (*pNumNodesGiven)++;

        pCurrentNode = pNextNode;
    }

    return true;
}

// Move an unblocked node into the bucket for Distance if that's shorter than what it has (LARGESTPOSSIBLEDISTANCE: not reached yet)
inline void CPedPath::PossiblyAddThisNode(CPedPathNode *pNode, Int16 Distance, CPedPathNode *pDistList)
{
    if (!pNode->BlockedState && pNode->DistanceToTarget > Distance)
    {
        if (pNode->DistanceToTarget != CPedPathNode::LARGESTPOSSIBLEDISTANCE)
            RemoveNodeFromList(pNode);
        AddNodeToList(pNode, Distance, pDistList);
    }
}

inline void CPedPath::RemoveNodeFromList(CPedPathNode *pNode)
{
    pNode->pPrevious->pNext = pNode->pNext;
    if (pNode->pNext)
        pNode->pNext->pPrevious = pNode->pPrevious;
}

inline void CPedPath::AddNodeToList(CPedPathNode *pNode, Int16 Dist, CPedPathNode *pDistList)
{
    pNode->pNext = pDistList[Dist].pNext;
    pNode->pPrevious = &pDistList[Dist];
    if (pDistList[Dist].pNext)
        pDistList[Dist].pNext->pPrevious = pNode;
    pDistList[Dist].pNext = pNode;
    pNode->DistanceToTarget = Dist;
}

void CPedPath::AddBlockade(CEntity *pEntity, CPedPathNode (*aNodes)[40], CVector *pTopLeftPoint)
{
    CVector Forward, Side;
    float DeltaX, DeltaY, DeltaThingX, DeltaThingY;
    float LengthFront, LengthBack, HalfWidth;
    float DotProductFront, DotProductSide;
    Int16 CountX, CountY;

    LengthFront = pEntity->GetColModel().GetBoundBoxMax().y + 0.3f;
    LengthBack = pEntity->GetColModel().GetBoundBoxMin().y - 0.3f;
    HalfWidth = pEntity->GetColModel().GetBoundBoxMax().x + 0.3f;

    Forward.x = pEntity->GetMatrix().xy;
    Forward.y = pEntity->GetMatrix().yy;
    Side.x = pEntity->GetMatrix().GetRight().x;
    Side.y = pEntity->GetMatrix().GetRight().y;

    DeltaThingX = pTopLeftPoint->x - pEntity->GetMatrix().GetTranslate().x;
    DeltaThingY = pTopLeftPoint->y - pEntity->GetMatrix().GetTranslate().y;

    if (pEntity->GetBoundCentre().x + pEntity->GetBoundRadius() < pTopLeftPoint->x ||
        pEntity->GetBoundCentre().y + pEntity->GetBoundRadius() < pTopLeftPoint->y ||
        pEntity->GetBoundCentre().x - pEntity->GetBoundRadius() > pTopLeftPoint->x + 28.0f ||
        pEntity->GetBoundCentre().y - pEntity->GetBoundRadius() > pTopLeftPoint->y + 28.0f)
        return;

    for (CountX = 0; CountX < 40; CountX++)
    {
        DeltaX = DeltaThingX + CountX * 0.7f;
        for (CountY = 0; CountY < 40; CountY++)
        {
            if (!aNodes[CountX][CountY].BlockedState)
            {
                DeltaY = DeltaThingY + CountY * 0.7f;

                DotProductSide = Side.x * DeltaX + Side.y * DeltaY;
                if (ABS(DotProductSide) < HalfWidth)
                {
                    DotProductFront = DeltaX * Forward.x + DeltaY * Forward.y;
                    if (DotProductFront < LengthFront && DotProductFront > LengthBack)
                        aNodes[CountX][CountY].BlockedState = true;
                }
            }
        }
    }
}

void CPedPath::AddBlockadeSectorList(CPtrList &list, CPedPathNode (*aNodes)[40], CVector *pTopLeftPoint)
{
    CPtrNode *pNode = list.GetHeadPtr();

    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != CWorld::GetCurrentScanCode() && pEntity->GetUsesCollision())
        {
            pEntity->SetScanCode(CWorld::GetCurrentScanCode());
            AddBlockade(pEntity, aNodes, pTopLeftPoint);
        }
    }
}

void CPedPath::AddBuildingBlockade(CEntity *pEntity, CPedPathNode (*aNodes)[40], CVector *pTopLeftPoint)
{
    CVector Forward, Side;
    float DeltaX, DeltaY, DeltaThingX, DeltaThingY;
    float LengthFront, LengthBack, HalfWidth;
    float DotProductFront, DotProductSide;
    Int16 CountX, CountY;

    if (!pEntity->GetIsTypeBuilding())
        return;

    LengthFront = pEntity->GetColModel().GetBoundBoxMax().y + 0.3f;
    LengthBack = pEntity->GetColModel().GetBoundBoxMin().y - 0.3f;
    HalfWidth = pEntity->GetColModel().GetBoundBoxMax().x + 0.3f;

    Forward.x = pEntity->GetMatrix().xy;
    Forward.y = pEntity->GetMatrix().yy;
    Side.x = pEntity->GetMatrix().GetRight().x;
    Side.y = pEntity->GetMatrix().GetRight().y;

    DeltaThingX = pTopLeftPoint->x - pEntity->GetMatrix().GetTranslate().x;
    DeltaThingY = pTopLeftPoint->y - pEntity->GetMatrix().GetTranslate().y;

    if (pEntity->GetBoundCentre().x + pEntity->GetBoundRadius() < pTopLeftPoint->x ||
        pEntity->GetBoundCentre().y + pEntity->GetBoundRadius() < pTopLeftPoint->y ||
        pEntity->GetBoundCentre().x - pEntity->GetBoundRadius() > pTopLeftPoint->x + 28.0f ||
        pEntity->GetBoundCentre().y - pEntity->GetBoundRadius() > pTopLeftPoint->y + 28.0f)
        return;

    for (CountX = 0; CountX < 40; CountX++)
    {
        DeltaX = DeltaThingX + CountX * 0.7f;
        for (CountY = 0; CountY < 40; CountY++)
        {
            if (!aNodes[CountX][CountY].BlockedState)
            {
                DeltaY = DeltaThingY + CountY * 0.7f;

                DotProductSide = Side.x * DeltaX + Side.y * DeltaY;
                if (ABS(DotProductSide) < HalfWidth)
                {
                    DotProductFront = DeltaX * Forward.x + DeltaY * Forward.y;
                    if (DotProductFront < LengthFront && DotProductFront > LengthBack)
                        aNodes[CountX][CountY].BlockedState = true;
                }
            }
        }
    }
}

void CPedPath::AddBuildingBlockadeSectorList(CPtrList &list, CPedPathNode (*aNodes)[40], CVector *pTopLeftPoint)
{
    CPtrNode *pNode = list.GetHeadPtr();

    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetScanCode() != CWorld::GetCurrentScanCode() && pEntity->GetUsesCollision())
        {
            pEntity->SetScanCode(CWorld::GetCurrentScanCode());
            AddBuildingBlockade(pEntity, aNodes, pTopLeftPoint);
        }
    }
}
