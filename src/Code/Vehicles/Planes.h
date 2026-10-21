// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "Automobile.h"
#include "DamageMgr.h"
#include "../Weapons/WeaponInfo.h"
class CColModel;
class CEntity;
class CPed;
class CVector;
class FxSystem_c;

class CPlane : public CAutomobile
{
public:
    float m_fYawControl;
    float m_fPitchControl;
    float m_fRollControl;
    float m_fThrottleControl;
    float m_fScriptThrottleControl;
    float m_fPreviousRoll;
    uint32 m_nStallCounter;
    float m_TakeOffDirection;
    float m_LowestFlightHeight;
    float m_DesiredHeight;
    float m_MinHeightAboveTerrain;
    float m_FlightDirection;
    float m_FlightDirectionAvoidingTerrain;
    float m_OldTilt;
    UInt32 m_OnGroundTimer;
    float m_fEngineSpeed;
    float m_fPropellerAngle;
    float m_fLGearAngle;
    uint32 m_nDamageControlWaveCounter;
    FxSystem_c **m_GunflashFxPtrs;
    uint8 m_FiringRateMultiplier;
    uint32 m_FireMissilePressedTime;
    CEntity *m_pLastMissileTarget;
    uint32 m_LastHSMissileLOSTime : 31;
    uint32 m_bLastHSMissileLOS : 1;
    FxSystem_c *m_fxSysNozzle[4];
    FxSystem_c *m_fxSysFire;
    int32 m_fireTime;
    bool8 m_fxActive;
    static Int32 GenPlane_Status;
    static Int32 GenPlane_ModelIndex;
    static UInt32 GenPlane_LastTimeGenerated;
    static bool GenPlane_Active;
    static float ANDROM_COL_ANGLE_MULT;
    static int16 HARRIER_NOZZLE_ROTATE_LIMIT;
    static int16 HARRIER_NOZZLE_SWITCH_LIMIT;
    static float PLANE_MIN_PROP_SPEED;
    static float PLANE_STD_PROP_SPEED;
    static float PLANE_MAX_PROP_SPEED;
    static float PLANE_ROC_PROP_SPEED;
    CPlane(int, UInt8);
};
