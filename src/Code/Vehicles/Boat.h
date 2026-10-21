// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../Maths/Vector2D.h"
#include "Vehicle.h"
#include "door.h"
#include "handlingMgr.h"
#include "../../RWMBR/SDK/src/baframe.h"
class CBoat;
class CEntity;
class CPed;
class CVector;
class CVector2D;
class FxSystem_c;

class CBoat : public CVehicle
{
public:
    float m_fScan;
    float m_fEngineSpeed;
    float m_fPropellerAngle;
    struct CBoatFlags
    {
        UInt8 bBoatInWater : 1;
        UInt8 bBoatEngineInWater : 1;
        UInt8 bLockedToXY : 1;
    };
    CBoat::CBoatFlags m_nBoatFlags;
    uint8 nCurrentLOD;
    RwFrame *m_aBoatNodes[12];
    CDoor BoatDoor;
    tBoatHandlingData *pBoatHandling;
    float fLockedHeading;
    UInt32 m_nNextTalkTimer;
    UInt32 TimeOfLastParticle;
    float m_BlowUpTimer;
    CEntity *pEntityThatSetUsOnFire;
    CVector m_vecOldMoveSpeed;
    CVector m_vecOldTurnSpeed;
    FxSystem_c *m_fxSysProp[2];
    CVector m_fxBuoyancyForce;
    uint8 nCurrentField;
    uint8 nPadNum;
    float fPrevVolume;
    uint16 m_nNumWakeCoords;
    CVector2D m_vecWakeCoords[32];
    float m_fWakePtCounters[32];
    uint8 m_fWakeBoatSpeed[32];
    static CBoat *apFrameWakeGeneratingBoats[4];
    static float MAX_WAKE_LENGTH;
    static float MIN_WAKE_INTERVAL;
    static float WAKE_LIFETIME;
    CBoat(int, UInt8);
};
