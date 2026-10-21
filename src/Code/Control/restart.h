#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CRestart
{
public:
    static CVector HospitalRestartPoints[10];
    static float HospitalRestartHeadings[10];
    static Int32 HospitalRestartWhenToUse[10];
    static CVector PoliceRestartPoints[10];
    static float PoliceRestartHeadings[10];
    static Int32 PoliceRestartWhenToUse[10];
    static UInt16 NumberOfHospitalRestarts;
    static UInt16 NumberOfPoliceRestarts;
    static Bool8 bOverrideRestart;
    static CVector OverridePosition;
    static float OverrideHeading;
    static Bool8 bFadeInAfterNextDeath;
    static Bool8 bFadeInAfterNextArrest;
    static CVector ExtraHospitalRestartCoors;
    static float ExtraHospitalRestartRadius;
    static float ExtraHospitalRestartHeading;
    static CVector ExtraPoliceStationRestartCoors;
    static float ExtraPoliceStationRestartRadius;
    static float ExtraPoliceStationRestartHeading;
    static bool bOverrideRespawnBasePointForMission;
    static CVector OverrideRespawnBasePointForMission;

    static void Initialise();
    static void AddHospitalRestartPoint(const CVector &NewPoint, const float NewHeading, Int32 WhenToUse);
    static void AddPoliceRestartPoint(const CVector &NewPoint, const float NewHeading, Int32 WhenToUse);
    static void FindClosestHospitalRestartPoint(CVector TestPoint, CVector *ClosestPoint, float *pHeading);
    static void FindClosestPoliceRestartPoint(CVector TestPoint, CVector *ClosestPoint, float *pHeading);
    static void OverrideNextRestart(const CVector &OverridePoint, const float OverrideHdng);
    static void CancelOverrideRestart();
    static void SetRespawnPointForDurationOfMission(CVector Coors);
    static void ClearRespawnPointForDurationOfMission();
    static bool Save();
    static bool Load();
};
