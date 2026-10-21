// Doesn't match yet. Of the 36 functions written, 34 match:
// - UpdateHelis is 32 bytes longer: the original vectorises the y/z part of the distance to the player (NEON vsub
//   d16) in the removal check, and selects the model to test (488/497) with branches where ours uses an it-block.
// - PreRender is the same size; the temporary CVector(0, 3.5, -0.3) and offsetVec sit in each other's stack slots.
// Not written yet: ProcessControl (line 173) and SearchLightCone (line 1276).
#include "Heli.h"
#include "WaterLevel.h"
#include "../Animation/AnimManager.h"
#include "../Audio/AEVehicleAudioEntity.h"
#include "../Collision/Collision.h"
#include "../Core/Pools.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Core/ropes.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/population.h"
#include "../Renderer/Shadows.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/weather.h"
#include "../Renderer/windmodifiers.h"
#include "../Renderer/zonecull.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskEmergencyServices.h"
#include "../Task/TaskGoTo.h"
#include "../Weapons/explosion.h"
#include "../Control/carctrl.h"
#include "../Control/darkel.h"
#include "../Core/Camera.h"
#include "../Core/Clock.h"
#include "../Core/Fire.h"
#include "../Core/General.h"
#include "../Core/Pad.h"
#include "../Core/Stats.h"
#include "../Core/Game.h"
#include "../Core/Wanted.h"
#include "../Core/Timer.h"
#include "../Effects/fxManager.h"
#include "../FrontEnd/HID.h"
#include "../FrontEnd/MobileSettings.h"
#include "../Effects/fxSystem.h"
#include "../Maths/Maths.h"

CHeli *CHeli::pHelis[2];
HeliSearchLight CHeli::HeliSearchLights[4];
UInt32 CHeli::NumberOfSearchLights;
UInt32 CHeli::TestForNewRandomHelisTimer;
bool CHeli::bHeliControlsCheat;
CVector CAutomobile::vecHunterGunPos(0.0f, 4.8f, -1.3f);
bool CHeli::bPoliceHelisAllowed = true;

CHeli::CHeli(int MI, UInt8 CreatedBy)
    : CAutomobile(MI, CreatedBy, true)
{
    m_vehicleType = VEHICLE_TYPE_HELI;

    m_fYawControl = m_fPitchControl = m_fRollControl = m_fThrottleControl = 0.0f;
    m_fEngineSpeed = m_fMainRotorAngle = m_fRearRotorAngle = 0.0f;

    m_LowestFlightHeight = 10.0f;
    m_DesiredHeight = 10.0f;
    m_MinHeightAboveTerrain = 10.0f;
    m_FlightDirection = 0.0f;

    m_nHeliFlags.bStopFlyingForAWhile = false;
    m_nHeliFlags.bUseSearchLightOnTarget = false;
    m_LightBrightness = 0.0f;

    m_nPhysicalFlags.bFlyer = true;

    if (MI == 425)
    {
        Damage.SetDoorStatus(FRONT_LEFT_DOOR, 0);
        Door[FRONT_LEFT_DOOR].Init(PI * 0.3f, 0.0f, 3, 1, 16);
    }

    m_nSwatOnBoard = 4;

    for (int32 i = 0; i < 4; i++)
        m_SwatRopeActive[i] = false;

    m_LastSearchLightSample = CTimer::GetTimeInMilliseconds();

    for (int32 i = 0; i < 6; i++)
        m_OldSearchLightX[i] = m_OldSearchLightY[i] = 0.0f;

    m_LastTimeSearchLightWasTooFarAwayToShoot = 0;
    m_nNextTalkTimer = CTimer::GetTimeInMilliseconds();

    m_nVehicleFlags.bNeverUseSmallerRemovalRange = true;

    AutoPilot.TargetReachedDist = 10;

    m_GunflashFxPtrs = NULL;
    m_FiringRateMultiplier = 16;

    m_bStopFlyingForAWhile = false;

    m_bSearchLightOn = false;

    m_crashAndBurnTurnSpeed = CGeneral::GetRandomNumberInRange(2.0f, 8.0f);
}

CHeli::~CHeli()
{
    if (m_GunflashFxPtrs)
    {
        for (int32 i = 0; i < GetPlaneNumGuns(); i++)
        {
            if (m_GunflashFxPtrs[i])
            {
                m_GunflashFxPtrs[i]->Kill();
                g_fxMan.DestroyFxSystem(m_GunflashFxPtrs[i]);
            }
        }

        delete[] m_GunflashFxPtrs;
        m_GunflashFxPtrs = NULL;
    }

    m_VehicleAudioEntity.Terminate();
}

void CHeli::ProcessControlInputs(uint8 CtrlNum)
{
    CPad *pPad = CPad::GetPad(CtrlNum);

    if (CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD)
    {
        m_fThrottleControl = 0.0f;

        if (CHID::IsPressed(HID_MAPPING_FLIGHT_ASCEND, NULL) == true)
            m_fThrottleControl = 1.0f;

        if (CHID::IsPressed(HID_MAPPING_FLIGHT_DESCEND, NULL) == true)
            m_fThrottleControl = -1.0f;

        if (CHID::IsPressed(HID_MAPPING_FLIGHT_ASCEND, NULL) == true &&
            CHID::IsPressed(HID_MAPPING_FLIGHT_DESCEND, NULL) == true)
            m_fThrottleControl = 0.0f;
    }
    else
    {
        m_fThrottleControl = (pPad->GetAccelerate() - pPad->GetBrake()) / 255.0f;
    }

    m_fRollControl = -pPad->GetSteeringLeftRight() / 128.0f;
    m_fPitchControl = pPad->GetSteeringUpDown() / 128.0f;

    if (CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD)
    {
        float fPitch = 0.0f;

        if (CHID::IsPressed(HID_MAPPING_ACCELERATE, &fPitch) == true)
            m_fPitchControl = fPitch;

        if (CHID::IsPressed(HID_MAPPING_BRAKE, &fPitch) == true)
            m_fPitchControl = -fPitch;

        if (CHID::IsPressed(HID_MAPPING_ACCELERATE, NULL) == true && CHID::IsPressed(HID_MAPPING_BRAKE, NULL) == true)
            m_fPitchControl = 0.0f;

        CHID::IsPressed(HID_MAPPING_VEHICLE_STEER_X, &m_fRollControl);

        m_fPitchControl = -m_fPitchControl;
        m_fRollControl = -m_fRollControl;
    }

    m_fPitchControl = CMaths::Max(CMaths::Min(m_fPitchControl, 1.0f), -1.0f);
    m_fRollControl = CMaths::Max(CMaths::Min(m_fRollControl, 1.0f), -1.0f);

    if (CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD)
    {
        float fStickX = pPad->GetAmountMouseMoved().x * 0.15f;

        if (CHID::IsPressed(HID_MAPPING_FLIGHT_ALT_LEFT, NULL))
            fStickX = -1.0f;

        if (CHID::IsPressed(HID_MAPPING_FLIGHT_ALT_RIGHT, NULL))
            fStickX = 1.0f;

        float fSensitivityX = MobileSettings::Get(MS_MouseSensitivityX) / 100.0f * 0.5f + 0.5f;
        m_fYawControl = fStickX * fSensitivityX;
    }
    else
    {
        m_fYawControl = 0.0f;

        if (pPad->GetTurretLeft() == true && pPad->GetTurretRight() == true)
            m_fYawControl = 0.0f;
        else if (pPad->GetTurretLeft() == true)
            m_fYawControl = -1.0f;
        else if (pPad->GetTurretRight() == true)
            m_fYawControl = 1.0f;
    }

    if (pPad->GetHorn(true) == true && GetMatrix().GetUp().z > 0.0f)
    {
        m_fYawControl = 0.0f;

        CVector vecTemp = CrossProduct(CVector(0.0f, 0.0f, 1.0f), GetMatrix().GetRight());
        vecTemp.Normalise();
        m_fPitchControl = (((DotProduct(m_vecMoveSpeed, vecTemp) * pFlyingHandling->fPitchStabilise) > 2.0f
                                ? 2.0f
                                : (DotProduct(m_vecMoveSpeed, vecTemp) * pFlyingHandling->fPitchStabilise)) < -2.0f
                               ? -2.0f
                               : ((DotProduct(m_vecMoveSpeed, vecTemp) * pFlyingHandling->fPitchStabilise) > 2.0f
                                      ? 2.0f
                                      : (DotProduct(m_vecMoveSpeed, vecTemp) * pFlyingHandling->fPitchStabilise)));

        vecTemp = CrossProduct(GetMatrix().GetForward(), CVector(0.0f, 0.0f, 1.0f));
        vecTemp.Normalise();
        m_fRollControl = (((DotProduct(m_vecMoveSpeed, vecTemp) * pFlyingHandling->fRollStabilise) > 2.0f
                               ? 2.0f
                               : (DotProduct(m_vecMoveSpeed, vecTemp) * pFlyingHandling->fRollStabilise)) < -2.0f
                              ? -2.0f
                              : ((DotProduct(m_vecMoveSpeed, vecTemp) * pFlyingHandling->fRollStabilise) > 2.0f
                                     ? 2.0f
                                     : (DotProduct(m_vecMoveSpeed, vecTemp) * pFlyingHandling->fRollStabilise)));
    }

    SetIsHandbrakeOn(false);
    SetBrakePedal(1.0f);
    SetSteerAngle(0.0f);
    SetGasPedal(0.0f);

    if (pPad->DisablePlayerControls)
    {
        FindPlayerPed(-1)->KeepAreaAroundPlayerClear();

        float Speed = m_vecMoveSpeed.Magnitude();

        if (Speed > 0.28f)
        {
            SetMoveSpeed(m_vecMoveSpeed * (0.28f / Speed));
        }
    }

    if (m_nHealth < 250.0f)
    {
        m_fThrottleControl = -0.1f;
        m_fYawControl += 0.5f;
    }
}

void CHeli::ProcessFlyingCarStuff()
{
    bool bDoRotorWooop = false;

    if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PHYSICS || GetStatus() == 8)
    {
        if (m_aWheelAngularVelocity[1] < 0.22f && !m_nPhysicalFlags.bIsInWater)
        {
            if (GetModelIndex() == 501 || GetModelIndex() == 465)
                m_aWheelAngularVelocity[1] += 0.003f;
            else
                m_aWheelAngularVelocity[1] += 0.001f;
        }

        if (m_aWheelAngularVelocity[1] > 0.15f)
        {
            bool bSittingOnWater = false;
            if (m_nPhysicalFlags.bForceFullWaterCheck && (GetModelIndex() == 447 || GetModelIndex() == 417))
                bSittingOnWater = true;

            if (m_nVehicleFlags.bIsRCVehicle)
            {
                FlyingControl(FLIGHTMODEL_RCHELI, m_fYawControl, m_fPitchControl, m_fRollControl, m_fThrottleControl);
            }
            else if (!(nNoOfContactWheels > 3 || bSittingOnWater) || m_fThrottleControl > 0.0f ||
                     CMaths::Abs(m_vecMoveSpeed.x) > 0.02f || CMaths::Abs(m_vecMoveSpeed.y) > 0.02f ||
                     CMaths::Abs(m_vecMoveSpeed.z) > 0.02f)
            {
                FlyingControl(FLIGHTMODEL_HELI, m_fYawControl, m_fPitchControl, m_fRollControl, m_fThrottleControl);
            }
        }

        if (m_aWheelAngularVelocity[1] > 0.15f * 0.1f && m_aCarNodes[12])
        {
            float fRotorRadius;
            CMatrix matRotor;
            matRotor.Attach(RwFrameGetMatrix(m_aCarNodes[12]), false);

            RpAtomic *pRotorAtomic = NULL;
            RpAtomic **ppAtomicData = &pRotorAtomic;
            RwFrameForAllObjects(m_aCarNodes[12], GetCurrentAtomicObjectCB, ppAtomicData);
            if (pRotorAtomic)
            {
                fRotorRadius = RpAtomicGetBoundingSphere(pRotorAtomic)->radius;

                if (fRotorRadius > 0.1f)
                {
                    float fRotorImpactMult = 1.0f;
                    if (GetModelIndex() == 465 || GetModelIndex() == 501)
                        fRotorImpactMult = 0.9f;
                    else if (GetModelIndex() == 447 || GetModelIndex() == 469)
                        fRotorImpactMult = 0.8f;
                    else if (GetModelIndex() == 425)
                        fRotorImpactMult = 0.5f;

                    if (GetStatus() == STATUS_PLAYER || GetStatus() == 8)
                    {
                        DoBladeCollision(matRotor.GetTranslate(), GetMatrix(), -3, fRotorRadius, fRotorImpactMult);
                    }
                }
            }

            if ((GetStatus() == STATUS_PHYSICS || GetStatus() == STATUS_PLAYER) &&
                m_aWheelAngularVelocity[1] > 0.15f * 0.05f)
                CWindModifiers::RegisterOne(GetPosition(), 1, CMaths::Min(m_aWheelAngularVelocity[1] / 0.15f, 1.0f));
            else if (GetStatus() == STATUS_SIMPLE)
                CWindModifiers::RegisterOne(GetPosition(), 1, 1.0f);
        }

        if (GetModelIndex() != 465 && GetModelIndex() != 501 && m_aWheelAngularVelocity[1] < 0.154f &&
            m_aWheelAngularVelocity[1] > 0.0044f)
            bDoRotorWooop = true;
    }
    else if (pHandling->mFlags & 0x2000000)
    {
        m_nVehicleFlags.bEngineOn = false;

        if (m_aWheelAngularVelocity[1] > CTimer::GetTimeStep() * 0.00055f)
        {
            m_aWheelAngularVelocity[1] -= CTimer::GetTimeStep() * 0.00055f;
            m_nNoOfStaticFrames = 0;
        }
        else
        {
            m_aWheelAngularVelocity[1] = 0.0f;
        }

        if (GetModelIndex() != 465 && GetModelIndex() != 501 && m_aWheelAngularVelocity[1] < 0.154f &&
            m_aWheelAngularVelocity[1] > 0.0044f)
            bDoRotorWooop = true;
    }

    if (bDoRotorWooop && m_aCarNodes[12])
    {
        float fMag;
        CVector vecCameraOffset = TheCamera.GetPosition() - GetPosition();

        if (vecCameraOffset.MagnitudeSqr() < 400.0f && CMaths::Abs(PropRotate - m_aWheelPitchAngles[1]) > 0.5235988f)
        {
            CMatrix rotorMat, tempMat;
            rotorMat.Attach(RwFrameGetMatrix(m_aCarNodes[12]), false);

            CVector vecRotorRight = rotorMat.GetRight();
            vecRotorRight = Multiply3x3(GetMatrix(), vecRotorRight);

            fMag = CMaths::Sqrt(vecCameraOffset.MagnitudeSqr());
            vecCameraOffset /= CMaths::Max(fMag, 0.01f);

            if (CMaths::Abs(DotProduct(vecCameraOffset, vecRotorRight)) > 0.95f)
            {
                m_VehicleAudioEntity.AddAudioEvent(94, 0.0f);
                PropRotate = m_aWheelPitchAngles[1];
            }
        }
    }
}

void CHeli::PreRender()
{
    CVehicle::PreRender();

    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
    CMatrix matrix;
    CVector posn;

    if (m_bSearchLightOn && m_LightBrightness > 0.0f && CClock::GetIsTimeInRange(19, 6) == true)
    {
        CVector offsetVec = GetMatrix() * CVector(0.0f, 3.5f, -0.3f);
        AddHeliSearchLight(offsetVec, CVector(m_SearchLightX, m_SearchLightY, m_SearchLightZ), 20.0f, m_LightBrightness,
                           (u_native)this + 11, true, true);
    }

    CColModel &colModel = GetColModel();

    if (m_nVehicleFlags.bVehicleColProcessed)
    {
        DoBurstAndSoftGroundRatios();

        for (int32 i = 0; i < 4; i++)
        {
            float ratio = 1.0f - m_fSuspensionLength[i] / m_fLineLength[i];
            ratio = (m_aWheelRatios[i] - ratio) / (1.0f - ratio);

            pModelInfo->GetWheelPosn(i, posn, true);
            float fHeight = posn.z + pHandling->fSuspensionUpperLimit;

            if (ratio > 0.0f)
                fHeight -= ratio * m_fSuspensionLength[i];

            if (fHeight > m_aWheelSuspensionHeights[i] ||
                (m_nPhysicalFlags.bUsingSpecialColModel && (hFlagsLocal & 0x20000)))
                m_aWheelSuspensionHeights[i] = fHeight;
            else
                m_aWheelSuspensionHeights[i] += (fHeight - m_aWheelSuspensionHeights[i]) * 0.75f;
        }
    }

    int nWheelOptions = 1;
    UpdateWheelMatrix(4, nWheelOptions);
    UpdateWheelMatrix(7, nWheelOptions);
    UpdateWheelMatrix(2, nWheelOptions);
    UpdateWheelMatrix(5, nWheelOptions);

    if (GetModelIndex() != 465 && GetModelIndex() != 501)
    {
        DoHeliDustEffect(1.0f, 1.0f);
    }

    const float EXTRA_HELI_ROTOR_SPIN_SPEED_MULT = 1.66f;
    float fRotorSpeed;
    if (GetModelIndex() == 469 || GetModelIndex() == 487 || GetModelIndex() == 488 || GetModelIndex() == 497 ||
        GetModelIndex() == 447)
        fRotorSpeed = m_aWheelAngularVelocity[1] * EXTRA_HELI_ROTOR_SPIN_SPEED_MULT;
    else
        fRotorSpeed = m_aWheelAngularVelocity[1];

    m_fMainRotorAngle -= fRotorSpeed * CTimer::GetTimeStep();
    while (m_fMainRotorAngle < -2.0f * PI)
        m_fMainRotorAngle += 2.0f * PI;

    m_fRearRotorAngle -= CTimer::GetTimeStep() * (m_aWheelAngularVelocity[1] * (GetModelIndex() == 417 ? 2.0f : 2.3f));
    while (m_fRearRotorAngle > 2.0f * PI)
        m_fRearRotorAngle -= 2.0f * PI;

    if (m_aCarNodes[12])
    {
        matrix.Attach(RwFrameGetMatrix(m_aCarNodes[12]), false);
        posn = matrix.GetTranslate();
        matrix.SetRotateZ(m_fMainRotorAngle);
        matrix.Translate(posn);
        matrix.UpdateRW();
    }

    if (m_aCarNodes[13])
    {
        matrix.Attach(RwFrameGetMatrix(m_aCarNodes[13]), false);
        posn = matrix.GetTranslate();
        matrix.SetRotateZ(m_fMainRotorAngle);
        matrix.Translate(posn);
        matrix.UpdateRW();
    }

    if (m_aCarNodes[14])
    {
        matrix.Attach(RwFrameGetMatrix(m_aCarNodes[14]), false);
        posn = matrix.GetTranslate();
        matrix.SetRotateX(m_fRearRotorAngle);
        matrix.Translate(posn);
        matrix.UpdateRW();
    }

    if (m_aCarNodes[15])
    {
        matrix.Attach(RwFrameGetMatrix(m_aCarNodes[15]), false);
        posn = matrix.GetTranslate();
        matrix.SetRotateX(m_fRearRotorAngle);
        matrix.Translate(posn);
        matrix.UpdateRW();
    }

    CShadows::StoreShadowForVehicle(this, VEHICLE_SHADOW_HELI);
}

void CHeli::Render()
{
    gVehicleDistanceFromCamera *= 0.6f;

    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
    DontUseSmallerRemovalRange = CTimer::GetTimeInMilliseconds() + 3000;

    pModelInfo->SetVehicleColour(m_colour1, m_colour2, m_colour3, m_colour4);

    const int ROTOR_MOVING_MAX_ALPHA = 255;

    {
        int32 alpha1 = ROTOR_MOVING_MAX_ALPHA, alpha2 = 0;
        RpAtomic *pRotorAtomic = NULL;
        RpAtomic **ppAtomicData = &pRotorAtomic;

        if (m_aCarNodes[12])
        {
            RwFrameForAllObjects(m_aCarNodes[12], GetCurrentAtomicObjectCB, ppAtomicData);
            if (pRotorAtomic)
                SetComponentAtomicAlpha(pRotorAtomic, alpha1);
        }

        pRotorAtomic = NULL;
        if (m_aCarNodes[14])
        {
            RwFrameForAllObjects(m_aCarNodes[14], GetCurrentAtomicObjectCB, ppAtomicData);
            if (pRotorAtomic)
                SetComponentAtomicAlpha(pRotorAtomic, alpha1);
        }

        pRotorAtomic = NULL;
        if (m_aCarNodes[13])
        {
            RwFrameForAllObjects(m_aCarNodes[13], GetCurrentAtomicObjectCB, ppAtomicData);
            if (pRotorAtomic)
                SetComponentAtomicAlpha(pRotorAtomic, alpha2);
        }

        pRotorAtomic = NULL;
        if (m_aCarNodes[15])
        {
            RwFrameForAllObjects(m_aCarNodes[15], GetCurrentAtomicObjectCB, ppAtomicData);
            if (pRotorAtomic)
                SetComponentAtomicAlpha(pRotorAtomic, alpha2);
        }
    }

    CEntity::Render();
}

void CHeli::Fix()
{
    Damage.ResetDamageStatus();
    m_nVehicleFlags.bIsDamaged = false;
}

void CHeli::SetupDamageAfterLoad()
{
    m_nVehicleFlags.bIsDamaged = false;
}

void CHeli::InitHelis()
{
    int32 C;

    for (C = 0; C < 2; C++)
    {
        pHelis[C] = NULL;

        HeliSearchLights[C].vecSourcePosition.Set(0.0f, 0.0f, 0.0f);
        HeliSearchLights[C].vecTargetPosition.Set(0.0f, 0.0f, 0.0f);
        HeliSearchLights[C].radius = 0.0f;
        HeliSearchLights[C].brightness = 0.0f;
    }

    NumberOfSearchLights = 0;
    bPoliceHelisAllowed = true;
}

float fRotRamp = 1.03f;

void CHeli::UpdateHelis()
{
    Int32 NumRandomHelis, ReqNumHelis, Allowed;
    CHeli *pNewHeli;
    bool bWeHaveAPoliceHeli;

    NumberOfSearchLights = 0;

    ReqNumHelis = FindPlayerWanted(-1)->NumOfHelisRequired();

    NumRandomHelis = 0;
    bWeHaveAPoliceHeli = false;
    for (Int32 C = 0; C < 2; C++)
    {
        if (pHelis[C])
        {
            NumRandomHelis++;
            if (pHelis[C]->GetModelIndex() == 497 && !pHelis[C]->m_nPhysicalFlags.bRenderScorched &&
                !pHelis[C]->m_nVehicleFlags.bIsDrowning)
            {
                bWeHaveAPoliceHeli = true;
            }
        }
    }

    if (CCullZones::PlayerNoRain() || CGame::currArea != AREA_MAIN_MAP)
        ReqNumHelis = 0;

    if (!bPoliceHelisAllowed)
        ReqNumHelis = 0;

    if (IsSandStorm(CWeather::OldWeatherType) || IsSandStorm(CWeather::NewWeatherType))
        ReqNumHelis = 0;

    bool bCreateNewsHeli = bWeHaveAPoliceHeli;
    for (Int32 C = 0; C < 2; C++)
    {
        if (pHelis[C] && pHelis[C]->GetModelIndex() == 488)
            bCreateNewsHeli = false;
    }

    if (!CWanted::bUseNewsHeliInAdditionToPolice)
        bCreateNewsHeli = false;

    if (CStreaming::HasModelLoaded(bCreateNewsHeli ? 488 : 497) &&
        CTimer::GetTimeInMilliseconds() > TestForNewRandomHelisTimer)
    {
        TestForNewRandomHelisTimer = CTimer::GetTimeInMilliseconds() + 15000;

        if (NumRandomHelis < ReqNumHelis)
        {
            pNewHeli = GenerateHeli(FindPlayerPed(-1), bCreateNewsHeli);

            if (pHelis[0] == NULL)
            {
                pHelis[0] = pNewHeli;
                pHelis[0]->RegisterReference((CEntity **)&pHelis[0]);
            }
            else if (pHelis[1] == NULL)
            {
                pHelis[1] = pNewHeli;
                pHelis[1]->RegisterReference((CEntity **)&pHelis[1]);
            }
        }
    }

    for (int32 C = 0; C < 2; C++)
    {
        if (pHelis[C])
        {
            if (pHelis[C]->m_nPhysicalFlags.bRenderScorched || pHelis[C]->m_nVehicleFlags.bIsDrowning)
            {
                pHelis[C]->AutoPilot.Mission = 42;
                pHelis[C] = NULL;
            }
            else if (pHelis[C]->AutoPilot.Mission == 42 &&
                     CMaths::Abs((FindPlayerCoors(-1) - pHelis[C]->GetPosition()).Magnitude()) > 170.0f)
            {
                CWorld::Remove(pHelis[C]);
                delete pHelis[C];
                pHelis[C] = NULL;
            }
        }
    }

    for (int32 C = 0; C < 2; C++)
    {
        if (pHelis[C] && pHelis[C]->AutoPilot.Mission != 42)
        {
            if (ReqNumHelis > 0)
            {
                ReqNumHelis--;
            }
            else
            {
                pHelis[C]->AutoPilot.Mission = 42;
                pHelis[C]->m_MinHeightAboveTerrain = pHelis[C]->m_LowestFlightHeight = 100.0f;
            }
        }
    }
}

void CHeli::AddHeliSearchLight(const CVector &vecSource, const CVector &vecDest, const float radius,
                               const float brightness, UInt32 UniqueID, bool8 clipIfColliding, bool8 bRenderGroundLight)
{
    HeliSearchLights[NumberOfSearchLights].vecSourcePosition.Set(vecSource.x, vecSource.y, vecSource.z);
    HeliSearchLights[NumberOfSearchLights].vecTargetPosition.Set(vecDest.x, vecDest.y, vecDest.z);
    HeliSearchLights[NumberOfSearchLights].radius = radius;
    HeliSearchLights[NumberOfSearchLights].brightness = brightness;
    HeliSearchLights[NumberOfSearchLights].UniqueID = UniqueID;
    HeliSearchLights[NumberOfSearchLights].ClipIfColliding = clipIfColliding;
    HeliSearchLights[NumberOfSearchLights].bRenderGroundLight = bRenderGroundLight;

    NumberOfSearchLights++;
}

void CHeli::RenderAllHeliSearchLights()
{
    UInt8 loop;
    float normalX, normalY, normalZ;

    for (loop = 0; loop < NumberOfSearchLights; loop++)
    {
        SearchLightCone(HeliSearchLights[loop].UniqueID, HeliSearchLights[loop].vecSourcePosition,
                        HeliSearchLights[loop].vecTargetPosition, HeliSearchLights[loop].radius,
                        HeliSearchLights[loop].brightness, false, HeliSearchLights[loop].bRenderGroundLight,
                        &HeliSearchLights[loop].vecEllipseCentre, &HeliSearchLights[loop].vecEllipseForward,
                        &HeliSearchLights[loop].vecEllipseSide, false, 0.05f, normalX, normalY, normalZ);
    }
}

CHeli *CHeli::GenerateHeli(CPed *pTargetPed, bool bNewsHeli)
{
    CHeli *pNewHeli;
    CVector Coors;
    float Angle;
    Int8 PotentialHeliNumber;

    if (bNewsHeli)
        pNewHeli = new CHeli(488, 4);
    else
        pNewHeli = new CHeli(497, 4);

    Coors = pTargetPed->GetPosition();

    Angle = (CGeneral::GetRandomNumber() & 255) * (6.28f / 256.0f);
    Coors.x += CMaths::Cos(Angle) * 250.0f;
    Coors.y += CMaths::Sin(Angle) * 250.0f;

    if (Coors.x < -3000.0f || Coors.x > 3000.0f || Coors.y < -3000.0f || Coors.y > 3000.0f)
    {
        Angle += PI;
        Coors = pTargetPed->GetPosition();
        Coors.x += CMaths::Cos(Angle) * 250.0f;
        Coors.y += CMaths::Sin(Angle) * 250.0f;
    }

    Coors.z += 50.0f;

    if ((Coors - CVector(-2322.0f, -1653.0f, 0.0f)).Magnitude2D() < 350.0f)
    {
        Coors = pTargetPed->GetPosition();
        Coors.z = CMaths::Max(Coors.z + 200.0f, 560.0f);
    }

    Coors.z = CMaths::Max(Coors.z, CWorld::FindGroundZForCoord(Coors.x, Coors.y) + 20.0f);
    pNewHeli->GetMatrix().SetTranslate(Coors);

    pNewHeli->SetStatus(STATUS_PHYSICS);
    pNewHeli->m_nVehicleFlags.bIsLocked = true;

    if (bNewsHeli)
    {
        pNewHeli->AutoPilot.Mission = 41;
        pNewHeli->AutoPilot.pTargetEntity = FindPlayerPed(-1);
        pNewHeli->AutoPilot.CruiseSpeed = 35;
    }
    else
    {
        pNewHeli->AutoPilot.Mission = 40;
        pNewHeli->AutoPilot.CruiseSpeed = 70;
    }

    pNewHeli->m_LowestFlightHeight = 20.0f;
    pNewHeli->m_MinHeightAboveTerrain = 12.0f;
    pNewHeli->AutoPilot.pTargetEntity = pTargetPed;

    if (bNewsHeli)
    {
        pNewHeli->m_LowestFlightHeight = 30.0f;
        pNewHeli->m_MinHeightAboveTerrain = 27.0f;
    }

    pNewHeli->m_aWheelAngularVelocity[1] = 0.165f;

    pNewHeli->SetMatrixForOrientation(Angle + PI);

    CWorld::Add(pNewHeli);
    pNewHeli->SetUpDriver(-1, false, false);

    return pNewHeli;
}

bool CHeli::TestSniperCollision(CVector *pStartCoors, CVector *pEndCoors)
{
    float DistZ, LineDist;
    bool bRetVal = false;

    if ((*pEndCoors - *pStartCoors).z < (*pEndCoors - *pStartCoors).Magnitude() * 0.5f)
    {
        for (int32 C = 0; C < 2; C++)
        {
            if (pHelis[C] && !pHelis[C]->m_nPhysicalFlags.bNotDamagedByBullets)
            {
                CVector Pos = pHelis[C]->GetMatrix() * CVector(-0.43f, 1.49f, 1.5f);

                if (CCollision::DistToLine(pStartCoors, pEndCoors, &Pos) < 0.8f)
                {
                    pHelis[C]->ZRotSpeed = CGeneral::GetRandomTrueFalse() * 0.1f - 0.05f;
                    pHelis[C]->BlowUpCar(FindPlayerPed(-1), false);
                    pHelis[C]->m_nSwatOnBoard = 0;
                    bRetVal = true;
                }
            }
        }
    }

    return bRetVal;
}

void CHeli::Pre_SearchLightCone()
{
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)NULL);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);

    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void *)rwSHADEMODEGOURAUD);

    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, (void *)rwALPHATESTFUNCTIONGREATEREQUAL);
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)0);
}

void CHeli::Post_SearchLightCone()
{
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLBACK);

    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTION, (void *)rwALPHATESTFUNCTIONGREATER);
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)2);
}

bool CHeli::SendDownSwat()
{
    CVector TargetPedCoors = AutoPilot.pTargetEntity->GetPosition();

    if (m_nSwatOnBoard == 0)
        return false;

    if (m_nPhysicalFlags.bIsInWater || !CStreaming::HasModelLoaded(285))
        return false;

    if (CGeneral::GetRandomNumber() & 127)
        return false;

    if ((GetPosition() - TargetPedCoors).Magnitude() > 50.0f)
        return false;

    if (m_vecMoveSpeed.Magnitude() > 0.1f)
        return false;

    CPed *pPed;
    CVector vecHeliPosition;

    CMatrix Matrix(GetMatrix());

    vecHeliPosition = Multiply3x3(Matrix, FindSwatPositionRelativeToHeli(m_nSwatOnBoard - 1));
    vecHeliPosition += GetPosition();

    float TempZ = CWorld::FindGroundZFor3DCoord(vecHeliPosition.x, vecHeliPosition.y, vecHeliPosition.z, NULL, NULL);

    if (CMaths::Abs(TargetPedCoors.z - TempZ) < 2.5f)
    {
        float WaterZ;

        if (!CWaterLevel::GetWaterLevelNoWaves(vecHeliPosition.x, vecHeliPosition.y, vecHeliPosition.z, &WaterZ, NULL,
                                               NULL) ||
            WaterZ < TempZ)
        {
            if (CRopes::RegisterRope((u_native)this + m_nSwatOnBoard - 1, 8, vecHeliPosition, false, 0, false, NULL,
                                     20000) >= 0)
            {
                pPed = CPopulation::AddPed(PEDTYPE_COP, 3, vecHeliPosition, true);

                CTaskComplexSequence *pTask = new CTaskComplexSequence();
                pTask->AddTask(new CTaskComplexUseSwatRope((u_native)this + m_nSwatOnBoard - 1, this));
                pTask->AddTask(new CTaskComplexWanderCop(PEDMOVE_WALK, CGeneral::GetRandomNumberInRange(0, 8)));
                pPed->GetPedIntelligence()->AddTaskPrimary(pTask, false);

                pPed->SetUsesCollision(false);

                m_nSwatOnBoard--;
                m_SwatRopeActive[m_nSwatOnBoard] = 170;

                CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, (AnimationId)152, 4.0f);

                return true;
            }
        }
    }

    return false;
}

CVector CHeli::FindSwatPositionRelativeToHeli(Int32 SwatNumber)
{
    switch (SwatNumber)
    {
    case 0:
        return CVector(-1.2f, -1.0f, -0.5f);
    case 1:
        return CVector(1.2f, -1.0f, -0.5f);
    case 2:
        return CVector(-1.2f, 1.0f, -0.5f);
    case 3:
        return CVector(1.2f, 1.0f, -0.5f);
    }

    return CVector(0.0f, 0.0f, 0.0f);
}

void CHeli::BlowUpCar(CEntity *pCulprit, Bool8 bInACutscene)
{
    if (!m_nVehicleFlags.bCanBeDamaged)
        return;

    if (GetStatus() != STATUS_PLAYER && AutoPilot.Mission != 58 && GetModelIndex() != 465 && GetModelIndex() != 501)
    {
        AutoPilot.Mission = 58;
        m_nHealth = 0.0f;
        return;
    }

    if (pCulprit == FindPlayerPed(-1) || pCulprit == FindPlayerVehicle(-1, false))
    {
        CWorld::Players[CWorld::PlayerInFocus].HavocCaused += 20;
        CWorld::Players[CWorld::PlayerInFocus].CurrentChaseValue += 10.0f;
        CStats::IncrementStat(125, CGeneral::GetRandomNumber() % 6000 + 4000);
    }

    if (GetModelIndex() == 488)
    {
        CWanted::bUseNewsHeliInAdditionToPolice = false;
    }

    if (GetStatus() == STATUS_PLAYER)
    {
        m_nFlags.bUsesCollision = false;
        m_nFlags.bIsVisible = false;
        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    }

    SetStatus(STATUS_WRECKED);
    m_nPhysicalFlags.bRenderScorched = true;
    m_nTimeOfDeath = CTimer::GetTimeInMilliseconds();

    CVisibilityPlugins::SetClumpForAllAtomicsFlag((RpClump *)m_pRwObject, 0x4000);

    Damage.FuckCarCompletely(false);

    if (m_nModelIndex != 465 && m_nModelIndex != 501)
    {
        SetBumperDamage((ePanels)5, false);
        SetBumperDamage((ePanels)6, false);

        SetDoorDamage(BONNET, false);
        SetDoorDamage(BOOT, false);

        SetDoorDamage(FRONT_LEFT_DOOR, false);
        SetDoorDamage(FRONT_RIGHT_DOOR, false);
        SetDoorDamage(REAR_LEFT_DOOR, false);
        SetDoorDamage(REAR_RIGHT_DOOR, false);

        SpawnFlyingComponent(5, 1);

        RpAtomic *pCurrentAtomic = NULL;
        RpAtomic **ppAtomicData = &pCurrentAtomic;

        RwFrameForAllObjects(m_aCarNodes[5], GetCurrentAtomicObjectCB, ppAtomicData);
        if (pCurrentAtomic)
            RpAtomicSetFlags(pCurrentAtomic, 0);
    }

    m_nHealth = 0.0f;
    DelayedExplosion = 0;
    BombOnBoard = 0;

    TheCamera.CamShake(0.4f, GetPosition().x, GetPosition().y, GetPosition().z);

    KillPedsInVehicle();

    m_nVehicleFlags.bEngineOn = false;
    OverrideLights = 0;
    m_nVehicleFlags.bLightsOn = false;
    m_nVehicleFlags.bSirenOrAlarm = false;
    m_nAutomobileFlags.bTaxiLight = false;

    if (m_nVehicleFlags.bIsAmbulanceOnDuty)
    {
        m_nVehicleFlags.bIsAmbulanceOnDuty = false;
        CCarCtrl::NumAmbulancesOnDuty--;
    }

    if (m_nVehicleFlags.bIsFireTruckOnDuty)
    {
        m_nVehicleFlags.bIsFireTruckOnDuty = false;
        CCarCtrl::NumFireTrucksOnDuty--;
    }

    ChangeLawEnforcerState(false);

    gFireManager.StartFire(this, pCulprit, 0.8f, true, 7000, 0);

    CDarkel::RegisterCarBlownUpByPlayer(this, 0);

    if (m_nModelIndex == 501 || m_nModelIndex == 465)
        CExplosion::AddExplosion(this, pCulprit, EXP_TYPE_TINY, GetPosition(), 0, true, -1.0f, false);
    else
        CExplosion::AddExplosion(this, pCulprit, EXP_TYPE_HELI, GetPosition(), 0, true, -1.0f, false);
}

void CHeli::SwitchPoliceHelis(bool bSwitch)
{
    bPoliceHelisAllowed = bSwitch;
}
