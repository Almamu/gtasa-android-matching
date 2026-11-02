#include "remote.h"
#include "carctrl.h"
#include "script.h"
#include "../Core/Camera.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"

void CRemote::GivePlayerRemoteControlledCar(float CoorX, float CoorY, float CoorZ, float Orientation,
                                            uint16 nModelIndex)
{
    CAutomobile *pNewCar;
    bool bFoundGround;

    if (CModelInfo::IsHeliModel(nModelIndex))
        pNewCar = new CHeli(nModelIndex, 2);
    else if (CModelInfo::IsPlaneModel(nModelIndex))
        pNewCar = new CPlane(nModelIndex, 2);
    else
        pNewCar = new CAutomobile(nModelIndex, 2, true);

    CoorZ = CWorld::FindGroundZFor3DCoord(CoorX, CoorY, CoorZ + 2.0f, &bFoundGround, NULL);

    CoorZ += pNewCar->GetDistanceFromCentreOfMassToBaseOfModel();

    pNewCar->GetMatrix().SetRotateZOnly(Orientation);
    pNewCar->SetPosition(CoorX, CoorY, CoorZ);

    pNewCar->SetStatus(8);
    pNewCar->m_nVehicleFlags.bIsLocked = true;

    CCarCtrl::JoinCarWithRoadSystem(pNewCar);

    pNewCar->AutoPilot.TempAction = 0;
    pNewCar->AutoPilot.DrivingMode = 0;
    pNewCar->AutoPilot.CruiseSpeed = pNewCar->AutoPilot.ActualSpeed = 9;
    pNewCar->AutoPilot.Mission = 0;

    pNewCar->AutoPilot.OldLane = pNewCar->AutoPilot.NewLane = 0;

    pNewCar->SetEngineOn(true);

    CWorld::Add(pNewCar);

    if (FindPlayerVehicle(-1, false))
    {
        FindPlayerVehicle(-1, false)->SetStatus(9);
    }

    CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle = pNewCar;
    pNewCar->RegisterReference((CEntity **)&CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle);

    TheCamera.TakeControl(pNewCar, 18, 1, 1);
    TheCamera.SetZoomValueCamStringScript(1);
}

void CRemote::TakeRemoteControlledCarFromPlayer(bool bCreateExplosion)
{
    Int32 VehiclePoolIndex;

    if (CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle->GetVehicleCreatedBy() == 2)
    {
        CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle->SetVehicleCreatedBy(1, false);
        VehiclePoolIndex = CPools::GetVehiclePool().GetIndex(CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle);
        CTheScripts::MissionCleanUp.RemoveEntityFromList(VehiclePoolIndex, 1);
    }

    CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle->m_nVehicleFlags.bIsLocked = false;

    CWorld::Players[CWorld::PlayerInFocus].TimeOfRemoteVehicleExplosion = CTimer::GetTimeInMilliseconds();
    CWorld::Players[CWorld::PlayerInFocus].bAfterRemoteVehicleExplosion = true;
    CWorld::Players[CWorld::PlayerInFocus].bCreateRemoteVehicleExplosion = bCreateExplosion;
    CWorld::Players[CWorld::PlayerInFocus].bFadeAfterRemoteVehicleExplosion = true;
}

void CRemote::TakeRemoteControlOfCar(CVehicle *pVehicle)
{
    bool bJumpFromCarToCar = false;

    if (CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle)
    {
        CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle->SetStatus(STATUS_PHYSICS);

        if (CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle != pVehicle)
            bJumpFromCarToCar = true;
    }

    pVehicle->SetStatus(8);
    pVehicle->m_nVehicleFlags.bIsLocked = true;

    pVehicle->AutoPilot.TempAction = 0;
    pVehicle->AutoPilot.DrivingMode = 0;
    pVehicle->AutoPilot.CruiseSpeed = pVehicle->AutoPilot.ActualSpeed = 9;
    pVehicle->AutoPilot.Mission = 0;

    pVehicle->AutoPilot.OldLane = pVehicle->AutoPilot.NewLane = 0;

    pVehicle->SetEngineOn(true);

    if (FindPlayerVehicle(-1, false))
    {
        FindPlayerVehicle(-1, false)->SetStatus(9);
    }

    if (CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle)
        CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle->CleanUpOldReference(
            (CEntity **)&CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle);

    CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle = pVehicle;
    pVehicle->RegisterReference((CEntity **)&CWorld::Players[CWorld::PlayerInFocus].pRemoteVehicle);

    if (bJumpFromCarToCar == true)
        TheCamera.TakeControl(pVehicle, 18, 2, 1);
    else
        TheCamera.TakeControl(pVehicle, 18, 1, 1);

    TheCamera.SetZoomValueCamStringScript(1);
}
