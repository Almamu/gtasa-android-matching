#include "autopilot.h"
#include "curves.h"
#include "pathfind.h"
#include "../Core/Timer.h"
#include "../Maths/Maths.h"

#define LANEWIDTH 5.4f

void CAutoPilot::ModifySpeed(float NewSpeed)
{
    float Interp;
    float OldDirX, OldDirY, NewDirX, NewDirY;

    NewSpeed = CMaths::Max(NewSpeed, 0.01f);

    Interp = (float)(CTimer::GetTimeInMilliseconds() - TimeToLeaveLink) / (float)TimeToGetToNextLink;

    ActualSpeed = NewSpeed;

    if (!ThePaths.IsRegionLoaded(OldLink))
        return;
    if (!ThePaths.IsRegionLoaded(NewLink))
        return;

    CCarPathLink *pOldLink = ThePaths.FindLinkPointer(OldLink);
    CCarPathLink *pNewLink = ThePaths.FindLinkPointer(NewLink);

    OldDirX = pOldLink->DirXb * 0.01f * InvertDirOldLink;
    OldDirY = pOldLink->DirYb * 0.01f * InvertDirOldLink;
    NewDirX = pNewLink->DirXb * 0.01f * InvertDirNewLink;
    NewDirY = pNewLink->DirYb * 0.01f * InvertDirNewLink;

    float OldLaneOffset = (OldLane + pOldLink->OneWayLaneOffset()) * LANEWIDTH;
    float NewLaneOffset = (NewLane + ThePaths.FindLinkPointer(NewLink)->OneWayLaneOffset()) * LANEWIDTH;

    TimeToGetToNextLink = 1000.0f / ActualSpeed *
                          CCurves::CalcSpeedScaleFactor(
                              CVector(pOldLink->GetCoorsX() + OldLaneOffset * OldDirY,
                                      pOldLink->GetCoorsY() - OldLaneOffset * OldDirX, 0.0f),
                              CVector(pNewLink->GetCoorsX() + NewLaneOffset * NewDirY,
                                      pNewLink->GetCoorsY() - NewLaneOffset * NewDirX, 0.0f),
                              pOldLink->DirXb * 0.01f * InvertDirOldLink, pOldLink->DirYb * 0.01f * InvertDirOldLink,
                              pNewLink->DirXb * 0.01f * InvertDirNewLink, pNewLink->DirYb * 0.01f * InvertDirNewLink);

    TimeToLeaveLink = CTimer::GetTimeInMilliseconds() - Interp * TimeToGetToNextLink;
}

void CAutoPilot::RemoveOnePathNode()
{
    Int16 C;

    NumPathNodes--;
    for (C = 0; C < NumPathNodes; C++)
        aPathNodeList[C] = aPathNodeList[C + 1];
}
