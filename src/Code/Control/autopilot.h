#pragma once

#include "pathfind.h"
#include "../Core/General.h"
#include "../Core/Timer.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CEntity;

class CAutoPilot
{
public:
    CNodeAddress OldNode;
    CNodeAddress NewNode;
    CNodeAddress VeryOldNode;
    Int32 TimeToLeaveLink;
    Int32 TimeToGetToNextLink;
    CLinkAddress OldLink;
    CLinkAddress NewLink;
    CLinkAddress VeryOldLink;
    UInt32 LastTimeNotStuck;
    UInt32 LastTimeMoving;
    Int8 InvertDirVeryOldLink;
    Int8 InvertDirOldLink;
    Int8 InvertDirNewLink;
    Int8 OldLane;
    Int8 NewLane;
    Int8 DrivingMode;
    Int8 Mission;
    Int8 TempAction;
    UInt32 TempActionFinish;
    UInt32 LastTimeWeStartedTempActReverse;
    UInt8 WhatToTryForReverse;
    UInt8 NumTimesWantingToChangeNodes;
    float ActualSpeed;
    float MaxSpeedBuffer;
    UInt8 CruiseSpeed;
    Int8 SpeedFromNodes;
    float SpeedMultiplier;
    UInt8 HooverDistFromTarget;
    Int8 SpeedCheat;
    Int8 AimAheadOfTarget;
    UInt8 SlowingDownForCar : 1;
    UInt8 SlowingDownForPed : 1;
    UInt8 AvoidLevelTransitions : 1;
    UInt8 bAlwaysInFastLane : 1;
    UInt8 bAlwaysInSlowLane : 1;
    UInt8 bWarnTargetEntity : 1;
    UInt8 bDontGoAgainstTraffic : 1;
    UInt8 bLeaveAfterAWhile : 1;
    UInt8 bWaitForValidNodes : 1;
    UInt8 bCarHasToReverseFirst : 1;
    UInt8 AISwitchToStraightLineDistance;
    UInt8 FollowCarDistance;
    UInt8 TargetReachedDist;
    Int8 LaneChangeCounter;
    Int8 FramesFloating;
    Int16 ConstrainAreaMinX;
    Int16 ConstrainAreaMaxX;
    Int16 ConstrainAreaMinY;
    Int16 ConstrainAreaMaxY;
    CVector TargetCoors;
    CNodeAddress aPathNodeList[8];
    Int16 NumPathNodes;
    CEntity *pTargetEntity;
    CEntity *pObstructingEntity;
    Int8 RecordingNumber;
    Int8 Diversion;
    CAutoPilot()
    {
        TimeToLeaveLink = 0;
        TimeToGetToNextLink = 1000;
        InvertDirOldLink = 1;
        InvertDirNewLink = 1;
        OldLane = 0;
        NewLane = 0;
        DrivingMode = 0;
        Mission = 0;
        TempAction = 0;
        CruiseSpeed = 10;
        ActualSpeed = CruiseSpeed;
        SlowingDownForCar = false;
        NumPathNodes = 0;
        pTargetEntity = NULL;
        LastTimeNotStuck = LastTimeMoving = CTimer::GetTimeInMilliseconds();
        SlowingDownForPed = false;
        bAlwaysInFastLane = false;
        bAlwaysInSlowLane = false;
        SpeedFromNodes = 0;
        SpeedMultiplier = 1.0f;
        RecordingNumber = -1;
        bWarnTargetEntity = false;
        AISwitchToStraightLineDistance = 20;
        LastTimeWeStartedTempActReverse = 0;
        WhatToTryForReverse = 0;
        NumTimesWantingToChangeNodes = 0;
        SpeedCheat = 0;
        AimAheadOfTarget = 0;
        FollowCarDistance = 10;
        TargetReachedDist = 10;
        Diversion = 0;
        bDontGoAgainstTraffic = false;
        bLeaveAfterAWhile = false;
        bWaitForValidNodes = false;
        bCarHasToReverseFirst = false;
        LaneChangeCounter = (CGeneral::GetRandomNumber() & 7) + 2;
        pObstructingEntity = NULL;
        MaxSpeedBuffer = 0.0f;
    }
    ~CAutoPilot() {}
    void ModifySpeed(float NewSpeed);
    void RemoveOnePathNode();
    void SetMission(Int8 NewMission)
    {
        // missions 57 and 58 can't be replaced (every inlined copy compares (uint8)(Mission - 57) with 2)
        if (Mission != 57 && Mission != 58)
            Mission = NewMission;
    }
};
