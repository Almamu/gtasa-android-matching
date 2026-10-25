// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "Vehicle.h"
#include "door.h"

class CPed;
class CVector;

class CTrain : public CVehicle
{
public:
    UInt16 CurrentNode;
    float LinearSpeed;
    float PositionOnTrack;
    float OffsetFromLeader;
    float Gas;
    float Brake;
    struct CTrainFlags
    {
        UInt8 bDoorsReady : 1;
        UInt8 bAtStation : 1;
        UInt8 bPassengersCanBoard : 1;
        UInt8 bEngine : 1;
        UInt8 bCaboose : 1;
        UInt8 bMissionTrain : 1;
        UInt8 bDirection : 1;
        UInt8 bStopForStations : 1;
        UInt8 bDerailed : 1;
        UInt8 bIsForcedToSlowDown : 1;
        UInt8 bHasPassengerCarriages : 1;
    };
    CTrain::CTrainFlags m_nTrainFlags;
    UInt32 m_StopAtStationTimer;
    UInt8 TrainType;
    uint32 m_nDoorTimer;
    Int16 DoorState;
    uint8 m_PassengersMode;
    uint8 m_NumPassengersOnTrain : 4;
    uint8 m_NumPassengersToBoard : 4;
    CPed *m_pRandomPedForTrain;
    CTrain *pLinkedToForward;
    CTrain *pLinkedToBackward;
    CDoor Door[6];
    RwFrame *m_aTrainNodes[17];

    CTrain(int, UInt8);
    void FindPositionOnTrackFromCoors();
    static CTrain *FindNearestTrain(CVector Coors, bool bOnlyEngine);
    static bool IsNextStationAllowed(CTrain *pTrain);
    static void SkipToNextAllowedStation(CTrain *pTrain);
};

void MarkSurroundingEntitiesForCollisionWithTrain(CVector CenterPoint, float Size, CEntity *pException,
                                                  bool bOnlyVehicles);
