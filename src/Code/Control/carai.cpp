#include "carai.h"
#include "autopilot.h"
#include "carctrl.h"
#include "record.h"
#include "trafficlights.h"
#include "../Core/General.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/Wanted.h"
#include "../Core/player.h"
#include "../Event/Events.h"
#include "../Maths/Maths.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/PopCycle.h"
#include "../Peds/copped.h"
#include "../Renderer/zonecull.h"
#include "../Task/TaskAttack.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskCarAccessories.h"
#include "../Task/TaskEmergencyServices.h"
#include "../Task/TaskPolice.h"
#include "../Task/TaskTypes.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Vehicle.h"

const float CCarAI::ms_fAchievePointRadius = 3.0f;
const float CCarAI::ms_fAccurateAchievePointRadius = 1.0f;

float CCarAI::FindSwitchDistanceClose(CVehicle *pVehicle)
{
    return pVehicle->AutoPilot.AISwitchToStraightLineDistance;
}

float CCarAI::FindSwitchDistanceFar(CVehicle *pVehicle)
{
    if (pVehicle->GetIsLawEnforcer())
        return 50.0f;

    return pVehicle->AutoPilot.AISwitchToStraightLineDistance + 5.0f;
}

bool CCarAI::EntitiesGoHeadOn(CEntity *pEnt1, CEntity *pEnt2)
{
    CVector Diff = pEnt1->GetPosition() - pEnt2->GetPosition();
    Diff.Normalise();

    if (DotProduct(Diff, pEnt1->GetForward()) > -0.8f)
        return false;

    return DotProduct(Diff, pEnt2->GetForward()) >= 0.8f;
}

void CCarAI::BackToCruisingIfNoWantedLevel(CVehicle *pVehicle)
{
    if (pVehicle->GetIsLawEnforcer())
    {
        if (FindPlayerWanted(-1)->m_EverybodyBackOff ||
            (pVehicle->GetIsLawEnforcer() && (FindPlayerPed(-1)->GetWantedLevel() == 0 ||
                                              FindPlayerWanted(-1)->PoliceBackOff() || CCullZones::NoPolice())))
        {
            CCarCtrl::JoinCarWithRoadSystem(pVehicle);
            pVehicle->AutoPilot.DrivingMode = 0;
            pVehicle->AutoPilot.Mission = 1;
            pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
            if (CCullZones::NoPolice())
                pVehicle->AutoPilot.Mission = 0;
        }
    }
}

void CCarAI::UpdateCarAI(CVehicle *pVehicle)
{
    float Distance, Vel;
    float dX1, dY1, dX2, dY2, Length1, Length2;
    float DeltaX, DeltaY, Length;

    if (pVehicle->AutoPilot.RecordingNumber >= 0 && !CVehicleRecording::bUseCarAI[pVehicle->AutoPilot.RecordingNumber])
        return;

    if (pVehicle->GetVehicleType() == VEHICLE_TYPE_HELI)
        return;

    if (pVehicle->AutoPilot.Mission == 59)
    {
        if (FindPlayerPed(-1)->GetWantedLevel() < 3 || !FindPlayerVehicle(-1, false))
        {
            pVehicle->AutoPilot.Mission = 22;
            pVehicle->AutoPilot.TargetCoors = CVector(-6000.0f, 10000.0f, 500.0f);
        }
    }

    if (pVehicle->GetIsLawEnforcer())
    {
        if (pVehicle->AutoPilot.Mission == 2 || pVehicle->AutoPilot.Mission == 3 || pVehicle->AutoPilot.Mission == 4 ||
            pVehicle->AutoPilot.Mission == 5 || pVehicle->AutoPilot.Mission == 43 ||
            pVehicle->AutoPilot.Mission == 44 || pVehicle->AutoPilot.Mission == 54 || pVehicle->AutoPilot.Mission == 55)
        {
            pVehicle->AutoPilot.CruiseSpeed = FindPoliceCarSpeedForWantedLevel(pVehicle);
        }
    }

    switch (pVehicle->GetStatus())
    {
    case STATUS_SIMPLE:
    case STATUS_PHYSICS:
    case 12:
        switch (pVehicle->AutoPilot.Mission)
        {
        case 2:
            Distance = CMaths::Sqrt((FindPlayerCoors(-1).x - pVehicle->GetPosition().x) *
                                        (FindPlayerCoors(-1).x - pVehicle->GetPosition().x) +
                                    (FindPlayerCoors(-1).y - pVehicle->GetPosition().y) *
                                        (FindPlayerCoors(-1).y - pVehicle->GetPosition().y));
            if (Distance < FindSwitchDistanceClose(pVehicle) ||
                (EntitiesGoHeadOn(FindPlayerEntity(-1), pVehicle) && Distance < 40.0f))
            {
                pVehicle->AutoPilot.Mission = 3;
                if (pVehicle->UsesSiren())
                    pVehicle->m_nVehicleFlags.bSirenOrAlarm = true;
            }
            BackToCruisingIfNoWantedLevel(pVehicle);
            break;
        case 3:
            Distance = CMaths::Sqrt((FindPlayerCoors(-1).x - pVehicle->GetPosition().x) *
                                        (FindPlayerCoors(-1).x - pVehicle->GetPosition().x) +
                                    (FindPlayerCoors(-1).y - pVehicle->GetPosition().y) *
                                        (FindPlayerCoors(-1).y - pVehicle->GetPosition().y));
            if (Distance > FindSwitchDistanceFar(pVehicle))
            {
                if (!CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(-1), true, false))
                {
                    pVehicle->AutoPilot.Mission = 2;
                    pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
                    pVehicle->m_cHorn = 0;
                }
            }
            else
            {
                if (FindPlayerVehicle(-1, false) && pVehicle->GetHasCollidedWith(FindPlayerVehicle(-1, false)))
                {
                    if (pVehicle->AutoPilot.TempAction != 7 && pVehicle->AutoPilot.TempAction != 8)
                    {
                        if (FindPlayerVehicle(-1, false)->GetMoveSpeed().Magnitude() < 0.05f)
                        {
                            pVehicle->AutoPilot.TempAction = 3;
                            pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 800;
                        }
                        else
                        {
                            pVehicle->AutoPilot.TempAction = 3;
                            pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 50;
                        }
                    }
                }

                if (FindPlayerVehicle(-1, false) && FindPlayerVehicle(-1, false)->GetMoveSpeed().Magnitude() < 0.05f)
                    pVehicle->GetOutOfCarTimer += CTimer::GetTimeStep() * (1000.0f / 60.0f);
                else
                    pVehicle->GetOutOfCarTimer = 0;

                if (!FindPlayerVehicle(-1, false) || FindPlayerVehicle(-1, false)->IsUpsideDown() ||
                    (FindPlayerVehicle(-1, false)->GetMoveSpeed().Magnitude() < 0.05f &&
                     pVehicle->GetOutOfCarTimer > 2500))
                {
                    if (pVehicle->GetIsLawEnforcer() &&
                        (pVehicle->GetModelIndex() != 432 || pVehicle->RandomSeed > 10000) && Distance < 10.0f)
                    {
                        TellOccupantsToLeaveCar(pVehicle);
                        pVehicle->AutoPilot.CruiseSpeed = 0;
                        pVehicle->AutoPilot.Mission = 0;
                        if (FindPlayerPed(-1)->GetWantedLevel() <= 1)
                            pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
                    }
                }
            }
            if (pVehicle->GetIsLawEnforcer())
            {
                MellowOutChaseSpeed(pVehicle);
                BackToCruisingIfNoWantedLevel(pVehicle);
            }
            break;
        case 4:
            Distance = CMaths::Sqrt((FindPlayerCoors(-1).x - pVehicle->GetPosition().x) *
                                        (FindPlayerCoors(-1).x - pVehicle->GetPosition().x) +
                                    (FindPlayerCoors(-1).y - pVehicle->GetPosition().y) *
                                        (FindPlayerCoors(-1).y - pVehicle->GetPosition().y));
            if (Distance < FindSwitchDistanceClose(pVehicle) ||
                (EntitiesGoHeadOn(FindPlayerEntity(-1), pVehicle) && Distance < 40.0f))
            {
                pVehicle->AutoPilot.Mission = 5;
                if (pVehicle->UsesSiren())
                    pVehicle->m_nVehicleFlags.bSirenOrAlarm = true;
            }
            BackToCruisingIfNoWantedLevel(pVehicle);
            break;
        case 5:
            Distance = CMaths::Sqrt((FindPlayerCoors(-1).x - pVehicle->GetPosition().x) *
                                        (FindPlayerCoors(-1).x - pVehicle->GetPosition().x) +
                                    (FindPlayerCoors(-1).y - pVehicle->GetPosition().y) *
                                        (FindPlayerCoors(-1).y - pVehicle->GetPosition().y));
            if (Distance > FindSwitchDistanceFar(pVehicle))
            {
                if (!CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(-1), true, false))
                {
                    pVehicle->AutoPilot.Mission = 4;
                    pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
                    pVehicle->m_cHorn = 0;
                }
            }
            else
            {
                if (FindPlayerVehicle(-1, false) && FindPlayerVehicle(-1, false)->GetMoveSpeed().Magnitude() < 0.04f)
                    pVehicle->GetOutOfCarTimer += CTimer::GetTimeStep() * (1000.0f / 60.0f);
                else
                    pVehicle->GetOutOfCarTimer = 0;

                if (!FindPlayerVehicle(-1, false) || FindPlayerVehicle(-1, false)->IsUpsideDown() ||
                    (FindPlayerVehicle(-1, false)->GetMoveSpeed().Magnitude() < 0.04f &&
                     pVehicle->GetOutOfCarTimer > 2500))
                {
                    if (pVehicle->GetIsLawEnforcer() &&
                        (pVehicle->GetModelIndex() != 432 || pVehicle->RandomSeed > 10000) && Distance < 10.0f)
                    {
                        TellOccupantsToLeaveCar(pVehicle);
                        pVehicle->AutoPilot.CruiseSpeed = 0;
                        pVehicle->AutoPilot.Mission = 0;
                        if (FindPlayerPed(-1)->GetWantedLevel() <= 1)
                            pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
                    }
                }
            }
            if (pVehicle->GetIsLawEnforcer())
            {
                MellowOutChaseSpeed(pVehicle);
                BackToCruisingIfNoWantedLevel(pVehicle);
            }
            break;
        case 8:
            Distance = (pVehicle->AutoPilot.TargetCoors - pVehicle->GetPosition()).Magnitude2D();
            if (Distance < FindSwitchDistanceClose(pVehicle))
                pVehicle->AutoPilot.Mission = 9;
            break;
        case 12:
            Distance = (pVehicle->AutoPilot.TargetCoors - pVehicle->GetPosition()).Magnitude2D();
            if (Distance < FindSwitchDistanceClose(pVehicle))
                pVehicle->AutoPilot.Mission = 13;
            break;
        case 9:
            Distance = (pVehicle->AutoPilot.TargetCoors - pVehicle->GetPosition()).Magnitude2D();
            if (Distance < ms_fAchievePointRadius)
            {
                pVehicle->AutoPilot.Mission = 0;
                pVehicle->AutoPilot.TempAction = 0;
            }
            else if (Distance > FindSwitchDistanceClose(pVehicle) + 5.0f && !(CTimer::m_FrameCounter & 7))
            {
                pVehicle->AutoPilot.TempAction = 0;
                if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->AutoPilot.TargetCoors, true, false))
                    pVehicle->AutoPilot.Mission = 9;
                else
                    pVehicle->AutoPilot.Mission = 8;
            }
            break;
        case 13:
            Distance = (pVehicle->AutoPilot.TargetCoors - pVehicle->GetPosition()).Magnitude2D();
            if (Distance < ms_fAccurateAchievePointRadius)
            {
                pVehicle->AutoPilot.Mission = 0;
                pVehicle->AutoPilot.TempAction = 0;
                if (pVehicle->m_nVehicleFlags.bParking)
                {
                    TellOccupantsToLeaveCar(pVehicle);
                    pVehicle->m_nVehicleFlags.bParking = false;
                }
            }
            else if (Distance > FindSwitchDistanceClose(pVehicle) + 5.0f && !(CTimer::m_FrameCounter & 7))
            {
                pVehicle->AutoPilot.TempAction = 0;
                if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->AutoPilot.TargetCoors, true, false))
                    pVehicle->AutoPilot.Mission = 13;
                else
                    pVehicle->AutoPilot.Mission = 12;
            }
            break;
        case 15:
            if (!pVehicle->AutoPilot.pTargetEntity)
            {
                pVehicle->AutoPilot.Mission = 0;
                break;
            }
            Distance =
                CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                             (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
            if (Distance < FindSwitchDistanceClose(pVehicle))
                pVehicle->AutoPilot.Mission = 16;
            break;
        case 16:
            if (pVehicle->AutoPilot.pTargetEntity)
            {
                if (pVehicle->AutoPilot.pTargetEntity == FindPlayerVehicle(-1, false))
                    BackToCruisingIfNoWantedLevel(pVehicle);
                Distance =
                    CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                     (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                     (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
                if (Distance > FindSwitchDistanceFar(pVehicle))
                {
                    pVehicle->AutoPilot.Mission = 15;
                    CCarCtrl::JoinCarWithRoadSystem(pVehicle);
                }
                else if (pVehicle->GetHasCollidedWith(pVehicle->AutoPilot.pTargetEntity))
                {
                    if (pVehicle->GetMoveSpeed().Magnitude() < 0.04f)
                    {
                        pVehicle->AutoPilot.TempAction = 3;
                        pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 800;
                    }
                }
            }
            else
            {
                pVehicle->AutoPilot.Mission = 1;
            }
            break;
        case 17:
            if (!pVehicle->AutoPilot.pTargetEntity)
            {
                pVehicle->AutoPilot.Mission = 0;
                break;
            }
            Distance =
                CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                             (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
            if (Distance < FindSwitchDistanceClose(pVehicle))
            {
                pVehicle->AutoPilot.Mission = 18;
                if (pVehicle->UsesSiren())
                    pVehicle->m_nVehicleFlags.bSirenOrAlarm = true;
            }
            break;
        case 18:
            if (!pVehicle->AutoPilot.pTargetEntity)
            {
                pVehicle->AutoPilot.Mission = 0;
                break;
            }
            Distance =
                CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                             (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
            if (Distance > FindSwitchDistanceFar(pVehicle))
            {
                pVehicle->AutoPilot.Mission = 17;
                pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
                pVehicle->m_cHorn = 0;
                CCarCtrl::JoinCarWithRoadSystem(pVehicle);
            }
            break;
        case 52:
            if (!pVehicle->AutoPilot.pTargetEntity)
            {
                pVehicle->AutoPilot.Mission = 0;
                break;
            }
            Distance =
                CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                             (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
            if (Distance < FindSwitchDistanceClose(pVehicle))
                pVehicle->AutoPilot.Mission = 53;
            break;
        case 53:
            if (!pVehicle->AutoPilot.pTargetEntity)
            {
                pVehicle->AutoPilot.Mission = 0;
                break;
            }
            Distance =
                CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                             (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
            if (Distance > FindSwitchDistanceFar(pVehicle))
            {
                pVehicle->AutoPilot.Mission = 52;
                CCarCtrl::JoinCarWithRoadSystem(pVehicle);
            }
            break;
        case 24:
            Distance = (pVehicle->AutoPilot.TargetCoors - pVehicle->GetPosition()).Magnitude2D();
            if (Distance < 1.5f)
                pVehicle->AutoPilot.Mission = 25;
            BackToCruisingIfNoWantedLevel(pVehicle);
            break;
        case 25:
            Distance = CMaths::Sqrt((FindPlayerCoors(-1).x - pVehicle->GetPosition().x) *
                                        (FindPlayerCoors(-1).x - pVehicle->GetPosition().x) +
                                    (FindPlayerCoors(-1).y - pVehicle->GetPosition().y) *
                                        (FindPlayerCoors(-1).y - pVehicle->GetPosition().y));
            if (Distance < 13.0f)
            {
                TellOccupantsToLeaveCar(pVehicle);
                pVehicle->AutoPilot.CruiseSpeed = 0;
                pVehicle->AutoPilot.Mission = 11;
            }
            if (Distance > 70.0f || FindPlayerWanted(-1)->m_EverybodyBackOff ||
                (pVehicle->GetIsLawEnforcer() && (FindPlayerPed(-1)->GetWantedLevel() == 0 ||
                                                  FindPlayerWanted(-1)->PoliceBackOff() || CCullZones::NoPolice())))
            {
                TellOccupantsToLeaveCar(pVehicle);
                pVehicle->AutoPilot.CruiseSpeed = 0;
                pVehicle->AutoPilot.Mission = 11;
            }
            break;
        case 26:
            DeltaX = FindPlayerCoors(-1).x - pVehicle->GetPosition().x;
            DeltaY = FindPlayerCoors(-1).y - pVehicle->GetPosition().y;

            Length = CMaths::Max(CMaths::Sqrt(DeltaX * DeltaX + DeltaY * DeltaY), 0.001f);
            DeltaX /= Length;
            DeltaY /= Length;

            if (!FindPlayerVehicle(-1, false) ||
                DeltaX * FindPlayerSpeed(-1).x + DeltaY * FindPlayerSpeed(-1).y > 0.05f)
            {
                pVehicle->AutoPilot.Mission = 5;
            }
            BackToCruisingIfNoWantedLevel(pVehicle);
            break;
        case 21:
            if (pVehicle->GetIsLawEnforcer())
            {
                if (!FindPlayerVehicle(-1, false))
                    pVehicle->AutoPilot.Mission = 64;
                MellowOutChaseSpeedBoat(pVehicle);
                BackToCruisingIfNoWantedLevel(pVehicle);
            }
            break;
        case 64:
            if (pVehicle->GetIsLawEnforcer())
            {
                if (FindPlayerVehicle(-1, false))
                    pVehicle->AutoPilot.Mission = 21;
                pVehicle->AutoPilot.CruiseSpeed = 10;
                BackToCruisingIfNoWantedLevel(pVehicle);
            }
            break;
        case 54:
            if (!pVehicle->AutoPilot.pTargetEntity)
            {
                pVehicle->AutoPilot.Mission = 0;
                break;
            }
            Distance =
                CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                             (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
            if (Distance < FindSwitchDistanceClose(pVehicle))
                pVehicle->AutoPilot.Mission = 55;
            break;
        case 55:
            if (!pVehicle->AutoPilot.pTargetEntity)
            {
                pVehicle->AutoPilot.Mission = 0;
                break;
            }
            Distance =
                CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                             (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
            if (Distance > FindSwitchDistanceFar(pVehicle))
            {
                pVehicle->AutoPilot.Mission = 54;
                CCarCtrl::JoinCarWithRoadSystem(pVehicle);
            }
            break;
        case 43:
            Distance = CMaths::Sqrt((FindPlayerCoors(-1).x - pVehicle->GetPosition().x) *
                                        (FindPlayerCoors(-1).x - pVehicle->GetPosition().x) +
                                    (FindPlayerCoors(-1).y - pVehicle->GetPosition().y) *
                                        (FindPlayerCoors(-1).y - pVehicle->GetPosition().y));
            if (Distance < FindSwitchDistanceClose(pVehicle))
            {
                pVehicle->AutoPilot.Mission = 44;
                if (pVehicle->UsesSiren())
                    pVehicle->m_nVehicleFlags.bSirenOrAlarm = true;
            }
            BackToCruisingIfNoWantedLevel(pVehicle);
            break;
        case 44:
        {
            Distance = CMaths::Sqrt((FindPlayerCoors(-1).x - pVehicle->GetPosition().x) *
                                        (FindPlayerCoors(-1).x - pVehicle->GetPosition().x) +
                                    (FindPlayerCoors(-1).y - pVehicle->GetPosition().y) *
                                        (FindPlayerCoors(-1).y - pVehicle->GetPosition().y));
            if (Distance > FindSwitchDistanceFar(pVehicle))
            {
                if (!CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(-1), true, false))
                {
                    pVehicle->AutoPilot.Mission = 43;
                    pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
                    pVehicle->m_cHorn = 0;
                }
            }
            else
            {
                if (FindPlayerVehicle(-1, false) && FindPlayerVehicle(-1, false)->GetMoveSpeed().Magnitude() < 0.05f)
                    pVehicle->GetOutOfCarTimer += CTimer::GetTimeElapsedInMilliseconds();
                else
                    pVehicle->GetOutOfCarTimer = 0;

                float fStaticTimeToGetOut = (pVehicle->GetModelIndex() == 523) ? 20000.0f : 2500.0f;

                if ((!FindPlayerVehicle(-1, false) || FindPlayerVehicle(-1, false)->IsUpsideDown() ||
                     pVehicle->GetOutOfCarTimer > fStaticTimeToGetOut) &&
                    (Distance < 10.0f & pVehicle->GetIsLawEnforcer()))
                {
                    TellOccupantsToLeaveCar(pVehicle);
                    pVehicle->AutoPilot.CruiseSpeed = 0;
                    pVehicle->AutoPilot.Mission = 0;
                    if (FindPlayerPed(-1)->GetWantedLevel() <= 1)
                        pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
                }
                else if (pVehicle->GetModelIndex() == 523)
                {
                    if (pVehicle->pDriver)
                    {
                        bool bAddNewTask = true;
                        CTask *pTaskPrimary = pVehicle->pDriver->GetPedIntelligence()->GetTaskPrimary();
                        if (pTaskPrimary)
                        {
                            if (pTaskPrimary->GetTaskType() == CTaskTypes::TASK_COMPLEX_SEQUENCE)
                            {
                                if (((CTaskComplexSequence *)pTaskPrimary)
                                        ->Contains(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) ||
                                    ((CTaskComplexSequence *)pTaskPrimary)
                                        ->Contains(CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY))
                                    bAddNewTask = false;
                            }
                        }
                        if (bAddNewTask)
                        {
                            CTaskComplexSequence *pSequence = new CTaskComplexSequence();
                            pSequence->AddTask(new CTaskComplexEnterCarAsDriver(pVehicle));
                            pSequence->AddTask(
                                new CTaskSimpleGangDriveBy(FindPlayerPed(-1), NULL, 50.0f, 50, 8, false));
                            CEventScriptCommand event(3, pSequence, false);
                            pVehicle->pDriver->GetPedIntelligence()->AddEvent(event, false);
                            pVehicle->pDriver->SetCurrentWeapon(WEAPONTYPE_PISTOL);
                        }
                    }
                }
            }
            if (pVehicle->GetIsLawEnforcer())
                MellowOutChaseSpeed(pVehicle);
            BackToCruisingIfNoWantedLevel(pVehicle);
            break;
        }
        case 61:
            if (!pVehicle->AutoPilot.pTargetEntity)
            {
                pVehicle->AutoPilot.Mission = 0;
                break;
            }
            Distance =
                CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                             (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
            if (Distance < FindSwitchDistanceClose(pVehicle))
                pVehicle->AutoPilot.Mission = 60;
            break;
        case 60:
            if (!pVehicle->AutoPilot.pTargetEntity)
            {
                pVehicle->AutoPilot.Mission = 0;
                break;
            }
            Distance =
                CMaths::Sqrt((pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().x - pVehicle->GetPosition().x) +
                             (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y) *
                                 (pVehicle->AutoPilot.pTargetEntity->GetPosition().y - pVehicle->GetPosition().y));
            if (Distance > FindSwitchDistanceFar(pVehicle))
            {
                pVehicle->AutoPilot.Mission = 61;
                CCarCtrl::JoinCarWithRoadSystem(pVehicle);
            }
            break;
        case 10:
        case 27:
        case 28:
            break;
        case 65:
        case 66:
        case 67:
        case 68:
            Distance = CMaths::Sqrt((FindPlayerCoors(-1).x - pVehicle->GetPosition().x) *
                                        (FindPlayerCoors(-1).x - pVehicle->GetPosition().x) +
                                    (FindPlayerCoors(-1).y - pVehicle->GetPosition().y) *
                                        (FindPlayerCoors(-1).y - pVehicle->GetPosition().y));
            if (Distance < FindSwitchDistanceClose(pVehicle))
                pVehicle->AutoPilot.Mission -= 36;
            break;
        case 29:
        case 30:
        case 31:
        case 32:
            if (pVehicle->AutoPilot.AISwitchToStraightLineDistance < 240)
            {
                Distance = CMaths::Sqrt((FindPlayerCoors(-1).x - pVehicle->GetPosition().x) *
                                            (FindPlayerCoors(-1).x - pVehicle->GetPosition().x) +
                                        (FindPlayerCoors(-1).y - pVehicle->GetPosition().y) *
                                            (FindPlayerCoors(-1).y - pVehicle->GetPosition().y));
                if (Distance > FindSwitchDistanceFar(pVehicle))
                {
                    if (!CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(-1), true, false))
                        pVehicle->AutoPilot.Mission += 36;
                }
            }
            break;
        default:
            if (pVehicle->GetIsLawEnforcer() && FindPlayerPed(-1)->GetWantedLevel() > 0 && !CCullZones::NoPolice())
            {
                if (ABS(FindPlayerCoors(-1).x - pVehicle->GetPosition().x) > 10.0f ||
                    ABS(FindPlayerCoors(-1).y - pVehicle->GetPosition().y) > 10.0f)
                {
                    pVehicle->AutoPilot.CruiseSpeed = FindPoliceCarSpeedForWantedLevel(pVehicle);
                    if (pVehicle->GetStatus() != 12)
                        pVehicle->SetStatus(STATUS_PHYSICS);
                    if (pVehicle->GetVehicleAppearance() == APR_BOAT)
                        pVehicle->AutoPilot.Mission = FindPoliceBoatMissionForWantedLevel();
                    else if (pVehicle->GetVehicleAppearance() == APR_BIKE)
                        pVehicle->AutoPilot.Mission = FindPoliceBikeMissionForWantedLevel();
                    else
                        pVehicle->AutoPilot.Mission = FindPoliceCarMissionForWantedLevel();
                    pVehicle->AutoPilot.TempAction = 0;
                    pVehicle->AutoPilot.DrivingMode = 2;
                }
                else if (pVehicle->AutoPilot.Mission == 1)
                {
                    if (pVehicle->GetStatus() != 12)
                        pVehicle->SetStatus(STATUS_PHYSICS);
                    TellOccupantsToLeaveCar(pVehicle);
                    pVehicle->AutoPilot.CruiseSpeed = 0;
                    pVehicle->AutoPilot.Mission = 0;
                    if (FindPlayerPed(-1)->GetWantedLevel() <= 1)
                        pVehicle->m_nVehicleFlags.bSirenOrAlarm = false;
                }
            }
            break;
        }
        break;
    case STATUS_ABANDONED:
    case STATUS_WRECKED:
        pVehicle->AutoPilot.Mission = 0;
        pVehicle->AutoPilot.CruiseSpeed = 0;
        break;
    }

    if (pVehicle->GetIsLawEnforcer() && FindPlayerPed(-1)->GetWantedLevel() >= 1 && CCullZones::PoliceAbandonCars())
    {
        TellOccupantsToLeaveCar(pVehicle);
        pVehicle->AutoPilot.CruiseSpeed = 0;
        pVehicle->AutoPilot.Mission = 0;
    }

    Vel = pVehicle->GetMoveSpeed().x * pVehicle->GetMoveSpeed().x +
          pVehicle->GetMoveSpeed().y * pVehicle->GetMoveSpeed().y;

    if (Vel > 0.05f * 0.05f)
        pVehicle->AutoPilot.LastTimeNotStuck = pVehicle->AutoPilot.LastTimeMoving = CTimer::GetTimeInMilliseconds();

    if (pVehicle->AutoPilot.TempAction == 0 && pVehicle->AutoPilot.Mission != 0 && pVehicle->AutoPilot.Mission != 6 &&
        pVehicle->AutoPilot.Mission != 11 && pVehicle->AutoPilot.CruiseSpeed != 0 &&
        pVehicle->AutoPilot.Mission != 27 && pVehicle->AutoPilot.Mission != 28 && pVehicle->AutoPilot.Mission != 29 &&
        pVehicle->AutoPilot.Mission != 30 && pVehicle->AutoPilot.Mission != 31 && pVehicle->AutoPilot.Mission != 32 &&
        pVehicle->AutoPilot.Mission != 53)
    {
        if (CTimer::GetTimeInMilliseconds() - pVehicle->m_LastCollisionTime > 500)
            pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();

        if (Vel < 0.012f * 0.012f)
        {
            Int32 StuckDur;
            if (pVehicle->AutoPilot.DrivingMode == 0 || pVehicle->AutoPilot.DrivingMode == 4)
                StuckDur = (pVehicle->RandomSeed & 15) * 500 + 20000;
            else
                StuckDur = 1000;

            if ((Int32)(CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.LastTimeNotStuck) > StuckDur)
            {
                if (CTimer::GetTimeInMilliseconds() < pVehicle->AutoPilot.LastTimeWeStartedTempActReverse + 10000)
                    pVehicle->AutoPilot.WhatToTryForReverse = (pVehicle->AutoPilot.WhatToTryForReverse + 1) & 3;
                else
                    pVehicle->AutoPilot.WhatToTryForReverse = 0;

                pVehicle->AutoPilot.LastTimeWeStartedTempActReverse = CTimer::GetTimeInMilliseconds();

                if ((pVehicle->AutoPilot.Mission == 0 || pVehicle->AutoPilot.Mission == 1) &&
                    pVehicle->GetVehicleCreatedBy() != 2 && !pVehicle->m_nVehicleFlags.bMadDriver)
                {
                    pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 700;
                    pVehicle->AutoPilot.TempAction = 3;
                }
                else
                {
                    switch (pVehicle->AutoPilot.WhatToTryForReverse & 3)
                    {
                    case 1:
                        pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 4000;
                        pVehicle->AutoPilot.TempAction = 3;
                        break;
                    default:
                        pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 1500;
                        pVehicle->AutoPilot.TempAction = 3;
                        break;
                    case 2:
                        pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 2500;
                        pVehicle->AutoPilot.TempAction = 13;
                        break;
                    case 3:
                        pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 2500;
                        pVehicle->AutoPilot.TempAction = 14;
                        break;
                    }
                }
                pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();

                if (pVehicle->GetVehicleCreatedBy() == 1)
                {
                    switch (pVehicle->AutoPilot.DrivingMode)
                    {
                    case 0:
                    case 1:
                    case 4:
                    case 6:
                        pVehicle->AutoPilot.DrivingMode = 2;
                        break;
                    }
                }

                if (pVehicle->GetStatus() == STATUS_SIMPLE)
                    pVehicle->SetStatus(STATUS_PHYSICS);

                pVehicle->PlayCarHorn();
            }
        }
    }

    if (!(pVehicle->RandomSeed & 7) && CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.LastTimeMoving > 30000 &&
        CTimer::GetPreviousTimeInMilliseconds() - pVehicle->AutoPilot.LastTimeMoving <= 30000)
    {
        if (pVehicle->AutoPilot.Mission == 1)
        {
            if (!CTrafficLights::ShouldCarStopForBridge(pVehicle))
            {
                CCarCtrl::SwitchVehicleToRealPhysics(pVehicle);
                pVehicle->AutoPilot.DrivingMode = 2;
                pVehicle->AutoPilot.TempAction = 3;
                pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 400;
            }
        }
    }

    if (pVehicle->GetIsLawEnforcer() && (pVehicle->AutoPilot.Mission == 2 || pVehicle->AutoPilot.Mission == 3))
    {
        if (FindPlayerVehicle(-1, false) && FindPlayerVehicle(-1, false)->GetVehicleAppearance() == APR_BIKE)
            pVehicle->AutoPilot.Mission = 4;
    }

    if (pVehicle->GetMatrix().GetUp().z < -0.7f)
    {
        pVehicle->AutoPilot.TempAction = 1;
        pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 1000;
    }
    else if (pVehicle->AutoPilot.TempAction == 0 || pVehicle->AutoPilot.TempAction == 23)
    {
        switch (pVehicle->AutoPilot.Mission)
        {
        case 2:
        case 3:
        case 4:
        case 5:
        case 43:
        case 44:
            if (FindPlayerVehicle(-1, false))
            {
                CVector FrontPlayer = FindPlayerVehicle(-1, false)->GetMatrix().GetForward();
                FrontPlayer.z = 0.0f;
                FrontPlayer.Normalise();
                CVector FrontCar = pVehicle->GetForward();
                FrontCar.z = 0.0f;
                FrontCar.Normalise();

                if (FindPlayerSpeed(-1).Magnitude() > pVehicle->GetMoveSpeed().Magnitude() &&
                    FindPlayerSpeed(-1).Magnitude() > 0.1f &&
                    FindPlayerVehicle(-1, false)->GetMatrix().GetForward().x * pVehicle->GetMatrix().GetForward().x +
                            FindPlayerVehicle(-1, false)->GetMatrix().GetForward().y *
                                pVehicle->GetMatrix().GetForward().y >
                        0.0f)
                {
                    dX1 = pVehicle->GetPosition().x - FindPlayerCoors(-1).x;
                    dY1 = pVehicle->GetPosition().y - FindPlayerCoors(-1).y;
                    Length1 = CMaths::Sqrt(dX1 * dX1 + dY1 * dY1);
                    dX2 = FindPlayerSpeed(-1).x;
                    dY2 = FindPlayerSpeed(-1).y;
                    Length2 = CMaths::Sqrt(dX2 * dX2 + dY2 * dY2);

                    if (dX1 * dX2 + dY1 * dY2 > Length1 * 0.5f * Length2)
                    {
                        if ((FindPlayerCoors(-1) - pVehicle->GetPosition()).Magnitude() > 12.0f)
                        {
                            pVehicle->AutoPilot.TempAction = 1;
                            pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 250;
                        }

                        if ((FindPlayerCoors(-1) - pVehicle->GetPosition()).Magnitude() < 20.0f &&
                            DotProduct(FrontPlayer, FrontCar) > 0.8f && FindPlayerSpeed(-1).Magnitude() > 0.6f &&
                            pVehicle->GetMoveSpeed().Magnitude() < FindPlayerSpeed(-1).Magnitude() - 0.2f)
                        {
                            pVehicle->AutoPilot.TempAction = 23;
                            pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 250;

                            CVector TargetCoors = FindPlayerCoors(-1) + FindPlayerSpeed(-1) * 120.0f;
                            float TargetOrientation = CGeneral::GetATanOfXY(TargetCoors.x - pVehicle->GetPosition().x,
                                                                            TargetCoors.y - pVehicle->GetPosition().y);
                            float CarOrientation = CGeneral::GetATanOfXY(pVehicle->GetMatrix().GetForward().x,
                                                                         pVehicle->GetMatrix().GetForward().y);
                            float AngleDiff = TargetOrientation - CarOrientation;

                            while (AngleDiff < -PI)
                                AngleDiff += TWOPI;
                            while (AngleDiff > PI)
                                AngleDiff -= TWOPI;

                            float MaxSteerAngle = CCarCtrl::FindMaxSteerAngle(pVehicle);
                            AngleDiff = CMaths::Max(AngleDiff, -MaxSteerAngle);
                            AngleDiff = CMaths::Min(AngleDiff, MaxSteerAngle);
                            pVehicle->SetSteerAngle(AngleDiff);
                        }
                    }
                }

                if (DotProduct(FrontPlayer, FrontCar) < -0.8f && FindPlayerSpeed(-1).Magnitude() > 0.3f &&
                    (FindPlayerCoors(-1) - pVehicle->GetPosition()).Magnitude() < 45.0f)
                {
                    float Side = DotProduct(FindPlayerCoors(-1) - pVehicle->GetPosition(), pVehicle->GetRight());

                    if (pVehicle->GetMoveSpeed().Magnitude() > 0.5f)
                    {
                        if (CMaths::Abs(Side) < 15.0f)
                        {
                            if (Side < 0.0f)
                                pVehicle->AutoPilot.TempAction = 4;
                            else
                                pVehicle->AutoPilot.TempAction = 5;
                        }
                        pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 2000;
                    }
                }
            }
            break;
        }
    }

    if (pVehicle->m_nVehicleFlags.bSirenOrAlarm)
    {
        if (((CGeneral::GetRandomNumber() ^ pVehicle->RandomSeed) & 255) == 173)
            pVehicle->m_cHorn = 45;
    }

    float DesiredMultiplier, MaxChange;
    if (pVehicle->AutoPilot.Mission == 1)
        DesiredMultiplier = CCarCtrl::FindSpeedMultiplierWithSpeedFromNodes(pVehicle->AutoPilot.SpeedFromNodes);
    else
        DesiredMultiplier = 1.0f;

    MaxChange = CTimer::GetTimeStep() * 0.01f;
    if (CMaths::Abs(pVehicle->AutoPilot.SpeedMultiplier - DesiredMultiplier) < MaxChange)
        pVehicle->AutoPilot.SpeedMultiplier = DesiredMultiplier;
    else if (pVehicle->AutoPilot.SpeedMultiplier > DesiredMultiplier)
        pVehicle->AutoPilot.SpeedMultiplier -= MaxChange;
    else
        pVehicle->AutoPilot.SpeedMultiplier += MaxChange;

    if (pVehicle->GetIsLawEnforcer() && FindPlayerPed(-1)->GetWantedLevel() >= 1)
    {
        bool bOnWater = false, bOnLand = false;

        if (FindPlayerVehicle(-1, false))
        {
            if (FindPlayerVehicle(-1, false)->GetVehicleAppearance() == APR_CAR ||
                FindPlayerVehicle(-1, false)->GetVehicleAppearance() == APR_BIKE)
                bOnLand = true;
            if (FindPlayerVehicle(-1, false)->GetVehicleAppearance() == APR_BOAT)
                bOnWater = true;
        }
        else
        {
            if (FindPlayerPed(-1)->GetPedIntelligence()->GetTaskSwim())
                bOnWater = true;
            else
                bOnLand = true;
        }

        if (bOnLand)
        {
            if (pVehicle->GetVehicleAppearance() == APR_BOAT)
            {
                pVehicle->AutoPilot.TempAction = 1;
                pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 1000;
            }
        }
        else if (bOnWater)
        {
            if (pVehicle->GetVehicleAppearance() == APR_CAR || pVehicle->GetVehicleAppearance() == APR_BIKE)
            {
                pVehicle->AutoPilot.TempAction = 1;
                pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 1000;
            }
        }
    }

    if ((CTimer::m_FrameCounter & 15) == 14 && pVehicle->GetIsLawEnforcer() &&
        (pVehicle->GetStatus() == STATUS_SIMPLE || pVehicle->GetStatus() == STATUS_PHYSICS) &&
        pVehicle->AutoPilot.Mission == 1 && pVehicle->GetVehicleType() == VEHICLE_TYPE_CAR &&
        CPopCycle::m_bCurrentZoneIsGangArea)
    {
        Int32 GangMembers = 0;
        CPedPool &pool = CPools::GetPedPool();
        CPed *pPed;
        int32 i;

        for (i = pool.GetSize(); i--;)
        {
            if ((pPed = pool.GetSlot(i)) != NULL)
            {
                if (pPed->GetPedType() >= PEDTYPE_GANG1 && pPed->GetPedType() <= PEDTYPE_DEALER)
                {
                    if ((pVehicle->GetPosition() - pPed->GetPosition()).Magnitude() < 10.0f)
                        GangMembers++;
                }
            }
        }
        pVehicle->AutoPilot.CruiseSpeed = MAX(10 - GangMembers, 1);
    }
}

void CCarAI::CarHasReasonToStop(CVehicle *pVehicle)
{
    pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
}

float CCarAI::GetCarToGoToCoors(CVehicle *pVehicle, CVector *pTargetCoors, const int iDrivingStyle,
                                const bool bSetCruiseSpeed)
{
    switch (pVehicle->AutoPilot.Mission)
    {
    case 45:
    case 46:
    case 49:
    case 50:
        break;
    default:
        if ((pVehicle->AutoPilot.Mission != 8 && pVehicle->AutoPilot.Mission != 9) ||
            ABS(pTargetCoors->x - pVehicle->AutoPilot.TargetCoors.x) > 5.0f ||
            ABS(pTargetCoors->y - pVehicle->AutoPilot.TargetCoors.y) > 5.0f)
        {
            pVehicle->AutoPilot.DrivingMode = iDrivingStyle;
            pVehicle->AutoPilot.TempAction = 0;
            if (bSetCruiseSpeed)
                pVehicle->AutoPilot.CruiseSpeed = 20;
            pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
            if (pVehicle->GetStatus() != 12)
                pVehicle->SetStatus(STATUS_PHYSICS);
            pVehicle->AutoPilot.Mission =
                CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, *pTargetCoors, false, false) ? 9 : 8;
        }
        break;
    }
    return CMaths::Sqrt((pVehicle->GetPosition().x - pTargetCoors->x) * (pVehicle->GetPosition().x - pTargetCoors->x) +
                        (pVehicle->GetPosition().y - pTargetCoors->y) * (pVehicle->GetPosition().y - pTargetCoors->y));
}

float CCarAI::GetCarToGoToCoorsStraightLine(CVehicle *pVehicle, CVector *pTargetCoors, const int iDrivingStyle,
                                            const bool bSetCruiseSpeed)
{
    if (pVehicle->AutoPilot.Mission == 9)
    {
        if (ABS(pTargetCoors->x - pVehicle->AutoPilot.TargetCoors.x) > 2.0f ||
            ABS(pTargetCoors->y - pVehicle->AutoPilot.TargetCoors.y) > 2.0f)
            pVehicle->AutoPilot.TargetCoors = *pTargetCoors;
    }
    else
    {
        pVehicle->AutoPilot.DrivingMode = iDrivingStyle;
        pVehicle->AutoPilot.TempAction = 0;
        if (bSetCruiseSpeed)
            pVehicle->AutoPilot.CruiseSpeed = 20;
        pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
        if (pVehicle->GetStatus() != 12)
            pVehicle->SetStatus(STATUS_PHYSICS);
        pVehicle->AutoPilot.TargetCoors = *pTargetCoors;
        pVehicle->AutoPilot.Mission = 9;
    }
    return CMaths::Sqrt((pVehicle->GetPosition().x - pTargetCoors->x) * (pVehicle->GetPosition().x - pTargetCoors->x) +
                        (pVehicle->GetPosition().y - pTargetCoors->y) * (pVehicle->GetPosition().y - pTargetCoors->y));
}

float CCarAI::GetCarToGoToCoorsAccurate(CVehicle *pVehicle, CVector *pTargetCoors, const int iDrivingStyle,
                                        const bool bSetCruiseSpeed)
{
    if (pVehicle->AutoPilot.Mission == 12 || pVehicle->AutoPilot.Mission == 13)
    {
        if (ABS(pTargetCoors->x - pVehicle->AutoPilot.TargetCoors.x) > 2.0f ||
            ABS(pTargetCoors->y - pVehicle->AutoPilot.TargetCoors.y) > 2.0f)
            pVehicle->AutoPilot.TargetCoors = *pTargetCoors;
    }
    else
    {
        pVehicle->AutoPilot.DrivingMode = iDrivingStyle;
        pVehicle->AutoPilot.TempAction = 0;
        if (bSetCruiseSpeed)
            pVehicle->AutoPilot.CruiseSpeed = 20;
        pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
        if (pVehicle->GetStatus() != 12)
            pVehicle->SetStatus(STATUS_PHYSICS);
        pVehicle->AutoPilot.Mission =
            CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, *pTargetCoors, false, false) ? 13 : 12;
    }
    return CMaths::Sqrt((pVehicle->GetPosition().x - pTargetCoors->x) * (pVehicle->GetPosition().x - pTargetCoors->x) +
                        (pVehicle->GetPosition().y - pTargetCoors->y) * (pVehicle->GetPosition().y - pTargetCoors->y));
}

float CCarAI::GetCarToGoToCoorsRacing(CVehicle *pVehicle, CVector *pTargetCoors, const int iDrivingStyle,
                                      const bool bSetCruiseSpeed)
{
    if (pVehicle->AutoPilot.Mission == 33 || pVehicle->AutoPilot.Mission == 9)
    {
        if (ABS(pTargetCoors->x - pVehicle->AutoPilot.TargetCoors.x) > 2.0f ||
            ABS(pTargetCoors->y - pVehicle->AutoPilot.TargetCoors.y) > 2.0f)
            pVehicle->AutoPilot.TargetCoors = *pTargetCoors;
    }
    else
    {
        pVehicle->AutoPilot.DrivingMode = iDrivingStyle;
        pVehicle->AutoPilot.TempAction = 0;
        if (bSetCruiseSpeed)
            pVehicle->AutoPilot.CruiseSpeed = 20;
        pVehicle->AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
        if (pVehicle->GetStatus() != 12)
            pVehicle->SetStatus(STATUS_PHYSICS);
        pVehicle->AutoPilot.TargetCoors = *pTargetCoors;
        pVehicle->AutoPilot.Mission = 33;
        CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, *pTargetCoors, false, false);
    }
    return CMaths::Sqrt((pVehicle->GetPosition().x - pTargetCoors->x) * (pVehicle->GetPosition().x - pTargetCoors->x) +
                        (pVehicle->GetPosition().y - pTargetCoors->y) * (pVehicle->GetPosition().y - pTargetCoors->y));
}

float CCarAI::GetCarToParkAtCoors(CVehicle *pVehicle, CVector *pTargetCoors)
{
    GetCarToGoToCoors(pVehicle, pTargetCoors, 0, true);
    pVehicle->m_nVehicleFlags.bParking = true;
    pVehicle->AutoPilot.CruiseSpeed = 10;
    return CMaths::Sqrt((pVehicle->GetPosition().x - pTargetCoors->x) * (pVehicle->GetPosition().x - pTargetCoors->x) +
                        (pVehicle->GetPosition().y - pTargetCoors->y) * (pVehicle->GetPosition().y - pTargetCoors->y));
}

void CCarAI::AddPoliceCarOccupants(CVehicle *pVehicle, bool bAlwaysCreatePassenger)
{
    CPed *pPolice;

    if (pVehicle->m_nVehicleFlags.bOccupantsHaveBeenGenerated)
        return;
    pVehicle->m_nVehicleFlags.bOccupantsHaveBeenGenerated = true;

    switch (pVehicle->GetModelIndex())
    {
    case 596:
    case 597:
    case 598:
    case 599:
    case 433:
        pPolice = pVehicle->SetUpDriver(-1, false, false);

        if (FindPlayerPed(-1)->GetWantedLevel() >= 2)
        {
            CPed *pPolice2 = pVehicle->SetupPassenger(0, -1, false, false);

            if (FindPlayerPed(-1)->GetWantedLevel() >= 3)
            {
                if (CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.25f)
                    pPolice->GiveDelayedWeapon(WEAPONTYPE_SHOTGUN, 1000);
                else if (CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.25f)
                    pPolice2->GiveDelayedWeapon(WEAPONTYPE_SHOTGUN, 1000);
            }

            pPolice->GetPedIntelligence()->ClearTasks(true, true);
            pPolice->GetPedIntelligence()->AddTaskPrimary(
                new CTaskComplexCopInCar(pVehicle, pPolice2, FindPlayerPed(-1), true), true);
            pPolice2->GetPedIntelligence()->ClearTasks(true, true);
            pPolice2->GetPedIntelligence()->AddTaskPrimary(
                new CTaskComplexCopInCar(pVehicle, pPolice, FindPlayerPed(-1), false), true);
        }
        else if (bAlwaysCreatePassenger || CGeneral::GetRandomNumberInRange(0, 100) < 50)
        {
            pVehicle->SetupPassenger(0, -1, false, false);
        }
        break;
    case 523:
    case 432:
        pVehicle->SetUpDriver(-1, false, false);
        break;
    case 427:
    case 490:
        pVehicle->SetUpDriver(-1, false, false);
        pVehicle->SetupPassenger(0, -1, false, false);
        pVehicle->SetupPassenger(1, -1, false, false);
        pVehicle->SetupPassenger(2, -1, false, false);
        break;
    case 430:
        if (FindPlayerPed(-1)->GetWantedLevel() >= 2)
        {
            pPolice = pVehicle->SetUpDriver(-1, false, false);
            CTaskSimpleCarSetPedOut task(pVehicle, 10, true);
            task.ProcessPed(pPolice);
            pPolice->AttachPedToEntity(pVehicle, CVector(0.0f, 3.0f, 2.0f), 0, 6.2831855f, WEAPONTYPE_PISTOL);
            pPolice->m_nPedFlags.bStayInSamePlace = true;
            pPolice->GetPedIntelligence()->AddTaskPrimary(new CTaskComplexKillPedFromBoat(FindPlayerPed(-1)), false);
        }
        pVehicle->SetUpDriver(-1, false, false);
        break;
    }
}

void CCarAI::AddAmbulanceOccupants(CVehicle *pVehicle)
{
    CPed *pDriver = pVehicle->SetUpDriver(-1, false, false);
    CPed *pPassenger = pVehicle->SetupPassenger(1, -1, false, false);
    pDriver->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleCarDrive(pVehicle, NULL, false), false);
    pDriver->GetPedIntelligence()->AddTaskPrimary(new CTaskComplexMedicTreatInjuredPed(pVehicle, pPassenger, true),
                                                  false);
    pPassenger->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleCarDrive(pVehicle, NULL, false), false);
    pPassenger->GetPedIntelligence()->AddTaskPrimary(new CTaskComplexMedicTreatInjuredPed(pVehicle, pDriver, false),
                                                     false);
}

void CCarAI::AddFiretruckOccupants(CVehicle *pVehicle)
{
    CPed *pDriver = pVehicle->SetUpDriver(-1, false, false);
    CPed *pPassenger = pVehicle->SetupPassenger(0, -1, false, false);
    pDriver->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleCarDrive(pVehicle, NULL, false), false);
    pDriver->GetPedIntelligence()->AddTaskPrimary(new CTaskComplexDriveFireTruck(pVehicle, pPassenger, true), false);
    pPassenger->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleCarDrive(pVehicle, NULL, false), false);
    pPassenger->GetPedIntelligence()->AddTaskPrimary(new CTaskComplexDriveFireTruck(pVehicle, pDriver, false), false);
}

void CCarAI::TellOccupantsToLeaveCar(CVehicle *pVehicle)
{
    if (pVehicle->pDriver)
    {
        CTaskComplexCopInCar *pCopInCarTask =
            (CTaskComplexCopInCar *)pVehicle->pDriver->GetPedIntelligence()->FindTaskByType(
                CTaskTypes::TASK_COMPLEX_COP_IN_CAR);
        if (pCopInCarTask)
            pCopInCarTask->SetArrivedAtDestination();
        else
            pVehicle->pDriver->GetPedIntelligence()->AddTaskPrimary(
                new CTaskComplexLeaveCar(pVehicle, 0, 0, true, false), false);
    }

    int iTime = 100;
    for (int i = 0; i < pVehicle->m_nMaxPassengers; i++)
    {
        if (pVehicle->pPassengers[i])
        {
            CTaskComplexCopInCar *pCopInCarTask =
                (CTaskComplexCopInCar *)pVehicle->pPassengers[i]->GetPedIntelligence()->FindTaskByType(
                    CTaskTypes::TASK_COMPLEX_COP_IN_CAR);
            if (pCopInCarTask)
                pCopInCarTask->SetArrivedAtDestination();
            else
            {
                pVehicle->pPassengers[i]->GetPedIntelligence()->AddTaskPrimary(
                    new CTaskComplexLeaveCar(pVehicle, 0, 0, true, false), false);
                iTime += CGeneral::GetRandomNumberInRange(200, 400);
            }
        }
    }
}

void CCarAI::TellCarToRamOtherCar(CVehicle *pOurVehicle, CVehicle *pTargetVehicle)
{
    pOurVehicle->AutoPilot.pTargetEntity = pTargetVehicle;
    pTargetVehicle->RegisterReference(&pOurVehicle->AutoPilot.pTargetEntity);

    CCarCtrl::JoinCarWithRoadSystem(pOurVehicle);
    pOurVehicle->AutoPilot.Mission = 15;

    pOurVehicle->AutoPilot.CruiseSpeed = MAX(6, pOurVehicle->AutoPilot.CruiseSpeed);
    pOurVehicle->SetEngineOn(true);
}

void CCarAI::TellCarToBlockOtherCar(CVehicle *pOurVehicle, CVehicle *pTargetVehicle)
{
    pOurVehicle->AutoPilot.pTargetEntity = pTargetVehicle;
    pTargetVehicle->RegisterReference(&pOurVehicle->AutoPilot.pTargetEntity);

    CCarCtrl::JoinCarWithRoadSystem(pOurVehicle);
    pOurVehicle->AutoPilot.Mission = 17;

    pOurVehicle->AutoPilot.CruiseSpeed = MAX(6, pOurVehicle->AutoPilot.CruiseSpeed);
    pOurVehicle->SetEngineOn(true);
}

void CCarAI::TellCarToFollowOtherCar(CVehicle *pOurVehicle, CVehicle *pTargetVehicle, float FollowDistance)
{
    pOurVehicle->AutoPilot.pTargetEntity = pTargetVehicle;
    pTargetVehicle->RegisterReference(&pOurVehicle->AutoPilot.pTargetEntity);

    CCarCtrl::JoinCarWithRoadSystem(pOurVehicle);
    pOurVehicle->AutoPilot.Mission = 52;

    pOurVehicle->AutoPilot.CruiseSpeed = MAX(6, pOurVehicle->AutoPilot.CruiseSpeed);
    pOurVehicle->SetEngineOn(true);
    pOurVehicle->AutoPilot.FollowCarDistance = FollowDistance;
}

Int8 CCarAI::FindPoliceCarMissionForWantedLevel()
{
    switch (FindPlayerWanted(-1)->m_WantedLevel)
    {
    case WANTED_LEVEL2:
        if ((CGeneral::GetRandomNumber() & 3) == 3)
            return 2;
        return 4;
    case WANTED_LEVEL3:
        if ((CGeneral::GetRandomNumber() & 3) < 2)
            return 4;
        return 2;
    case WANTED_LEVEL4:
    case WANTED_LEVEL5:
    case WANTED_LEVEL6:
        if (CGeneral::GetRandomNumber() & 3)
            return 2;
        return 4;
    default:
        return 4;
    }
}

Int8 CCarAI::FindPoliceBikeMissionForWantedLevel()
{
    return 43;
}

Int8 CCarAI::FindPoliceBoatMissionForWantedLevel()
{
    switch (FindPlayerWanted(-1)->m_WantedLevel)
    {
    case WANTED_LEVEL2:
    case WANTED_LEVEL3:
    case WANTED_LEVEL4:
    case WANTED_LEVEL5:
    case WANTED_LEVEL6:
        if (FindPlayerVehicle(-1, false))
            return 21;
        return 64;
    default:
        if (FindPlayerVehicle(-1, false))
            return 4;
        return 64;
    }
}

Int32 CCarAI::FindPoliceCarSpeedForWantedLevel(CVehicle *pVehicle)
{
    switch (FindPlayerWanted(-1)->m_WantedLevel)
    {
    case WANTED_CLEAN:
        return CGeneral::GetRandomNumberInRange(12.0f, 16.0f);
    case WANTED_LEVEL1:
        return 25;
    case WANTED_LEVEL2:
        return 34;
    case WANTED_LEVEL3:
        return pVehicle->pHandling->Transmission.m_fMaxFlatVelocity * 60.0f * 0.9f;
    case WANTED_LEVEL4:
        return pVehicle->pHandling->Transmission.m_fMaxFlatVelocity * 60.0f * 1.2f;
    case WANTED_LEVEL5:
        return pVehicle->pHandling->Transmission.m_fMaxFlatVelocity * 60.0f * 1.25f;
    case WANTED_LEVEL6:
        return pVehicle->pHandling->Transmission.m_fMaxFlatVelocity * 60.0f * 1.3f;
    }
    return 0;
}

void CCarAI::MellowOutChaseSpeed(CVehicle *pVehicle)
{
    float Distance;

    if (FindPlayerWanted(-1)->m_WantedLevel == WANTED_LEVEL1)
    {
        Distance = (pVehicle->GetPosition() - FindPlayerCoors(-1)).Magnitude();
        if (FindPlayerVehicle(-1, false))
        {
            if (Distance < 10.0f)
                pVehicle->AutoPilot.CruiseSpeed = 15;
            else if (Distance < 20.0f)
                pVehicle->AutoPilot.CruiseSpeed = 22;
            else
                pVehicle->AutoPilot.CruiseSpeed = 25;
        }
        else
        {
            if (Distance < 20.0f)
                pVehicle->AutoPilot.CruiseSpeed = 5;
            else if (Distance < 40.0f)
                pVehicle->AutoPilot.CruiseSpeed = 13;
            else
                pVehicle->AutoPilot.CruiseSpeed = 25;
        }
    }
    else if (FindPlayerWanted(-1)->m_WantedLevel == WANTED_LEVEL2)
    {
        Distance = (pVehicle->GetPosition() - FindPlayerCoors(-1)).Magnitude();
        if (FindPlayerVehicle(-1, false))
        {
            if (Distance < 10.0f)
                pVehicle->AutoPilot.CruiseSpeed = 27;
            else if (Distance < 20.0f)
                pVehicle->AutoPilot.CruiseSpeed = 30;
            else
                pVehicle->AutoPilot.CruiseSpeed = 34;
        }
        else
        {
            if (Distance < 20.0f)
                pVehicle->AutoPilot.CruiseSpeed = 5;
            else if (Distance < 40.0f)
                pVehicle->AutoPilot.CruiseSpeed = 18;
            else
                pVehicle->AutoPilot.CruiseSpeed = 34;
        }
    }

    if (!FindPlayerVehicle(-1, false) && FindPlayerPed(-1)->m_vecMoveSpeed.Magnitude() < 0.07f &&
        (FindPlayerCoors(-1) - pVehicle->GetPosition()).Magnitude() < 30.0f)
        pVehicle->AutoPilot.CruiseSpeed = MIN(pVehicle->AutoPilot.CruiseSpeed, 10);
}

void CCarAI::MellowOutChaseSpeedBoat(CVehicle *pVehicle)
{
    switch (FindPlayerWanted(-1)->m_WantedLevel)
    {
    case WANTED_CLEAN:
        pVehicle->AutoPilot.CruiseSpeed = 8;
        break;
    case WANTED_LEVEL1:
        pVehicle->AutoPilot.CruiseSpeed = 10;
        break;
    case WANTED_LEVEL2:
        pVehicle->AutoPilot.CruiseSpeed = 15;
        break;
    case WANTED_LEVEL3:
        pVehicle->AutoPilot.CruiseSpeed = 20;
        break;
    case WANTED_LEVEL4:
        pVehicle->AutoPilot.CruiseSpeed = 25;
        break;
    case WANTED_LEVEL5:
        pVehicle->AutoPilot.CruiseSpeed = 30;
        break;
    case WANTED_LEVEL6:
        pVehicle->AutoPilot.CruiseSpeed = 40;
        break;
    }
}

void CCarAI::MakeWayForCarWithSiren(CVehicle *pVehicleWithSiren)
{
    CVehiclePool &VehiclePool = CPools::GetVehiclePool();
    CVehicle *pVehicle;
    Int32 i;
    float Distance, SirenCarSpeed, DotProd, DotProd2;
    float SirenCarForwardX, SirenCarForwardY;
    float DeltaX, DeltaY, CarSpeedX, CarSpeedY, CarSpeed;

    SirenCarSpeed = CMaths::Sqrt(pVehicleWithSiren->m_vecMoveSpeed.x * pVehicleWithSiren->m_vecMoveSpeed.x +
                                 pVehicleWithSiren->m_vecMoveSpeed.y * pVehicleWithSiren->m_vecMoveSpeed.y);

    if (SirenCarSpeed < 0.1f)
        return;

    SirenCarForwardX = pVehicleWithSiren->m_vecMoveSpeed.x / SirenCarSpeed;
    SirenCarForwardY = pVehicleWithSiren->m_vecMoveSpeed.y / SirenCarSpeed;

    i = VehiclePool.GetSize();
    while (i--)
    {
        pVehicle = VehiclePool.GetSlot(i);
        if (pVehicle &&
            (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR ||
             pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE) &&
            (pVehicle->GetStatus() == STATUS_SIMPLE || pVehicle->GetStatus() == STATUS_PHYSICS) &&
            pVehicle->GetVehicleCreatedBy() == 1 && !pVehicle->GetIsLawEnforcer() &&
            (!pVehicle->pDriver || pVehicle->pDriver->GetCharCreatedBy() == RANDOM_CHAR) &&
            pVehicle != pVehicleWithSiren && !pVehicle->m_nVehicleFlags.bIsAmbulanceOnDuty &&
            !pVehicle->m_nVehicleFlags.bIsFireTruckOnDuty && !pVehicle->m_nVehicleFlags.bMadDriver &&
            ((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->GetVehicleList() != 5)
        {
            if (ABS(pVehicleWithSiren->GetPosition().z - pVehicle->GetPosition().z) < 5.0f)
            {
                DeltaX = pVehicle->GetPosition().x - pVehicleWithSiren->GetPosition().x;
                DeltaY = pVehicle->GetPosition().y - pVehicleWithSiren->GetPosition().y;

                Distance = CMaths::Sqrt(DeltaX * DeltaX + DeltaY * DeltaY);

                if (Distance < SirenCarSpeed * 45.0f + 40.0f)
                {
                    CarSpeedX = pVehicle->m_vecMoveSpeed.x;
                    CarSpeedY = pVehicle->m_vecMoveSpeed.y;
                    CarSpeed = CMaths::Sqrt(CarSpeedX * CarSpeedX + CarSpeedY * CarSpeedY);

                    if (CarSpeed > 0.05f)
                    {
                        DotProd = (SirenCarForwardX * DeltaX + SirenCarForwardY * DeltaY) / Distance;
                        if (DotProd > 0.8f)
                        {
                            DotProd2 = SirenCarForwardX * pVehicle->m_pMat->GetForward().x +
                                       SirenCarForwardY * pVehicle->m_pMat->GetForward().y;
                            if (DotProd2 > 0.7f || DotProd2 < -0.9f)
                            {
                                if (pVehicle->AutoPilot.TempAction != 20 && pVehicle->AutoPilot.TempAction != 21)
                                {
                                    DotProd = SirenCarForwardY * DeltaX - SirenCarForwardX * DeltaY;
                                    if (DotProd > 0.0f)
                                        pVehicle->AutoPilot.TempAction = 20;
                                    else
                                        pVehicle->AutoPilot.TempAction = 21;

                                    if (DotProd2 < 0.0f)
                                    {
                                        if (DotProd > 0.0f)
                                            pVehicle->AutoPilot.TempAction = 21;
                                        else
                                            pVehicle->AutoPilot.TempAction = 20;
                                    }

                                    if (pVehicle->AutoPilot.TempAction == 21)
                                        pVehicle->AutoPilot.TempAction = 1;

                                    pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 2500;
                                }
                                if (pVehicle->GetStatus() != 12)
                                    pVehicle->SetStatus(STATUS_PHYSICS);
                            }
                            else if (DeltaX * CarSpeedX + DeltaY * CarSpeedY < 0.0f)
                            {
                                if (pVehicle->AutoPilot.TempAction != 1 && pVehicle->AutoPilot.TempAction != 24)
                                {
                                    pVehicle->AutoPilot.TempAction = 1;
                                    pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 4000;
                                }
                            }
                        }
                        else if (DeltaX * CarSpeedX + DeltaY * CarSpeedY < 0.0f)
                        {
                            if (pVehicle->AutoPilot.TempAction != 1 && pVehicle->AutoPilot.TempAction != 24)
                            {
                                pVehicle->AutoPilot.TempAction = 1;
                                pVehicle->AutoPilot.TempActionFinish = CTimer::GetTimeInMilliseconds() + 2000;
                            }
                        }
                    }
                }
            }
        }
    }
}
