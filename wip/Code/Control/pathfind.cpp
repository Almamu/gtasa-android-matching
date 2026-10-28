// Not matching yet (chunk #90): 67 of 83 drafted functions match.
// Not drafted (10): DoPathSearch, FindNodeClosestToCoors, FindNextNodeWandering, GeneratePedCreationCoors,
//   GeneratePedCreationCoors_Interior, Find2NodesForCarCreation, FindNodePairClosestToCoors,
//   CAutomobile::HasCarStoppedBecauseOfLight, CompleteNewInterior, RemoveInterior.
// Drafted, not matching (16):
//   CheckGrid: its empty debug loop is deleted (2 bytes against 52).
//   CountFloodFillGroups (366/390): the 0x80 select for the group colour isn't reproduced.
//   SwitchRoadsOffInAreaForOneRegion (352/372), SwitchRoadsOffInArea (478/462): address hoisting.
//   FindNthNodeClosestToCoors (332/324), RecordNodesClosestToCoors (288/300), RecordNodesInCircle (324/316):
//     registers and loop peeling.
//   ThisNodeWillLeadIntoADeadEnd (164/156), SwitchOffNodeAndNeighbours (448/440): registers.
//   TakeWidthIntoAccountForCoors: same size, the original has an sxth on RandomSeed.
//   TakeWidthIntoAccountForWandering (196/200).
//   AddInteriorLink: our loop unrolls fully (360/112).
//   FindNodeOrientationForCarPlacement (352/364), FindParkingNodeInArea (same size), SetOneAdjacentNodeForThisNode
//     (328/332), AddDynamicLinkBetween2Nodes_For1Node (614/590): first drafts, not looked at yet.
#include "pathfind.h"
#include "Route.h"
#include "../Core/Debug.h"
#include "../Core/General.h"
#include "../Collision/Collision.h"
#include "../Maths/Maths.h"
#include "../Maths/Vector2D.h"
#include "../Renderer/Streaming.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Heli.h"
#include "../Peds/Ped.h"
#include "../Core/Pools.h"
#include "../Core/player.h"
#include "../Vehicles/Vehicle.h"
#include "../Core/Timer.h"
#include "../RwStuff/MemoryMgr.h"
#include "../../RWMBR/SDK/src/plcore/babinary.h"
#include "../../RWMBR/SDK/src/plcore/bastream.h"
#include <stdio.h>

class CTempExternalNode;

CPathFind ThePaths;

bool bDontBuildPaths;

CPathInfoForObject *DetachedInfoForTileCars;
CPathInfoForObject *DetachedInfoForTilePeds;
CTempExternalNode *TempExternalNodes;

CNodeAddress EmptyNodeAddress;

Int32 NumDetachedPedNodeGroups;
Int32 NumDetachedCarNodeGroups;

Int32 NumTempExternalNodes;

void BitfieldError(char *, char *, int)
{
}

template <class T>
void SwapEndianness(T *)
{
}

template void SwapEndianness<CPathNode>(CPathNode *);

void CPathFind::Init()
{
    NumTempExternalNodes = 0;
    NumNodeSwitches = 0;
    bActiveRequestForRegions = false;

    for (Int32 C = 0; C < 72; C++)
    {
        pNodes[C] = NULL;
        pLinks[C] = NULL;
        pAdjacentNodes[C] = NULL;
        pAdjacentNodesDist[C] = NULL;
        pAdjacentNodesFlags[C] = NULL;
        pAdjacentLinks[C] = NULL;
        pTNodes[C] = NULL;
    }

    for (Int32 C = 0; C < 8; C++)
        InteriorID[C] = 0xffffffff;
}

void CPathFind::ReInit()
{
    ReleaseRequestedNodes();
    NumNodeSwitches = 0;
}

void CPathFind::PreparePathData()
{
}

void CPathFind::LoadPathFindData(Int32 Region)
{
    CTimer::Suspend();

    sprintf(gString, "data\\paths\\nodes%d.dat", Region);
    RwStream *pStream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, gString);

    LoadPathFindData(pStream, Region);

    RwStreamClose(pStream, NULL);

    CTimer::Resume();
}

void CPathFind::LoadPathFindData(RwStream *pStream, Int32 Region)
{
    RwStreamReadInt32(pStream, &NumNodes[Region], 4);
    RwStreamReadInt32(pStream, &NumNodesCarNodes[Region], 4);
    RwStreamReadInt32(pStream, &NumNodesPedNodes[Region], 4);
    RwStreamReadInt32(pStream, &NumCarPathLinks[Region], 4);
    RwStreamReadInt32(pStream, &NumAdjNodesOnList[Region], 4);

    if (NumNodes[Region])
    {
        pNodes[Region] = (CPathNode *)CMemoryMgr::Malloc(NumNodes[Region] * sizeof(CPathNode));
        RwStreamRead(pStream, pNodes[Region], NumNodes[Region] * sizeof(CPathNode));
    }
    else
    {
        pNodes[Region] = (CPathNode *)CMemoryMgr::Malloc(sizeof(CPathNode));
    }

    if (NumCarPathLinks[Region])
    {
        pLinks[Region] = (CCarPathLink *)CMemoryMgr::Malloc(NumCarPathLinks[Region] * sizeof(CCarPathLink));
        RwStreamRead(pStream, pLinks[Region], NumCarPathLinks[Region] * sizeof(CCarPathLink));
    }
    else
    {
        pLinks[Region] = NULL;
    }

    if (NumAdjNodesOnList[Region])
    {
        pAdjacentNodes[Region] =
            (CNodeAddress *)CMemoryMgr::Malloc((NumAdjNodesOnList[Region] + 192) * sizeof(CNodeAddress));
        pAdjacentLinks[Region] = (CLinkAddress *)CMemoryMgr::Malloc(NumAdjNodesOnList[Region] * sizeof(CLinkAddress));
        pAdjacentNodesDist[Region] = (UInt8 *)CMemoryMgr::Malloc(NumAdjNodesOnList[Region] + 192);
        pAdjacentNodesFlags[Region] = (UInt8 *)CMemoryMgr::Malloc(NumAdjNodesOnList[Region] + 192);

        RwStreamRead(pStream, pAdjacentNodes[Region], (NumAdjNodesOnList[Region] + 192) * sizeof(CNodeAddress));
        RwStreamRead(pStream, pAdjacentLinks[Region], NumAdjNodesOnList[Region] * sizeof(CLinkAddress));
        RwStreamRead(pStream, pAdjacentNodesDist[Region], NumAdjNodesOnList[Region] + 192);
        RwStreamRead(pStream, pAdjacentNodesFlags[Region], NumAdjNodesOnList[Region] + 192);
    }
    else
    {
        pAdjacentNodes[Region] = NULL;
        pAdjacentLinks[Region] = NULL;
        pAdjacentNodesDist[Region] = NULL;
        pAdjacentNodesFlags[Region] = NULL;
    }

    for (Int32 C = 0; C < NumNodes[Region]; C++)
    {
        pNodes[Region][C].SwitchedOffOriginal = pNodes[Region][C].SwitchedOff;
    }

    for (Int32 C = 0; C < NumNodeSwitches; C++)
    {
        SwitchRoadsOffInAreaForOneRegion(NodeSwitches[C].MinX, NodeSwitches[C].MaxX, NodeSwitches[C].MinY,
                                         NodeSwitches[C].MaxY, NodeSwitches[C].MinZ, NodeSwitches[C].MaxZ,
                                         NodeSwitches[C].bOff, NodeSwitches[C].bCars, Region, false);
    }

    for (Int32 C = 0; C < 16; C++)
        OldAdjNodeIndex[Region][C] = NewAdjNodeIndex[Region][C] = -1;
}

void CPathFind::UnLoadPathFindData(Int32 Region)
{
    if (pNodes[Region])
        CMemoryMgr::Free(pNodes[Region]);
    if (pLinks[Region])
        CMemoryMgr::Free(pLinks[Region]);
    if (pAdjacentNodes[Region])
        CMemoryMgr::Free(pAdjacentNodes[Region]);
    if (pAdjacentLinks[Region])
        CMemoryMgr::Free(pAdjacentLinks[Region]);
    if (pAdjacentNodesDist[Region])
        CMemoryMgr::Free(pAdjacentNodesDist[Region]);
    if (pAdjacentNodesFlags[Region])
        CMemoryMgr::Free(pAdjacentNodesFlags[Region]);

    pNodes[Region] = NULL;
    pLinks[Region] = NULL;
    pAdjacentNodes[Region] = NULL;
    pAdjacentLinks[Region] = NULL;
    pAdjacentNodesDist[Region] = NULL;
    pAdjacentNodesFlags[Region] = NULL;
}

static CNodeAddress aNodesToBeCleared[5000];

void CPathFind::ComputeRoute(const UInt8 GraphType, const CVector &StartCoors, const CVector &TargetCoors,
                             const CNodeAddress &StartNode, CNodeRoute &route)
{
    Int16 NumNodesFound = 0;
    CNodeAddress NodesFound[8];

    DoPathSearch(GraphType, StartCoors, StartNode, TargetCoors, NodesFound, &NumNodesFound, 8, NULL, 999999.9f, NULL,
                 999999.9f, false, EmptyNodeAddress, false, false);

    route.Clear();
    for (Int32 C = 0; C < NumNodesFound; C++)
        route.Add(NodesFound[C]);
}

void CPathFind::RemoveBadStartNode(CVector StartCoors, CNodeAddress *pNodeList, Int16 *pNumNodes)
{
    float DeltaX1, DeltaY1, DeltaX2, DeltaY2;
    Int16 C;

    if (*pNumNodes < 2)
        return;

    if (!IsRegionLoaded(pNodeList[0]))
        return;
    if (!IsRegionLoaded(pNodeList[1]))
        return;

    CPathNode *pNode0 = FindNodePointer(pNodeList[0]);
    CPathNode *pNode1 = FindNodePointer(pNodeList[1]);

    DeltaX1 = pNode0->GetCoors().x - StartCoors.x;
    DeltaY1 = pNode0->GetCoors().y - StartCoors.y;
    DeltaX2 = pNode1->GetCoors().x - StartCoors.x;
    DeltaY2 = pNode1->GetCoors().y - StartCoors.y;

    if (DeltaX1 * DeltaX2 + DeltaY1 * DeltaY2 < 0.0f)
    {
        (*pNumNodes)--;

        for (C = 0; C < *pNumNodes; C++)
        {
            pNodeList[C] = pNodeList[C + 1];
        }
    }
}

void CPathFind::CountFloodFillGroups(UInt8 GraphType)
{
    CPathNode *pCurrNode, *pCandidateNode;
    CPathNode *pSearchNode, *pToDoList;
    Int16 Neighbours;
    Int32 StartNode, EndNode, Node;
    CNodeAddress CandidateNode;
    UInt16 CurrentColour;

    for (Int32 Region = 0; Region < 64; Region++)
    {
        switch (GraphType)
        {
        case 0:
            StartNode = 0;
            EndNode = NumNodesCarNodes[Region];
            break;
        case 1:
            StartNode = NumNodesCarNodes[Region];
            EndNode = NumNodes[Region];
            break;
        }

        for (Node = StartNode; Node < EndNode; Node++)
        {
            pNodes[Region][Node].Group = 0;
        }
    }

    CurrentColour = 0;

    while (1)
    {
        CurrentColour++;

        pSearchNode = NULL;
        for (Int32 SearchRegion = 0; SearchRegion < 64 && !pSearchNode; SearchRegion++)
        {
            switch (GraphType)
            {
            case 0:
                StartNode = 0;
                EndNode = NumNodesCarNodes[SearchRegion];
                break;
            case 1:
                StartNode = NumNodesCarNodes[SearchRegion];
                EndNode = NumNodes[SearchRegion];
                break;
            }

            for (Int32 SearchNode = StartNode; SearchNode < EndNode; SearchNode++)
            {
                if (pNodes[SearchRegion][SearchNode].Group == 0)
                {
                    pSearchNode = &pNodes[SearchRegion][SearchNode];
                    break;
                }
            }
        }

        if (!pSearchNode)
            return;

        pSearchNode->Group = CurrentColour;
        pSearchNode->SetNext(NULL);
        pToDoList = pSearchNode;

        while (pToDoList)
        {
            pCurrNode = pToDoList;
            pToDoList = pToDoList->GetNext();

            for (Neighbours = 0; Neighbours < pCurrNode->NumberAdjNodes; Neighbours++)
            {
                CandidateNode =
                    pAdjacentNodes[pCurrNode->Address.GetRegion()][pCurrNode->IndexAdjacentNodes + Neighbours];
                pCandidateNode = FindNodePointer(CandidateNode);

                if (pCandidateNode->Group == 0)
                {
                    pCandidateNode->Group = CurrentColour;
                    pCandidateNode->SetNext(pToDoList);
                    pToDoList = pCandidateNode;
                }
            }
        }
    }
}

void CPathFind::CheckGrid()
{
    for (Int32 Region = 0; Region < 64; Region++)
    {
        for (Int32 Node = 0; Node < NumNodesCarNodes[Region] + NumNodesPedNodes[Region]; Node++)
        {
        }
    }
}

Int16 DummyResult;
Int16 DummyResult2;
CNodeAddress NodeList[32];

bool CPathFind::TestCoorsCloseness(CVector Coors, UInt8 GraphType, CVector PlayerCoors)
{
    float Distance;
    CNodeAddress Empty;

    DoPathSearch(GraphType, PlayerCoors, Empty, Coors, NULL, &DummyResult2, 0, &Distance, 50.0f, NULL, 100.0f, false,
                 EmptyNodeAddress, false, false);

    if (Distance < 100.0f)
        return true;
    else
        return false;
}

float CPathFind::CalcRoadDensity(float TestX, float TestY)
{
    float DensityCount = 0.0f;
    Int32 Region, Node, Link;
    Int32 DbgNodesInArea;
    float DeltaX, DeltaY, Length;
    CPathNode *pNode, *pOtherNode;
    CNodeAddress OtherNode;

    for (Region = 0; Region < 64; Region++)
    {
        if (pNodes[Region])
        {
            for (Node = 0; Node < NumNodesCarNodes[Region]; Node++)
            {
                pNode = &pNodes[Region][Node];
                if (CMaths::Abs(pNode->GetCoors().x - TestX) < 80.0f &&
                    CMaths::Abs(pNode->GetCoors().y - TestY) < 80.0f)
                {
                    for (Link = 0; Link < pNode->NumberAdjNodes; Link++)
                    {
                        OtherNode = pAdjacentNodes[Region][pNode->IndexAdjacentNodes + Link];
                        if (IsRegionLoaded(OtherNode))
                        {
                            pOtherNode = FindNodePointer(OtherNode);

                            DeltaX = pNode->GetCoors().x - pOtherNode->GetCoors().x;
                            DeltaY = pNode->GetCoors().y - pOtherNode->GetCoors().y;
                            Length = CMaths::Sqrt(DeltaX * DeltaX + DeltaY * DeltaY);

                            CLinkAddress AdjacentLink = pAdjacentLinks[Region][pNode->IndexAdjacentNodes + Link];
                            if (IsRegionLoaded(AdjacentLink))
                            {
                                DensityCount += Length * FindLinkPointer(AdjacentLink)->LanesTo;
                                DensityCount += Length * FindLinkPointer(AdjacentLink)->LanesFro;
                            }
                        }
                    }
                }
            }
        }
    }

    return DensityCount / 2500.0f;
}

void CPathFind::RemoveNodeFromList(CPathNode *pNode)
{
    pNode->GetPrevious()->SetNext(pNode->GetNext());
    if (pNode->GetNext())
        pNode->GetNext()->SetPrevious(pNode->GetPrevious());

    NodesOnListDuringPathfinding--;
}

void CPathFind::AddNodeToList(CPathNode *pNode, Int32 Dist)
{
    Int32 HashValue = FindHashValue(Dist);

    pNode->SetNext(apHashTable[HashValue]);
    pNode->SetPrevious((CPathNode *)&apHashTable[HashValue]);

    if (apHashTable[HashValue])
        apHashTable[HashValue]->SetPrevious(pNode);

    apHashTable[HashValue] = pNode;

    pNode->DistanceToTarget = Dist;

    NodesOnListDuringPathfinding++;
}

float CPathFind::CalcDistToAnyConnectingLinks(CPathNode *pNode, CVector SearchCoors)
{
    float SmallestDist = 999999.9f;

    for (Int32 AdjNode = 0; AdjNode < pNode->NumberAdjNodes; AdjNode++)
    {
        CNodeAddress OtherNode = pAdjacentNodes[pNode->Address.GetRegion()][pNode->IndexAdjacentNodes + AdjNode];

        if (IsRegionLoaded(OtherNode))
        {
            CPathNode *pOtherNode = FindNodePointer(OtherNode);

            CVector Crs1 = pNode->GetCoors();
            CVector Crs2 = pOtherNode->GetCoors();

            SmallestDist = CMaths::Min(SmallestDist, CCollision::DistToLineSqr(&Crs1, &Crs2, &SearchCoors));
        }
    }

    return CMaths::Sqrt(SmallestDist);
}

void CPathFind::FindNodeClosestInRegion(CNodeAddress *pNodeFound, UInt16 Region, CVector SearchCoors, UInt8 GraphType,
                                        float *pClosestDist, bool bIgnoreSwitchedOff, bool bIgnoreAlreadyFound,
                                        bool bBoatNodes, bool bIgnoreInteriors)
{
    Int32 StartNode, EndNode, Node;

    if (pNodes[Region])
    {
        switch (GraphType)
        {
        case 0:
            StartNode = 0;
            EndNode = NumNodesCarNodes[Region];
            break;
        case 1:
            StartNode = NumNodesCarNodes[Region];
            EndNode = NumNodes[Region];
            break;
        }

        for (Node = StartNode; Node < EndNode; Node++)
        {
            CPathNode *pNode = &pNodes[Region][Node];

            if ((!bIgnoreSwitchedOff || !pNode->SwitchedOff) && (!bIgnoreAlreadyFound || !pNode->AlreadyFound) &&
                bBoatNodes == pNode->WaterNode)
            {
                float DistToNode = (CMaths::Abs(pNode->GetCoors().x - SearchCoors.x) +
                                    CMaths::Abs(pNode->GetCoors().y - SearchCoors.y) +
                                    3.0f * CMaths::Abs(pNode->GetCoors().z - SearchCoors.z)) *
                                   0.3f;

                if (DistToNode < *pClosestDist)
                {
                    float TotalDist = DistToNode + CalcDistToAnyConnectingLinks(pNode, SearchCoors) * 0.2f;

                    if (TotalDist < *pClosestDist)
                    {
                        *pClosestDist = TotalDist;
                        pNodeFound->Set(Region, Node);
                    }
                }
            }
        }
    }
}

CNodeAddress CPathFind::FindNthNodeClosestToCoors(CVector SearchCoors, UInt8 GraphType, float CutoffDist,
                                                  bool bIgnoreSwitchedOff, bool bIgnoreBetweenLevels, Int32 N,
                                                  bool bWaterNode, bool bIgnoreInteriors, CNodeAddress *pNMinus1th)
{
    Int32 Region, StartNode, EndNode, Node;
    CNodeAddress NodeFound;

    for (Region = 0; Region < 72; Region++)
    {
        if (pNodes[Region])
        {
            switch (GraphType)
            {
            case 0:
                StartNode = 0;
                EndNode = NumNodesCarNodes[Region];
                break;
            case 1:
                StartNode = NumNodesCarNodes[Region];
                EndNode = NumNodes[Region];
                break;
            }

            for (Node = StartNode; Node < EndNode; Node++)
            {
                CPathNode *pNode = &pNodes[Region][Node];
                pNode->AlreadyFound = false;
            }
        }
    }

    for (Node = 0; Node < N; Node++)
    {
        NodeFound = FindNodeClosestToCoors(SearchCoors, GraphType, CutoffDist, bIgnoreSwitchedOff, false, true,
                                           bWaterNode, bIgnoreInteriors);
        if (pNMinus1th)
        {
            *pNMinus1th = NodeFound;
        }
        if (NodeFound.IsEmpty())
        {
            return NodeFound;
        }

        FindNodePointer(NodeFound)->AlreadyFound = true;
    }

    return FindNodeClosestToCoors(SearchCoors, GraphType, CutoffDist, bIgnoreSwitchedOff, false, true, bWaterNode,
                                  false);
}

bool CPathFind::These2NodesAreAdjacent(CNodeAddress Node1, CNodeAddress Node2)
{
    for (Int32 C = 0; C < ThePaths.FindNodePointer(Node1)->NumberAdjNodes; C++)
    {
        if (ThePaths.pAdjacentNodes[Node1.GetRegion()][ThePaths.FindNodePointer(Node1)->IndexAdjacentNodes + C] ==
            Node2)
        {
            return true;
        }
    }
    return false;
}

void CPathFind::RecordNodesClosestToCoors(CVector SearchCoors, UInt8 GraphType, Int32 NoOfNodes,
                                          CNodeAddress *ClosestNodes, float CutoffDist, bool bIgnoreSwitchedOff,
                                          bool bIgnoreBetweenLevels, bool bWaterNode, bool bIgnoreInteriors)
{
    Int32 N, Region, StartNode, EndNode, Node;
    CNodeAddress NodeFound;

    for (Region = 0; Region < 72; Region++)
    {
        if (pNodes[Region])
        {
            switch (GraphType)
            {
            case 0:
                StartNode = 0;
                EndNode = NumNodesCarNodes[Region];
                break;
            case 1:
                StartNode = NumNodesCarNodes[Region];
                EndNode = NumNodes[Region];
                break;
            }

            for (Node = StartNode; Node < EndNode; Node++)
            {
                pNodes[Region][Node].AlreadyFound = false;
            }
        }
    }

    for (N = 0; N < NoOfNodes; N++)
    {
        NodeFound = FindNodeClosestToCoors(SearchCoors, GraphType, CutoffDist, bIgnoreSwitchedOff, false, true,
                                           bWaterNode, bIgnoreInteriors);
        if (NodeFound.IsEmpty())
        {
            return;
        }

        FindNodePointer(NodeFound)->AlreadyFound = true;
        ClosestNodes[N] = NodeFound;
    }
}

Int32 CPathFind::RecordNodesInCircle(const CVector &Centre, const float Radius, UInt8 GraphType, Int32 NoOfNodes,
                                     CNodeAddress *Nodes, bool bIgnoreSwitchedOff, bool bIgnoreBetweenLevels,
                                     bool bIgnoreAlreadyFound, bool bBoatNodes, bool bIgnoreInteriors)
{
    Int32 NumNodesFound = 0;
    Int32 Region, StartNode, EndNode, Node;

    for (Region = 0; Region < 72; Region++)
    {
        if (pNodes[Region])
        {
            switch (GraphType)
            {
            case 0:
                StartNode = 0;
                EndNode = NumNodesCarNodes[Region];
                break;
            case 1:
                StartNode = NumNodesCarNodes[Region];
                EndNode = NumNodes[Region];
                break;
            }

            for (Node = StartNode; Node < EndNode; Node++)
            {
                CPathNode *pNode = &pNodes[Region][Node];

                if ((!bIgnoreSwitchedOff || !pNode->SwitchedOff) && (!bIgnoreAlreadyFound || !pNode->AlreadyFound) &&
                    bBoatNodes == pNode->WaterNode)
                {
                    if ((Centre - pNode->GetCoors()).MagnitudeSqr() < Radius * Radius)
                    {
                        Nodes[NumNodesFound].Set(Region, Node);
                        NumNodesFound++;
                        if (NumNodesFound == NoOfNodes)
                        {
                            return NumNodesFound;
                        }
                    }
                }
            }
        }
    }

    return NumNodesFound;
}

CNodeAddress CPathFind::FindNodeClosestToCoorsFavourDirection(CVector SearchCoors, UInt8 GraphType, float DirX,
                                                              float DirY)
{
    Int32 Region, Node;
    float ClosestDist, ThisDist;
    Int32 StartNode, EndNode;
    float DiffX, DiffY, Length;
    CNodeAddress ClosestNode;

    Length = CMaths::Sqrt(DirX * DirX + DirY * DirY);
    if (Length != 0.0f)
    {
        DirX /= Length;
        DirY /= Length;
    }
    else
    {
        DirX = 1.0f;
    }

    ClosestDist = 10000.0f;

    for (Region = 0; Region < 72; Region++)
    {
        if (pNodes[Region])
        {
            switch (GraphType)
            {
            case 0:
                StartNode = 0;
                EndNode = NumNodesCarNodes[Region];
                break;
            case 1:
                StartNode = NumNodesCarNodes[Region];
                EndNode = NumNodes[Region];
                break;
            }

            for (Node = StartNode; Node < EndNode; Node++)
            {
                CPathNode *pNode = &pNodes[Region][Node];

                DiffX = pNode->GetCoors().x - SearchCoors.x;
                DiffY = pNode->GetCoors().y - SearchCoors.y;
                ThisDist =
                    CMaths::Abs(DiffX) + CMaths::Abs(DiffY) + CMaths::Abs(pNode->GetCoors().z - SearchCoors.z) * 3.0f;

                if (ThisDist < ClosestDist)
                {
                    Length = CMaths::Sqrt(DiffX * DiffX + DiffY * DiffY);
                    if (Length != 0.0f)
                    {
                        DiffX /= Length;
                        DiffY /= Length;
                    }
                    else
                    {
                        DiffX = 1.0f;
                    }

                    ThisDist += (DirX * DiffX + DirY * DiffY - 1.0f) * -20.0f;

                    if (ThisDist < ClosestDist)
                    {
                        ClosestDist = ThisDist;
                        ClosestNode.Set(Region, Node);
                    }
                }
            }
        }
    }

    return ClosestNode;
}

float CPathFind::FindNodeOrientationForCarPlacement(CNodeAddress CarNode)
{
    CVector Diff;
    CNodeAddress AdjNode;
    Int32 NodeToUse;

    if (!IsRegionLoaded(CarNode))
        return 0.0f;

    CPathNode *pNode = FindNodePointer(CarNode);

    if (pNode->NumberAdjNodes == 0)
        return 0.0f;

    NodeToUse = 0;
    if (pNode->NumberAdjNodes > 1)
    {
        for (NodeToUse = 0; NodeToUse < pNode->NumberAdjNodes - 1; NodeToUse++)
        {
            CLinkAddress AdjLink = pAdjacentLinks[CarNode.GetRegion()][pNode->IndexAdjacentNodes + NodeToUse];
            if (IsRegionLoaded(AdjLink))
            {
                if (FindLinkPointer(AdjLink)->Node1 == CarNode)
                {
                    if (FindLinkPointer(AdjLink)->LanesFro)
                        break;
                }
                else
                {
                    if (FindLinkPointer(AdjLink)->LanesTo)
                        break;
                }
            }
        }
    }

    AdjNode = pAdjacentNodes[CarNode.GetRegion()][pNode->IndexAdjacentNodes + NodeToUse];
    if (!IsRegionLoaded(AdjNode))
        return 0.0f;

    CPathNode *pAdjNode = FindNodePointer(AdjNode);
    Diff = pAdjNode->GetCoors() - pNode->GetCoors();

    Diff.z = 0.0f;
    Diff.Normalise();

    return CMaths::ATan2(-Diff.x, Diff.y) * 180.0f / PI;
}

float CPathFind::FindNodeOrientationForCarPlacementFacingDestination(CNodeAddress CarNode, float DestX, float DestY,
                                                                     bool bTowardsDest)
{
    return 0.0f;
}

void CPathFind::AllocatePathFindInfoMem()
{
}

void CPathFind::StoreNodeInfoCar(Int16 ObjectNum, Int16 NodeNum, Int8 TypeOfNode, Int8 LinkedTo, Int16 X, Int16 Y,
                                 Int16 Z, float Width, Int8 LanesIn, Int8 LanesOut, bool bSwitchedOff,
                                 bool bBetweenLevels, UInt8 Speed, bool bRoadBlock, bool bWaterNode, UInt8 Density,
                                 UInt8 SpecialFunction)
{
}

void CPathFind::StoreNodeInfoPed(Int16 ObjectNum, Int16 NodeNum, Int8 TypeOfNode, Int8 LinkedTo, Int16 X, Int16 Y,
                                 Int16 Z, float Width, bool OnRoad, UInt8 Density, bool bDontWanderHere,
                                 UInt8 SpecialFunction)
{
}

void CPathFind::StoreDetachedNodeInfoPed(Int32 NodeNumber, Int8 TypeOfNode, Int32 LinkedTo, float X, float Y, float Z,
                                         float Width, bool OnRoad, bool bSwitchedOff, bool bBetweenLevels,
                                         UInt8 Density, bool bDontWanderHere, UInt8 ArgSpecialFunction,
                                         bool bInteriorNode)
{
}

void CPathFind::StoreDetachedNodeInfoCar(Int32 NodeNumber, Int8 TypeOfNode, Int32 LinkedTo, float X, float Y, float Z,
                                         float Width, Int8 LanesIn, Int8 LanesOut, bool bSwitchedOff,
                                         bool bBetweenLevels, UInt8 Speed, bool bRoadBlock, bool bWaterNode,
                                         UInt8 Density, bool bUnderBridge, UInt8 ArgSpecialFunction)
{
}

void CPathFind::RegisterMarker(CVector *pCoors)
{
}

bool CPathFind::ThisNodeWillLeadIntoADeadEnd(CPathNode *pToNode, CPathNode *pFromNode)
{
    while (1)
    {
        CPathNode *pNextNode = NULL;

        for (Int32 C = 0; C < pToNode->NumberAdjNodes; C++)
        {
            CNodeAddress AdjNode =
                ThePaths.pAdjacentNodes[pToNode->Address.GetRegion()][pToNode->IndexAdjacentNodes + C];

            if (IsRegionLoaded(AdjNode))
            {
                CPathNode *pAdjNode = FindNodePointer(AdjNode);

                if (pAdjNode != pFromNode)
                {
                    if (pAdjNode->SpecialFunction < SPECIAL_PARKING_PARALLEL ||
                        pAdjNode->SpecialFunction > SPECIAL_DELIVERIES_UNLOAD)
                    {
                        if (pNextNode)
                            return false;

                        pNextNode = pAdjNode;
                    }
                }
            }
        }

        if (!pNextNode)
            return true;

        pFromNode = pToNode;
        pToNode = pNextNode;
    }
}

void CPathFind::SwitchRoadsOffInArea(float MinX, float MaxX, float MinY, float MaxY, float MinZ, float MaxZ,
                                     bool SwitchRoadsOff, bool bCars, bool bBackToOriginal)
{
    Int32 Region, C, C2;

    for (Region = 0; Region < 64; Region++)
    {
        SwitchRoadsOffInAreaForOneRegion(MinX, MaxX, MinY, MaxY, MinZ, MaxZ, SwitchRoadsOff, bCars, Region,
                                         bBackToOriginal);
    }

    for (C = 0; C < NumNodeSwitches; C++)
    {
        if (NodeSwitches[C].MinX >= MinX && NodeSwitches[C].MinY >= MinY && NodeSwitches[C].MinZ >= MinZ &&
            NodeSwitches[C].MaxX <= MaxX && NodeSwitches[C].MaxY <= MaxY && NodeSwitches[C].MaxZ <= MaxZ)
        {
            for (C2 = C; C2 < NumNodeSwitches - 1; C2++)
            {
                NodeSwitches[C2] = NodeSwitches[C2 + 1];
            }
            NumNodeSwitches--;
            C--;
        }
    }

    if (NumNodeSwitches < 64 && !bBackToOriginal)
    {
        NodeSwitches[NumNodeSwitches].MinX = MinX;
        NodeSwitches[NumNodeSwitches].MaxX = MaxX;
        NodeSwitches[NumNodeSwitches].MinY = MinY;
        NodeSwitches[NumNodeSwitches].MaxY = MaxY;
        NodeSwitches[NumNodeSwitches].MinZ = MinZ;
        NodeSwitches[NumNodeSwitches].MaxZ = MaxZ;
        NodeSwitches[NumNodeSwitches].bOff = SwitchRoadsOff;
        NodeSwitches[NumNodeSwitches].bCars = bCars;
        NumNodeSwitches++;
    }
}

void CPathFind::TidyUpNodeSwitchesAfterMission()
{
    NumNodeSwitches = MIN(NumNodeSwitches, 54);
}

void CPathFind::SwitchPedRoadsOffInArea(float MinX, float MaxX, float MinY, float MaxY, float MinZ, float MaxZ,
                                        bool SwitchRoadsOff, bool bBackToOriginal)
{
    SwitchRoadsOffInArea(MinX, MaxX, MinY, MaxY, MinZ, MaxZ, SwitchRoadsOff, false, bBackToOriginal);
}

void CPathFind::SwitchRoadsOffInAreaForOneRegion(float MinX, float MaxX, float MinY, float MaxY, float MinZ, float MaxZ,
                                                 bool SwitchRoadsOff, bool bCars, Int32 Region, bool bBackToOriginal)
{
    CPathNode *pNextNode1, *pNextNode2;

    if (pNodes[Region])
    {
        Int32 FirstNode, LastNode;
        if (bCars)
        {
            FirstNode = 0;
            LastNode = NumNodesCarNodes[Region];
        }
        else
        {
            FirstNode = NumNodesCarNodes[Region];
            LastNode = NumNodes[Region];
        }

        for (Int32 Node = FirstNode; Node < LastNode; Node++)
        {
            CPathNode *pNode = &pNodes[Region][Node];
            CVector Coors = pNode->GetCoors();

            if (Coors.x < MinX || Coors.x > MaxX)
                continue;
            if (Coors.y < MinY || Coors.y > MaxY)
                continue;
            if (Coors.z < MinZ || Coors.z > MaxZ)
                continue;
            if (!ThisNodeHasToBeSwitchedOff(pNode))
                continue;

            if (bBackToOriginal)
            {
                if (pNode->SwitchedOff == pNode->SwitchedOffOriginal)
                    continue;
            }
            else
            {
                if (pNode->SwitchedOff == SwitchRoadsOff)
                    continue;
            }

            SwitchOffNodeAndNeighbours(pNode, &pNextNode1, &pNextNode2, SwitchRoadsOff, bBackToOriginal);

            while (pNextNode1)
            {
                SwitchOffNodeAndNeighbours(pNextNode1, &pNextNode1, NULL, SwitchRoadsOff, bBackToOriginal);
            }

            while (pNextNode2)
            {
                SwitchOffNodeAndNeighbours(pNextNode2, &pNextNode2, NULL, SwitchRoadsOff, bBackToOriginal);
            }
        }
    }
}

void CPathFind::SwitchRoadsInAngledArea(float X1, float Y1, float Z1, float X2, float Y2, float Z2,
                                        float DistanceFrom1To4, Bool8 bCarNodes, Bool8 bOnOrOff)
{
}

void CPathFind::SwitchOffNodeAndNeighbours(CPathNode *pNode, CPathNode **ppNextNode1, CPathNode **ppNextNode2,
                                           bool bWhatToSwitchTo, bool bBackToOriginal)
{
    if (bBackToOriginal)
    {
        bWhatToSwitchTo = pNode->SwitchedOffOriginal;
    }

    pNode->SwitchedOff = bWhatToSwitchTo;

    *ppNextNode1 = NULL;
    if (ppNextNode2)
        *ppNextNode2 = NULL;

    if (CountNeighboursToBeSwitchedOff(pNode) <= 2)
    {
        for (Int32 C = 0; C < pNode->NumberAdjNodes; C++)
        {
            CNodeAddress AdjNode = pAdjacentNodes[pNode->Address.GetRegion()][pNode->IndexAdjacentNodes + C];
            if (IsRegionLoaded(AdjNode))
            {
                CPathNode *pAdjNode = FindNodePointer(AdjNode);

                if (ThisNodeHasToBeSwitchedOff(pAdjNode))
                {
                    bool bDoIt;
                    if (bBackToOriginal)
                    {
                        bDoIt = pAdjNode->SwitchedOff != pAdjNode->SwitchedOffOriginal;
                    }
                    else
                    {
                        bDoIt = pAdjNode->SwitchedOff != bWhatToSwitchTo;
                    }

                    if (bDoIt && CountNeighboursToBeSwitchedOff(pAdjNode) <= 2)
                    {
                        if (*ppNextNode1 == NULL)
                            *ppNextNode1 = pAdjNode;
                        else
                            *ppNextNode2 = pAdjNode;
                    }
                }
            }
        }
    }
}

Int32 CPathFind::CountNeighboursToBeSwitchedOff(CPathNode *pNode)
{
    Int32 Count = 0;

    for (Int32 C = 0; C < pNode->NumberAdjNodes; C++)
    {
        CNodeAddress AdjNode = pAdjacentNodes[pNode->Address.GetRegion()][pNode->IndexAdjacentNodes + C];

        if (IsRegionLoaded(AdjNode))
        {
            if (ThisNodeHasToBeSwitchedOff(FindNodePointer(AdjNode)))
            {
                Count++;
            }
        }
    }

    return Count;
}

bool CPathFind::ThisNodeHasToBeSwitchedOff(CPathNode *pNode)
{
    if (pNode->SpecialFunction == SPECIAL_PARKING_PARALLEL || pNode->SpecialFunction == SPECIAL_PARKING_PERPENDICULAR)
        return false;
    return true;
}

void CPathFind::MarkRoadNodeAsDontWander(float NodeX, float NodeY, float NodeZ)
{
    CNodeAddress Node =
        FindNodeClosestToCoors(CVector(NodeX, NodeY, NodeZ), 0, 999999.9f, false, false, false, false, false);

    if (!Node.IsEmpty())
    {
        FindNodePointer(Node)->DontWanderHere = true;
    }
}

void CPathFind::UnMarkAllRoadNodesAsDontWander()
{
    for (Int32 Region = 0; Region < 64; Region++)
    {
        if (pNodes[Region])
        {
            for (Int32 Node = 0; Node < NumNodesCarNodes[Region]; Node++)
            {
                pNodes[Region][Node].DontWanderHere = false;
            }
        }
    }
}

void CPathFind::MarkRoadsBetweenLevelsInArea(float MinX, float MaxX, float MinY, float MaxY, float MinZ, float MaxZ)
{
}

void CPathFind::PedMarkRoadsBetweenLevelsInArea(float MinX, float MaxX, float MinY, float MaxY, float MinZ, float MaxZ)
{
}

void CPathFind::MarkRoadsBetweenLevelsNodeAndNeighbours(Int32 Node)
{
}

bool CPathFind::TestForPedTrafficLight(CNodeAddress Node1, CNodeAddress Node2)
{
    if (IsRegionLoaded(Node1) && IsRegionLoaded(Node2))
    {
        for (Int16 C = 0; C < FindNodePointer(Node1)->NumberAdjNodes; C++)
        {
            if (pAdjacentNodes[Node1.GetRegion()][FindNodePointer(Node1)->IndexAdjacentNodes + C] == Node2)
            {
                return (pAdjacentNodesFlags[Node1.GetRegion()][FindNodePointer(Node1)->IndexAdjacentNodes + C] >> 1) &
                       1;
            }
        }
    }
    return false;
}

bool CPathFind::TestCrossesRoad(CNodeAddress Node1, CNodeAddress Node2)
{
    if (IsRegionLoaded(Node1) && IsRegionLoaded(Node2))
    {
        for (Int16 C = 0; C < FindNodePointer(Node1)->NumberAdjNodes; C++)
        {
            if (pAdjacentNodes[Node1.GetRegion()][FindNodePointer(Node1)->IndexAdjacentNodes + C] == Node2)
            {
                return pAdjacentNodesFlags[Node1.GetRegion()][FindNodePointer(Node1)->IndexAdjacentNodes + C] & 1;
            }
        }
    }
    return false;
}

Int32 CPathFind::FindRegionForCoors(float X, float Y)
{
    Int32 RegionX = (X + 3000.0f) / 750.0f;
    RegionX = MAX(RegionX, 0);
    RegionX = MIN(RegionX, 7);
    Int32 RegionY = (Y + 3000.0f) / 750.0f;
    RegionY = MAX(RegionY, 0);
    RegionY = MIN(RegionY, 7);

    return RegionX + RegionY * 8;
}

Int32 CPathFind::FindXRegionForCoors(float X)
{
    Int32 RegionX = (X + 3000.0f) / 750.0f;
    RegionX = MAX(RegionX, 0);
    RegionX = MIN(RegionX, 7);
    return RegionX;
}

Int32 CPathFind::FindYRegionForCoors(float Y)
{
    Int32 RegionY = (Y + 3000.0f) / 750.0f;
    RegionY = MAX(RegionY, 0);
    RegionY = MIN(RegionY, 7);
    return RegionY;
}

float CPathFind::FindXCoorsForRegion(Int32 Region)
{
    return Region * 750.0f - 3000.0f;
}

float CPathFind::FindYCoorsForRegion(Int32 Region)
{
    return Region * 750.0f - 3000.0f;
}

void CPathFind::FindStartPointOfRegion(Int32 RegionX, Int32 RegionY, float &ResultX, float &ResultY)
{
    ResultX = RegionX * 750.0f - 3000.0f;
    ResultY = RegionY * 750.0f - 3000.0f;
}

void CPathFind::SetLinksBridgeLights(float MinX, float MaxX, float MinY, float MaxY, bool Value)
{
    for (Int32 Region = 0; Region < 64; Region++)
    {
        if (pNodes[Region])
        {
            for (Int32 C = 0; C < NumCarPathLinks[Region]; C++)
            {
                float X = pLinks[Region][C].GetCoorsX();
                if (X > MinX && X < MaxX)
                {
                    float Y = pLinks[Region][C].GetCoorsY();
                    if (Y > MinY && Y < MaxY)
                    {
                        pLinks[Region][C].BridgeLights = Value;
                    }
                }
            }
        }
    }
}

CVector CPathFind::FindNodeCoorsForScript(CNodeAddress Node, bool *pSuccess)
{
    if (Node.IsEmpty() || !IsRegionLoaded(Node))
    {
        if (pSuccess)
        {
            *pSuccess = false;
        }
        return CVector(0.0f, 0.0f, 0.0f);
    }

    if (pSuccess)
    {
        *pSuccess = true;
    }

    CPathNode *pNode = FindNodePointer(Node);

    if (pNode->Width == 0)
    {
        return pNode->GetCoors();
    }

    if (pNode->NumberAdjNodes == 0)
    {
        return pNode->GetCoors();
    }

    CNodeAddress AdjNode = pAdjacentNodes[Node.GetRegion()][ThePaths.FindNodePointer(Node)->IndexAdjacentNodes];
    if (!IsRegionLoaded(AdjNode))
    {
        return pNode->GetCoors();
    }

    CPathNode *pAdjNode = FindNodePointer(AdjNode);
    CVector2D Dir(pAdjNode->GetCoors().x - pNode->GetCoors().x, pAdjNode->GetCoors().y - pNode->GetCoors().y);
    Dir.Normalise();

    if (Dir.x < 0.0f)
    {
        Dir.x = -Dir.x;
        Dir.y = -Dir.y;
    }

    return pNode->GetCoors() + CVector(-Dir.y, Dir.x, 0.0f) * (pNode->Width / 16.0f + 2.7f);
}

CVector CPathFind::FindNodeCoorsForScript(CNodeAddress CurrentNode, CNodeAddress NewNode, float *pOrientation,
                                          bool *pSuccess)
{
    if (CurrentNode.IsEmpty() || NewNode.IsEmpty() || !IsRegionLoaded(CurrentNode) || !IsRegionLoaded(NewNode))
    {
        if (pSuccess)
        {
            *pSuccess = false;
        }
        return CVector(0.0f, 0.0f, 0.0f);
    }

    if (pSuccess)
    {
        *pSuccess = true;
    }

    CPathNode *pCurrentNode = FindNodePointer(CurrentNode);
    CPathNode *pNewNode = FindNodePointer(NewNode);

    *pOrientation = CMaths::ATan2(-(pNewNode->GetCoors().x - pCurrentNode->GetCoors().x),
                                  pNewNode->GetCoors().y - pCurrentNode->GetCoors().y) *
                    180.0f / PI;

    if (pCurrentNode->Width == 0)
    {
        return pCurrentNode->GetCoors();
    }

    {
        CVector Dir;
        Dir.x = pNewNode->GetCoors().x - pCurrentNode->GetCoors().x;
        Dir.y = pNewNode->GetCoors().y - pCurrentNode->GetCoors().y;
        Dir.Normalise();
        return pCurrentNode->GetCoors() + CVector(Dir.y, -Dir.x, 0.0f) * (pCurrentNode->Width / 16.0f + 2.7f);
    }
}

void CPathFind::Shutdown()
{
    for (Int32 RegionX = 0; RegionX < 8; RegionX++)
    {
        for (Int32 RegionY = 0; RegionY < 8; RegionY++)
        {
            Int32 RegionIndex = RegionX + RegionY * 8;
            if (pNodes[RegionIndex])
            {
                CStreaming::RemovePathRegion(RegionIndex);
            }
        }
    }
}

CVector CPathFind::TakeWidthIntoAccountForWandering(CNodeAddress Node, UInt16 RandomSeed)
{
    if (!Node.IsEmpty() && IsRegionLoaded(Node))
    {
        CPathNode *pNode = FindNodePointer(Node);
        return CVector(pNode->GetCoors().x + ((RandomSeed & 15) - 7) * pNode->Width * 0.00775f,
                       pNode->GetCoors().y + (((RandomSeed >> 4) & 15) - 7) * pNode->Width * 0.00775f,
                       pNode->GetCoors().z);
    }
    return CVector(0.0f, 0.0f, 0.0f);
}

void CPathFind::TakeWidthIntoAccountForCoors(CNodeAddress Node1, CNodeAddress Node2, UInt16 RandomSeed, float *pX,
                                             float *pY)
{
    if (!Node1.IsEmpty() && !Node2.IsEmpty())
    {
        if (IsRegionLoaded(Node1) && IsRegionLoaded(Node2))
        {
            CPathNode *pNode1 = FindNodePointer(Node1);
            CPathNode *pNode2 = FindNodePointer(Node2);
            *pX += ((RandomSeed & 15) - 7) * MIN(pNode1->Width, pNode2->Width) * 0.00775f;
            *pY += (((RandomSeed >> 4) & 15) - 7) * MIN(pNode1->Width, pNode2->Width) * 0.00775f;
        }
    }
}

float CCarPathLink::OneWayLaneOffset()
{
    if (LanesTo == 0)
        return 0.5f - LanesFro * 0.5f;
    if (LanesFro == 0)
        return 0.5f - LanesTo * 0.5f;
    return Width / 86.4f + 0.5f;
}

UInt8 ToBeStreamed[8][8];
UInt8 ToBeStreamedForScript[8][8];

void CPathFind::MarkRegionsForCoors(CVector Coors, float Range)
{
    Int32 MinRegionX = FindXRegionForCoors(Coors.x - Range);
    Int32 MaxRegionX = FindXRegionForCoors(Coors.x + Range);
    Int32 MinRegionY = FindXRegionForCoors(Coors.y - Range);
    Int32 MaxRegionY = FindYRegionForCoors(Coors.y + Range);

    for (Int32 RegionX = MinRegionX; RegionX <= MaxRegionX; RegionX++)
    {
        for (Int32 RegionY = MinRegionY; RegionY <= MaxRegionY; RegionY++)
        {
            ToBeStreamed[RegionX][RegionY] = true;
        }
    }
}

static bool gNeedExtraPaths;
static CVector gPathPosn;

void CPathFind::SetPathsNeededAtPosition(const CVector &posn)
{
    gPathPosn = posn;
    gNeedExtraPaths = true;
}

void CPathFind::UpdateStreaming(bool bForceLoad)
{
    if (!bForceLoad && !gNeedExtraPaths)
    {
        if ((CTimer::GetTimeInMilliseconds() & ~511) == (CTimer::GetPreviousTimeInMilliseconds() & ~511))
            return;
    }

    memset(ToBeStreamed, 0, sizeof(ToBeStreamed));
    memset(ToBeStreamedForScript, 0, sizeof(ToBeStreamedForScript));

    if (FindPlayerPed(-1))
    {
        MarkRegionsForCoors(FindPlayerCoors(-1), 350.0f);
    }

    if (gNeedExtraPaths)
    {
        MarkRegionsForCoors(gPathPosn, 300.0f);
        gNeedExtraPaths = false;
    }

    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    Int32 i = VehiclePool.GetSize();
    while (i--)
    {
        CVehicle *pVehicle = VehiclePool.GetSlot(i);
        if (pVehicle)
        {
            if (pVehicle->GetVehicleType() != VEHICLE_TYPE_HELI && pVehicle->GetVehicleType() != VEHICLE_TYPE_PLANE &&
                pVehicle->GetVehicleType() != VEHICLE_TYPE_BOAT && pVehicle->GetVehicleType() != VEHICLE_TYPE_TRAIN &&
                pVehicle->GetVehicleType() != VEHICLE_TYPE_FAKE_PLANE)
            {
                if (pVehicle->GetVehicleCreatedBy() == 2)
                {
                    MarkRegionsForCoors(pVehicle->GetPosition(), 300.0f);
                }
            }
        }
    }

    if (bActiveRequestForRegions)
    {
        Int32 MinRegionX = FindXRegionForCoors(RequestMinX);
        Int32 MaxRegionX = FindXRegionForCoors(RequestMaxX);
        Int32 MinRegionY = FindYRegionForCoors(RequestMinY);
        Int32 MaxRegionY = FindYRegionForCoors(RequestMaxY);

        for (Int32 RegionX = MinRegionX; RegionX <= MaxRegionX; RegionX++)
        {
            for (Int32 RegionY = MinRegionY; RegionY <= MaxRegionY; RegionY++)
            {
                ToBeStreamed[RegionX][RegionY] = true;
                ToBeStreamedForScript[RegionX][RegionY] = true;
            }
        }
    }

    for (Int32 RegionX = 0; RegionX < 8; RegionX++)
    {
        for (Int32 RegionY = 0; RegionY < 8; RegionY++)
        {
            Int32 Region = RegionX + RegionY * 8;
            if (ToBeStreamed[RegionX][RegionY])
            {
                if (!pNodes[Region])
                {
                    if (ToBeStreamedForScript[RegionX][RegionY])
                        CStreaming::RequestPathRegion(Region, STREAMING_MISSION_REQUIRED);
                    else
                        CStreaming::RequestPathRegion(Region, STREAMING_KEEP_IN_MEMORY);
                }
            }
            else
            {
                if (pNodes[Region])
                {
                    CStreaming::RemovePathRegion(Region);
                }
            }
        }
    }
}

void CPathFind::MakeRequestForNodesToBeLoaded(float MinX, float MaxX, float MinY, float MaxY)
{
    bActiveRequestForRegions = true;
    RequestMinX = MinX;
    RequestMaxX = MaxX;
    RequestMinY = MinY;
    RequestMaxY = MaxY;

    UpdateStreaming(true);
}

void CPathFind::ReleaseRequestedNodes()
{
    bActiveRequestForRegions = false;
}

bool CPathFind::HaveRequestedNodesBeenLoaded()
{
    return AreNodesLoadedForArea(RequestMinX, RequestMaxX, RequestMinY, RequestMaxY);
}

bool CPathFind::AreNodesLoadedForArea(float MinX, float MaxX, float MinY, float MaxY)
{
    Int32 BlockXMin = FindXRegionForCoors(MinX);
    Int32 BlockYMin = FindYRegionForCoors(MinY);
    Int32 BlockXMax = FindXRegionForCoors(MaxX);
    Int32 BlockYMax = FindYRegionForCoors(MaxY);

    for (Int32 LoopX = BlockXMin; LoopX <= BlockXMax; LoopX++)
    {
        for (Int32 LoopY = BlockYMin; LoopY <= BlockYMax; LoopY++)
        {
            if (!pNodes[LoopX + LoopY * 8])
                return false;
        }
    }
    return true;
}

void CPathFind::LoadSceneForPathNodes(CVector Posn)
{
    memset(ToBeStreamed, 0, sizeof(ToBeStreamed));

    MarkRegionsForCoors(Posn, 350.0f);

    for (Int32 RegionX = 0; RegionX < 8; RegionX++)
    {
        for (Int32 RegionY = 0; RegionY < 8; RegionY++)
        {
            if (ToBeStreamed[RegionX][RegionY])
            {
                CStreaming::RequestPathRegion(RegionX + RegionY * 8, 0);
            }
        }
    }
}

bool CPathFind::IsWaterNodeNearby(CVector Coors, float Range)
{
    for (Int32 Region = 0; Region < 64; Region++)
    {
        if (pNodes[Region])
        {
            for (Int32 Node = 0; Node < NumNodesCarNodes[Region]; Node++)
            {
                if (pNodes[Region][Node].WaterNode)
                {
                    if ((Coors - pNodes[Region][Node].GetCoors()).Magnitude2D() < Range)
                    {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool bInteriorBeingBuilt;
UInt32 InteriorIDBeingBuilt;
Int32 NewInteriorSlot;
Int32 NumNodesGiven;
float XCoorGiven[64];
float YCoorGiven[64];
float ZCoorGiven[64];
bool DontWanderGiven[64];
Int8 ConnectsToGiven[64][6];

Int32 NumLinksToExteriorNodes;
Int32 aInteriorNodeLinkedToExterior[8];
CNodeAddress aExteriorNodeLinkedTo[8];

void CPathFind::StartNewInterior(UInt32 ID)
{
    bInteriorBeingBuilt = true;
    InteriorIDBeingBuilt = ID;
    NumNodesGiven = 0;
    NumLinksToExteriorNodes = 0;

    Int32 C = 0;
    while (InteriorID[C] != 0xffffffff)
    {
        C++;
    }
    NewInteriorSlot = C;
}

CNodeAddress CPathFind::AddNodeToNewInterior(float X, float Y, float Z, bool bDontWander, Int8 ConnectsTo1,
                                             Int8 ConnectsTo2, Int8 ConnectsTo3, Int8 ConnectsTo4, Int8 ConnectsTo5,
                                             Int8 ConnectsTo6)
{
    XCoorGiven[NumNodesGiven] = X;
    YCoorGiven[NumNodesGiven] = Y;
    ZCoorGiven[NumNodesGiven] = Z;
    DontWanderGiven[NumNodesGiven] = bDontWander;
    ConnectsToGiven[NumNodesGiven][0] = ConnectsTo1;
    ConnectsToGiven[NumNodesGiven][1] = ConnectsTo2;
    ConnectsToGiven[NumNodesGiven][2] = ConnectsTo3;
    ConnectsToGiven[NumNodesGiven][3] = ConnectsTo4;
    ConnectsToGiven[NumNodesGiven][4] = ConnectsTo5;
    ConnectsToGiven[NumNodesGiven][5] = ConnectsTo6;

    CNodeAddress Result;
    Result.Set(NewInteriorSlot + 64, NumNodesGiven);

    NumNodesGiven++;
    return Result;
}

void CPathFind::AddInteriorLink(Int32 Node1, Int32 Node2)
{
    Int32 C;

    C = 0;
    while (C < 6 && ConnectsToGiven[Node1][C] >= 0)
    {
        C++;
    }
    ConnectsToGiven[Node1][C] = Node2;

    C = 0;
    while (C < 6 && ConnectsToGiven[Node2][C] >= 0)
    {
        C++;
    }
    ConnectsToGiven[Node2][C] = Node1;
}

void CPathFind::AddInteriorLinkToExternalNode(Int32 Node, CNodeAddress ExternalNode)
{
    aInteriorNodeLinkedToExterior[NumLinksToExteriorNodes] = Node;
    aExteriorNodeLinkedTo[NumLinksToExteriorNodes] = ExternalNode;

    NumLinksToExteriorNodes++;
}

void CPathFind::RemoveInteriorLinks(Int32 Node)
{
    for (Int32 C = 0; C < NumNodesGiven; C++)
    {
        for (Int32 C2 = 0; C2 < 6; C2++)
        {
            if (C == Node || ConnectsToGiven[C][C2] == Node)
            {
                ConnectsToGiven[C][C2] = -1;
            }
        }
    }
}

CNodeAddress CPathFind::FindNearestExteriorNodeToInteriorNode(Int32 Node)
{
    return ThePaths.FindNodeClosestToCoors(CVector(XCoorGiven[Node], YCoorGiven[Node], ZCoorGiven[Node]), 1, 3.0f,
                                           false, false, false, false, true);
}

void MakeSureLinkExists(Int8 Node, Int8 LinkedTo)
{
    Int32 C;

    for (C = 0; C < 6; C++)
    {
        if (ConnectsToGiven[LinkedTo][C] == Node)
            return;
    }

    for (C = 0; C < 6; C++)
    {
        if (ConnectsToGiven[LinkedTo][C] < 0)
        {
            ConnectsToGiven[LinkedTo][C] = Node;
            return;
        }
    }
}

void SetOneAdjacentNodeForThisNode(Int32 Region, Int8 Node, Int32 AdjRegion, Int32 AdjNode, Int32 FreeSlot,
                                   Int32 &CurrentAdjacentNode)
{
    ThePaths.pAdjacentNodes[FreeSlot + 64][CurrentAdjacentNode].Set(AdjRegion, AdjNode);
    ThePaths.pAdjacentNodesDist[FreeSlot + 64][CurrentAdjacentNode] = MAX(
        1, (UInt8)MIN(
               (ThePaths.pNodes[Region][Node].GetCoors() - ThePaths.pNodes[AdjRegion][AdjNode].GetCoors()).Magnitude(),
               255.0f));
    ThePaths.pAdjacentNodesFlags[FreeSlot + 64][CurrentAdjacentNode] = 0;
    ThePaths.pNodes[FreeSlot + 64][Node].NumberAdjNodes++;
    CurrentAdjacentNode++;
}

void CPathFind::AddDynamicLinkBetween2Nodes(CNodeAddress NodeAddress1, CNodeAddress NodeAddress2)
{
    AddDynamicLinkBetween2Nodes_For1Node(NodeAddress1, NodeAddress2);
    AddDynamicLinkBetween2Nodes_For1Node(NodeAddress2, NodeAddress1);
}

void CPathFind::AddDynamicLinkBetween2Nodes_For1Node(CNodeAddress Node, CNodeAddress LinkedToNode)
{
    CPathNode *pNode = &pNodes[Node.GetRegion()][Node.GetIndex()];
    Int32 Region = Node.GetRegion();
    Int32 FromIndex, ToIndex;

    FromIndex = pNode->IndexAdjacentNodes;
    if (FromIndex < NumAdjNodesOnList[Region])
    {
        Int32 FreeBlock = NumAdjNodesOnList[Region];

        while (!pAdjacentNodes[Region][FreeBlock].IsEmpty())
        {
            FreeBlock += 12;
        }

        for (Int32 C = 0; C < pNode->NumberAdjNodes; C++)
        {
            pAdjacentNodes[Region][FreeBlock + C] = pAdjacentNodes[Region][FromIndex + C];
            pAdjacentNodesDist[Region][FreeBlock + C] = pAdjacentNodesDist[Region][FromIndex + C];
            pAdjacentNodesFlags[Region][FreeBlock + C] = pAdjacentNodesFlags[Region][FromIndex + C];
        }

        ToIndex = FreeBlock;

        if (Region < 64)
        {
            for (Int32 k = 0; k < 16; k++)
            {
                if (OldAdjNodeIndex[Region][k] < 0)
                {
                    OldAdjNodeIndex[Region][k] = pNode->IndexAdjacentNodes;
                    NewAdjNodeIndex[Region][k] = ToIndex;
                    break;
                }
            }
        }
        FromIndex = ToIndex;
    }

    pAdjacentNodes[Region][FromIndex + pNode->NumberAdjNodes] = LinkedToNode;
    pAdjacentNodesDist[Region][FromIndex + pNode->NumberAdjNodes] = 5;
    pAdjacentNodesFlags[Region][FromIndex + pNode->NumberAdjNodes] = 0;

    pNode->NumberAdjNodes++;
    pNode->IndexAdjacentNodes = FromIndex;
}

CNodeAddress CPathFind::ReturnInteriorNodeIndex(UInt32 ID, Int32 Index)
{
    Int32 Slot;
    CNodeAddress Node;

    for (Slot = 0; Slot < 8; Slot++)
    {
        if (InteriorID[Slot] == ID)
        {
            Node.Set(64 + Slot, Index);
            return Node;
        }
    }

    return Node;
}

CLinkAddress CPathFind::FindLinkBetweenNodes(CNodeAddress Node1, CNodeAddress Node2)
{
    if (IsRegionLoaded(Node1))
    {
        if (IsRegionLoaded(Node2))
        {
            Int32 C = 0;
            while (
                ThePaths.pAdjacentNodes[Node1.GetRegion()][ThePaths.FindNodePointer(Node1)->IndexAdjacentNodes + C] !=
                Node2)
            {
                C++;
            }

            return ThePaths.pAdjacentLinks[Node1.GetRegion()][ThePaths.FindNodePointer(Node1)->IndexAdjacentNodes + C];
        }
    }

    CLinkAddress Empty;
    return Empty;
}

CVector CPathFind::FindParkingNodeInArea(float MinX, float MaxX, float MinY, float MaxY, float MinZ, float MaxZ)
{
    Int32 Index, Region;
    Int32 StartNode, Node, EndNode;
    static Int32 LookingForIndex = 0;
    CVector Found0, FoundIndex;
    bool bFound0, bFoundIndex;

    Index = 0;
    bFound0 = false;
    bFoundIndex = false;

    for (Region = 0; Region < 64; Region++)
    {
        if (pNodes[Region])
        {
            StartNode = 0;
            EndNode = NumNodesCarNodes[Region];

            for (Node = StartNode; Node < EndNode; Node++)
            {
                CPathNode *pNode = &pNodes[Region][Node];

                if (pNode->GetCoors().x > MinX && pNode->GetCoors().x < MaxX && pNode->GetCoors().y > MinY &&
                    pNode->GetCoors().y < MaxY && pNode->GetCoors().z > MinZ && pNode->GetCoors().z < MaxZ &&
                    pNode->SpecialFunction == SPECIAL_PARKING_PERPENDICULAR)
                {
                    if (Index == 0)
                    {
                        Found0 = pNode->GetCoors();
                        bFound0 = true;
                    }
                    if (Index == LookingForIndex)
                    {
                        FoundIndex = pNode->GetCoors();
                        bFoundIndex = true;
                    }
                    Index++;
                }
            }
        }
    }

    LookingForIndex++;
    if (LookingForIndex >= Index)
        LookingForIndex = 0;

    if (bFound0)
    {
        if (bFoundIndex)
            return FoundIndex;
        return Found0;
    }

    return CVector(0.0f, 0.0f, 0.0f);
}
