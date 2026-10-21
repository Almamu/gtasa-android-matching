// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "Automobile.h"

class FxSystem_c;

class CHeli : public CAutomobile
{
public:
    struct CHeliFlags
    {
        UInt8 bStopFlyingForAWhile : 1;
        UInt8 bUseSearchLightOnTarget : 1;
        UInt8 bWarnTarger : 1;
    };
    CHeli::CHeliFlags m_nHeliFlags;
    float m_fYawControl;
    float m_fPitchControl;
    float m_fRollControl;
    float m_fThrottleControl;
    float m_fEngineSpeed;
    float m_fMainRotorAngle;
    float m_fRearRotorAngle;
    float m_LowestFlightHeight;
    float m_DesiredHeight;
    float m_MinHeightAboveTerrain;
    float m_FlightDirection;
    bool m_bStopFlyingForAWhile;
    UInt8 m_nSwatOnBoard;
    UInt8 m_SwatRopeActive[4];
    float m_OldSearchLightX[6];
    float m_OldSearchLightY[6];
    UInt32 m_LastSearchLightSample;
    float m_SearchLightX;
    float m_SearchLightY;
    float m_SearchLightZ;
    float m_LightBrightness;
    UInt32 m_LastTimeSearchLightWasTooFarAwayToShoot;
    UInt32 m_nNextTalkTimer;
    FxSystem_c **m_GunflashFxPtrs;
    uint8 m_FiringRateMultiplier;
    bool8 m_bSearchLightOn;
    float m_crashAndBurnTurnSpeed;
    CHeli(int, UInt8);
    static bool TestSniperCollision(CVector *pStartCoors, CVector *pEndCoors);
};
