// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"

class CEntity;
class CPtrList;
class CVector;

class CPedPathNode
{
public:
    UInt8 BlockedState;
    Int8 X;
    Int8 Y;
    Int16 DistanceToTarget;
    CPedPathNode *pNext;
    CPedPathNode *pPrevious;
};

class CPedPath
{
public:
    static UInt8 CalcPedRoute(UInt8 Flag, CVector StartCoors, CVector TargetCoors, CVector *pCoorsList,
                              Int16 *pNumNodesGiven, Int16 NumNodesRequested);
    static void PossiblyAddThisNode(CPedPathNode *pNode, Int16 Distance, CPedPathNode *pDistList);
    static void RemoveNodeFromList(CPedPathNode *pNode);
    static void AddNodeToList(CPedPathNode *pNode, Int16 Dist, CPedPathNode *pDistList);
    static void AddBlockade(CEntity *pEntity, CPedPathNode (*aNodes)[40], CVector *pTopLeftPoint);
    static void AddBlockadeSectorList(CPtrList &list, CPedPathNode (*aNodes)[40], CVector *pTopLeftPoint);
    static void AddBuildingBlockade(CEntity *pEntity, CPedPathNode (*aNodes)[40], CVector *pTopLeftPoint);
    static void AddBuildingBlockadeSectorList(CPtrList &list, CPedPathNode (*aNodes)[40], CVector *pTopLeftPoint);
};
