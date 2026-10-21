// Doesn't match yet. Of the 36 functions written, 34 match; ProcessFlyingCarStuff (line 635) and PreRender
// (line 923) aren't written yet.
// - ProcessControlInputs is 16 bytes longer: the original converts the two steering values to float right after
//   their calls and keeps them in s22/s24 (ours keeps the ints and converts them in the touch path), and schedules
//   the roll/pitch/yaw smoothing and clamps differently.
// - DoPlaneGenerationAndRemoval is 12 bytes longer: register allocation in the plane branch (ours needs r11 and
//   reloads GenPlane_ModelIndex and the vehicle flags), and the original calls sinf before cosf there.
#include "Planes.h"
#include "Heli.h"
#include "../Collision/ColBox.h"
#include "../Collision/ColSphere.h"
#include "../Collision/Collision.h"
#include "../Control/carctrl.h"
#include "../Control/darkel.h"
#include "../Animation/CutsceneMgr.h"
#include "../Control/gamelogic.h"
#include "../Control/script.h"
#include "../Core/Camera.h"
#include "../Core/Game.h"
#include "../Core/Fire.h"
#include "../Core/Stats.h"
#include "../Core/General.h"
#include "../Core/player.h"
#include "../Core/Pad.h"
#include "../Core/Pools.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Effects/fx.h"
#include "../Effects/fxManager.h"
#include "../Effects/fxSystem.h"
#include "../Effects/fxUtils.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Event/Events.h"
#include "../FrontEnd/HID.h"
#include "../FrontEnd/MobileSettings.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/PopCycle.h"
#include "../Renderer/Streaming.h"
#include "../Renderer/weather.h"
#include "../Renderer/specialfx.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../RwStuff/handy.h"
#include "../Weapons/explosion.h"
#include "../../RWMBR/SDK/world/baclump.h"

bool CPlane::GenPlane_Active = true;
float CPlane::ANDROM_COL_ANGLE_MULT = 0.00015f;
int16 CPlane::HARRIER_NOZZLE_ROTATE_LIMIT = 5000;
int16 CPlane::HARRIER_NOZZLE_SWITCH_LIMIT = 3000;
float CPlane::PLANE_MIN_PROP_SPEED = 0.05f;
float CPlane::PLANE_STD_PROP_SPEED = 0.18f;
float CPlane::PLANE_MAX_PROP_SPEED = 0.34f;
float CPlane::PLANE_ROC_PROP_SPEED = 0.01f;

Int32 CPlane::GenPlane_Status;
Int32 CPlane::GenPlane_ModelIndex;
UInt32 CPlane::GenPlane_LastTimeGenerated;

float HARRIER_NOZZLE_ROTATERATE = 25.0f;

CVector vecRCBaronGunPos(0.0f, 0.45f, 0.0f);

CPlane::CPlane(int nModelIndex, UInt8 CreatedBy)
    : CAutomobile(nModelIndex, CreatedBy, true)
{
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(nModelIndex);

    m_vehicleType = VEHICLE_TYPE_PLANE;

    m_fYawControl = 0.0f;
    m_fPitchControl = 0.0f;
    m_fRollControl = 0.0f;
    m_fThrottleControl = 0.0f;
    m_fScriptThrottleControl = 1.0f;

    m_fEngineSpeed = 0.0f;
    m_fPropellerAngle = 0.0f;
    m_fLGearAngle = 0.0f;
    m_nStallCounter = 0;

    m_TakeOffDirection = 0.0f;
    m_FlightDirection = 0.0f;
    m_FlightDirectionAvoidingTerrain = 0.0f;
    m_LowestFlightHeight = 15.0f;
    m_DesiredHeight = 25.0f;
    m_MinHeightAboveTerrain = 20.0f;

    m_OldTilt = 0.0f;
    m_OnGroundTimer = 0;
    m_fPreviousRoll = 0.0f;

    if (GetModelIndex() != 539)
        m_nPhysicalFlags.bFlyer = true;

    ExtendedRemovalRange = 255;
    m_nVehicleFlags.bIsBig = true;

    m_nVehicleFlags.bNeverUseSmallerRemovalRange = true;

    switch (nModelIndex)
    {
    case 476:
    case 512:
    case 520:
        Damage.SetDoorStatus((eDoors)2, 0);
        Door[2].Init(PI * 0.6f, 0.0f, 0x13, 1, 0);
        break;
    case 519:
    {
        Damage.SetDoorStatus((eDoors)2, 0);
        Door[2].Init(-PI * 0.75f, 0.0f, 0x12, 1, 0);
        RwObject *pRwObject = GetFirstObject(m_aCarNodes[5]);
        pRwObject->flags = 0;
        break;
    }
    case 553:
        Damage.SetDoorStatus((eDoors)2, 0);
        Door[2].Init(-PI * 0.4f, 0.0f, 0x14, 2, 0);
        break;
    case 539:
        if (BouncingPanels[0].GetCompIndex() == -1)
            BouncingPanels[0].SetPanel(21, 1, -0.25f);
        break;
    case 513:
    {
        Damage.SetDoorStatus((eDoors)2, 0);
        Door[2].Init(PI * 0.6f, 0.0f, 0x13, 1, 0);
        RwObject *pRwObject = GetFirstObject(m_aCarNodes[7]);
        pRwObject->flags = 0;
        pRwObject = GetFirstObject(m_aCarNodes[4]);
        pRwObject->flags = 0;
        break;
    }
    }

    for (int i = 0; i < 4; i++)
    {
        CVector posn1, posn2;
        pModelInfo->GetWheelPosn(i, posn1, false);
        pModelInfo->GetWheelPosn(i, posn2, true);
        m_aWheelSuspensionHeights[i] = m_aWheelSuspensionHeights[i] - posn1.z + posn2.z;
    }

    m_nDamageControlWaveCounter = 0;
    m_GunflashFxPtrs = NULL;
    m_FiringRateMultiplier = 16;
    m_FireMissilePressedTime = 0;
    m_pLastMissileTarget = NULL;

    for (int32 i = 0; i < 4; i++)
        m_fxSysNozzle[i] = NULL;
    m_fxSysFire = NULL;

    if (GetModelIndex() == 520)
        m_nSuspensionHydraulics = HARRIER_NOZZLE_ROTATE_LIMIT;

    m_fxActive = false;
}

CPlane::~CPlane()
{
    if (m_GunflashFxPtrs)
    {
        for (int i = 0; i < GetPlaneNumGuns(); i++)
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

    for (int32 i = 0; i < 4; i++)
    {
        if (m_fxSysNozzle[i])
        {
            m_fxSysNozzle[i]->Kill();
            m_fxSysNozzle[i] = NULL;
        }
    }

    if (m_fxSysFire)
    {
        m_fxSysFire->Kill();
        m_fxSysFire = NULL;
    }

    m_VehicleAudioEntity.Terminate();
}

void CPlane::ProcessControl()
{
    if (GetStatus() == STATUS_PLAYER && (GetModelIndex() == 512 || GetModelIndex() == 513))
    {
        int32 playerId = (pDriver && pDriver->GetPedType() == 1) ? 1 : 0;
        CPad *pPad = CPad::GetPad(playerId);

        if (CHID::IsReleased((HIDMapping)102) == true)
            m_fxActive = !m_fxActive;
    }

    if (m_fxActive)
    {
        if (!m_nVehicleFlags.bEngineOn || m_nVehicleFlags.bIsDrowning || pDriver == NULL)
            m_fxActive = false;
    }

    if (GetModelIndex() == 460)
    {
        for (int i = 0; i < 4; i++)
            Damage.SetWheelStatus(i, 2);
    }

    CAutomobile::ProcessControl();

    m_VehicleAudioEntity.m_nStallCounter = m_nStallCounter;
    if (m_nStallCounter)
        m_nStallCounter = 0;

    ProcessWeapons();

    if (GetModelIndex() == 539)
    {
        for (int i = 0; i < 4; i++)
            m_aWheelState[i] = (tWheelState)0;
    }

    if (m_fxSysFire)
    {
        m_fireTime -= CTimer::GetTimeElapsedInMilliseconds();

        RwMatrix fireMat;
        m_fxSysFire->GetCompositeMatrix(&fireMat);
        RwV3d *pFirePos = &fireMat.pos;

        CVector vel = -m_vecMoveSpeed * 5.0f;

        FxPrtMult_c fxMults(0.0f, 0.0f, 0.0f, 0.2f, 1.0f, 1.0f, 0.1f);
        g_fx.m_fxSysSmokeHuge->AddParticle(pFirePos, &vel, 0.0f, &fxMults, -1.0f, 1.2f, 0.6f, false);
        g_fx.m_fxSysSmokeHuge->AddParticle(pFirePos, &vel, 0.05f, &fxMults, -1.0f, 1.2f, 0.6f, false);

        if (m_fireTime <= 0 || m_nVehicleFlags.bIsDrowning)
        {
            m_fxSysFire->Kill();
            m_fxSysFire = NULL;
        }
    }
}

void CPlane::ProcessControlInputs(uint8 CtrlNum)
{
    float fSpeed = DotProduct(m_vecMoveSpeed, GetMatrix().GetForward());
    float fRollControl = CPad::GetPad(CtrlNum)->GetSteeringLeftRight() / 128.0f;
    float fPitchControl = CPad::GetPad(CtrlNum)->GetSteeringUpDown() / 128.0f;

    if (CHID::GetInputType() == 2)
    {
        float fStickX = CPad::GetPad(CtrlNum)->GetAmountMouseMoved().x * 0.12f;
        float fStickY = CPad::GetPad(CtrlNum)->GetAmountMouseMoved().y * 0.08f;

        if (CHID::IsPressed((HIDMapping)90, NULL))
            fStickX = -1.0f;

        if (CHID::IsPressed((HIDMapping)91, NULL))
            fStickX = 1.0f;

        if (CHID::IsPressed((HIDMapping)92, NULL))
            fStickY = -1.0f;

        if (CHID::IsPressed((HIDMapping)93, NULL))
            fStickY = 1.0f;

        float fSensitivityX = MobileSettings::Get(MS_MouseSensitivityX) / 100.0f * 0.5f + 0.5f;
        float fSensitivityY = MobileSettings::Get(MS_MouseSensitivityY) / 100.0f * 0.5f + 0.5f;

        fRollControl = fStickX * fSensitivityX;
        fPitchControl = fStickY * fSensitivityY;

        if (GetModelIndex() == 513)
        {
            fRollControl *= 0.75f;
            fPitchControl *= 0.75f;
        }
    }

    m_fRollControl += (fRollControl - m_fRollControl) * (CTimer::GetTimeStep() * 0.069f);
    m_fPitchControl += (fPitchControl - m_fPitchControl) * (CTimer::GetTimeStep() * 0.069f);

    m_fRollControl = CMaths::Min(CMaths::Max(m_fRollControl, -1.0f), 1.0f);
    m_fPitchControl = MIN(MAX(m_fPitchControl, -1.0f), 1.0f);

    float fYawControl = CPad::GetPad(CtrlNum)->GetSteeringLeftRight() / 128.0f;
    if (GetModelIndex() == 539)
    {
        m_fYawControl += (fYawControl - m_fYawControl) * (CTimer::GetTimeStep() * 0.02f);
        m_fYawControl +=
            (CPad::GetPad(CtrlNum)->GetSteeringLeftRight() / 128.0f - m_fYawControl) * 0.2f * CTimer::GetTimeStep();
    }
    else
    {
        m_fYawControl += (fYawControl - m_fYawControl) * (CTimer::GetTimeStep() * 0.069f);
    }

    m_fYawControl = MIN(MAX(m_fYawControl, -1.0f), 1.0f);

    SetSteerAngle(CMaths::Max(1.0f - fSpeed, 0.1f) * (m_fYawControl * (pHandling->fSteeringLock * -PI / 180.0f)));

    if (GetModelIndex() == 539 && CPad::GetPad(CtrlNum)->GetHandBrake())
    {
        SetSteerAngle(GetSteerAngle() * 1.5f);
        m_fYawControl *= 1.5f;
    }

    if (CHID::GetInputType() == 2)
    {
        m_fThrottleControl = 0.0f;

        float fThrottle = 0.0f;

        if (CHID::IsPressed((HIDMapping)8, &fThrottle) == true)
            m_fThrottleControl = fThrottle;

        if (CHID::IsPressed((HIDMapping)6, &fThrottle) == true)
            m_fThrottleControl = -fThrottle;

        if (CHID::IsPressed((HIDMapping)8, NULL) == true && CHID::IsPressed((HIDMapping)6, NULL) == true)
            m_fThrottleControl = 0.0f;
    }
    else
    {
        m_fThrottleControl = (CPad::GetPad(CtrlNum)->GetAccelerate() - CPad::GetPad(CtrlNum)->GetBrake()) / 255.0f;
    }

    bool bToggleLandingGear = false;

    bool bGroundFound = false;
    float landlevel =
        CWorld::FindGroundZFor3DCoord(GetPosition().x, GetPosition().y, GetPosition().z, &bGroundFound, NULL);
    float fHeightFromGround = GetPosition().z - landlevel;

    if (bGroundFound && fHeightFromGround <= 30.0f)
    {
        if (!CPad::GetPad(CtrlNum)->GetAccelerate() && m_fLGearAngle == 1.0f)
            bToggleLandingGear = true;
    }
    else
    {
        if (m_fLGearAngle == 0.0f)
            bToggleLandingGear = true;
    }

    if ((CHID::IsReleased((HIDMapping)102) == true || bToggleLandingGear) && m_aWheelRatios[0] == 1.0f &&
        m_aWheelRatios[1] == 1.0f && m_aWheelRatios[2] == 1.0f && m_aWheelRatios[3] == 1.0f &&
        pFlyingHandling->fGearUpResMult < 1.0f && GetModelIndex() != 464)
    {
        if (m_fLGearAngle == 0.0f)
        {
            m_fLGearAngle += CTimer::GetTimeStep() * 0.02f;

            for (int32 i = 0; i < 4; i++)
                Damage.m_Wheel[i] = 2;
        }
        else if (m_fLGearAngle == 1.0f)
        {
            m_fLGearAngle = CTimer::GetTimeStep() * 0.02f - 1.0f;
        }
        else
        {
            m_fLGearAngle = -m_fLGearAngle;
        }
    }
    else if (m_fLGearAngle < 0.0f)
    {
        m_fLGearAngle += CTimer::GetTimeStep() * 0.02f;
        if (m_fLGearAngle >= 0.0f)
            SetGearDown();
    }
    else if (m_fLGearAngle > 0.0f && m_fLGearAngle < 1.0f)
    {
        m_fLGearAngle += CTimer::GetTimeStep() * 0.02f;
        if (m_fLGearAngle >= 1.0f)
            SetGearUp();
    }

    static int nKeyboardSuspensionDirection = 1;

    if (GetModelIndex() == 520)
    {
        if (CHID::GetInputType() == 0 || CHID::GetInputType() == 1)
        {
            if (fSpeed > 0.15f && CPad::GetPad(CtrlNum)->GetAccelerate())
            {
                m_nOldSuspensionHydraulics = m_nSuspensionHydraulics;
                m_nSuspensionHydraulics =
                    CMaths::Max(-m_nSuspensionHydraulics + HARRIER_NOZZLE_ROTATERATE * CTimer::GetTimeStep(), 0.0f);

                if (m_nSuspensionHydraulics > HARRIER_NOZZLE_ROTATE_LIMIT)
                    m_nSuspensionHydraulics = HARRIER_NOZZLE_ROTATE_LIMIT;
            }

            if (fSpeed < 0.88f && CPad::GetPad(CtrlNum)->GetBrake())
            {
                m_nOldSuspensionHydraulics = m_nSuspensionHydraulics;
                m_nSuspensionHydraulics =
                    CMaths::Max(HARRIER_NOZZLE_ROTATERATE * CTimer::GetTimeStep() + m_nSuspensionHydraulics, 0.0f);
            }
        }
        else if (CHID::GetInputType() == 2)
        {
            m_nSuspensionHydraulics =
                ((CTimer::GetTimeStep() * (HARRIER_NOZZLE_ROTATERATE * nKeyboardSuspensionDirection) +
                  m_nSuspensionHydraulics) < 0.0f
                     ? 0.0f
                     : (CTimer::GetTimeStep() * (HARRIER_NOZZLE_ROTATERATE * nKeyboardSuspensionDirection) +
                        m_nSuspensionHydraulics)) < HARRIER_NOZZLE_ROTATE_LIMIT
                    ? ((CTimer::GetTimeStep() * (HARRIER_NOZZLE_ROTATERATE * nKeyboardSuspensionDirection) +
                        m_nSuspensionHydraulics) < 0.0f
                           ? 0.0f
                           : (CTimer::GetTimeStep() * (HARRIER_NOZZLE_ROTATERATE * nKeyboardSuspensionDirection) +
                              m_nSuspensionHydraulics))
                    : HARRIER_NOZZLE_ROTATE_LIMIT;

            if (CHID::IsReleased((HIDMapping)87) == true)
                nKeyboardSuspensionDirection *= -1.0f;
        }

        if (m_nSuspensionHydraulics > HARRIER_NOZZLE_ROTATE_LIMIT)
            m_nSuspensionHydraulics = HARRIER_NOZZLE_ROTATE_LIMIT;
    }

    SetGasPedal(0.0f);
    SetIsHandbrakeOn(false);

    if (fSpeed > 0.0f && CPad::GetPad(CtrlNum)->GetBrake())
    {
        if (fSpeed > 0.35f)
            SetBrakePedal(CPad::GetPad(CtrlNum)->GetBrake() * 0.5f / 255.0f);
        else
            SetBrakePedal(CPad::GetPad(CtrlNum)->GetBrake() / 255.0f);
    }
    else if (m_vecMoveSpeed.Magnitude() < 0.1f && CPad::GetPad(CtrlNum)->GetBrake() < 10 &&
             CPad::GetPad(CtrlNum)->GetAccelerate() < 10)
    {
        SetBrakePedal(0.5f);
    }
    else
    {
        SetBrakePedal(0.0f);
    }

    if (CPad::GetPad(CtrlNum)->DisablePlayerControls)
    {
        SetBrakePedal(1.0f);
        SetIsHandbrakeOn(true);
        SetGasPedal(0.0f);

        FindPlayerPed(-1)->KeepAreaAroundPlayerClear();

        float Speed = m_vecMoveSpeed.Magnitude();
        if (Speed > 0.28f)
            SetMoveSpeed(m_vecMoveSpeed * (0.28f / Speed));
    }
}

void CPlane::Render()
{
    DontUseSmallerRemovalRange = CTimer::GetTimeInMilliseconds() + 3000;

    CVehicle::Render();
}

void CPlane::IsAlreadyFlying()
{
    m_OnGroundTimer = CTimer::GetTimeInMilliseconds() - 20000;
}

void CPlane::Fix()
{
    Damage.ResetDamageStatus();

    if (pHandling->mFlags & 0x100)
    {
        Damage.SetDoorStatus((eDoors)2, 4);
        Damage.SetDoorStatus((eDoors)3, 4);
        Damage.SetDoorStatus((eDoors)4, 4);
        Damage.SetDoorStatus((eDoors)5, 4);
    }

    m_nVehicleFlags.bIsDamaged = false;
}

void CPlane::SetupDamageAfterLoad()
{
    m_nVehicleFlags.bIsDamaged = false;
}

float PLANE_DAMAGE_WAVE_COUNTER_VAR = 0.75f;
float PLANE_DAMAGE_THRESHHOLD = 500.0f;
float PLANE_DAMAGE_SCALE_MASS = 10000.0f;
float PLANE_DAMAGE_DESTROY_THRESHHOLD = 5000.0f;

void CPlane::VehicleDamage(float fImpulse, uint16 nPieceType, CEntity *pDamageEntity, CVector *pVecDamagePos,
                           CVector *pVecDamageNormal, eWeaponType weaponType)
{
    bool bDamageDone;
    bool bExplosion;
    float fAffectHealthMult;
    float fDamageThreshhold = PLANE_DAMAGE_THRESHHOLD;
    float fDestroyThreshhold = PLANE_DAMAGE_DESTROY_THRESHHOLD;

    if (GetModelIndex() == 539)
    {
        CAutomobile::VehicleDamage(fImpulse, nPieceType, pDamageEntity, pVecDamagePos, pVecDamageNormal, weaponType);
        return;
    }

    if (!m_nVehicleFlags.bCanBeDamaged)
        return;

    if (GetStatus() != STATUS_PLAYER && m_nPhysicalFlags.bOnlyDamagedByPlayer &&
        GetDamageEntity() != FindPlayerPed(-1) && GetDamageEntity() != FindPlayerVehicle(-1, false))
        return;

    if (fImpulse != 0.0f)
    {
        bool8 bIgnore = false;
        if (!CanVehicleBeDamaged(pDamageEntity, weaponType, &bIgnore))
            return;

        if (weaponType == 19 || weaponType == 20 || weaponType == 21 || weaponType == 51)
        {
            fImpulse = 0.0f;
            fAffectHealthMult = 0.333f;
            bExplosion = true;
        }
        else
        {
            return;
        }
    }
    else
    {
        fDamageThreshhold *= CMaths::Max(m_fMass / PLANE_DAMAGE_SCALE_MASS, 1.0f);
        fDestroyThreshhold *= m_fMass / PLANE_DAMAGE_SCALE_MASS;

        pVecDamagePos = &m_vecDamagePos;

        fImpulse = GetDamageImpulseMagnitude();
        if (fImpulse <= 0.0f)
            return;

        if (m_nPhysicalFlags.bNotDamagedByCollisions)
            return;

        if (GetDamageEntity() && GetDamageEntity()->GetIsTypePed())
            return;

        fAffectHealthMult = 1.0f;
        bExplosion = false;
    }

    float fOldHealth = m_nHealth;
    float fHealthImpulse = fImpulse * pHandling->fCollisionDamageMultiplier;

    if (this == FindPlayerVehicle(-1, false))
    {
        if (m_nVehicleFlags.bTakeLessDamage)
            m_nHealth -= fHealthImpulse / 6.0f;
        else
            m_nHealth -= fHealthImpulse / 2.0f;
    }
    else if (m_nVehicleFlags.bTakeLessDamage)
    {
        m_nHealth -= fHealthImpulse / 12.0f;
    }
    else if (GetDamageEntity() && GetDamageEntity() == FindPlayerVehicle(-1, false))
    {
        m_nHealth -= fHealthImpulse / 1.5f;
    }
    else
    {
        m_nHealth -= fHealthImpulse / 4.0f;
    }

    if (m_nHealth <= 0.0f && fOldHealth > 0.0f)
        m_nHealth = 1.0f;

    if (fImpulse > fDestroyThreshhold || (m_nHealth <= 1.0f && fOldHealth > 0.0f))
    {
        BlowUpCar(this, false);
        return;
    }

    if ((fImpulse > fDamageThreshhold || bExplosion) && GetStatus() != STATUS_WRECKED && m_fMass > 1000.0f)
    {
        CVector vecDamageLocal = *pVecDamagePos - GetPosition();
        vecDamageLocal = Multiply3x3(vecDamageLocal, GetMatrix());
        CVector vecComponentPos;
        float fComponentDist;
        float fClosestDist = 1000.0f;
        int nClosestComponent = -1;
        for (int i = 0; i < 13; i++)
        {
            if (m_aCarNodes[i + 12])
            {
                vecComponentPos = CVector(RwFrameGetMatrix(m_aCarNodes[i + 12])->pos);
                fComponentDist = (vecComponentPos - vecDamageLocal).MagnitudeSqr();
                if (fComponentDist < fClosestDist * fClosestDist)
                {
                    fClosestDist = CMaths::Sqrt(fComponentDist);
                    nClosestComponent = i + 12;
                }
            }
        }

        if (nClosestComponent > -1)
        {
            if (nClosestComponent == 16 && CGeneral::GetRandomNumber() & 1)
            {
                if (m_aCarNodes[17] && CGeneral::GetRandomNumber() & 1)
                    nClosestComponent = 17;
                else if (m_aCarNodes[18])
                    nClosestComponent = 18;
            }

            if (Damage.ProgressAeroplaneDamage(nClosestComponent) == true)
            {
                if (Damage.GetAeroplaneCompStatus(nClosestComponent) == 1 && nClosestComponent >= 16 &&
                    nClosestComponent <= 22)
                {
                    // the original walks four panels: the fourth reads past BouncingPanels into ChassisDoor
                    for (int i = 0; i < 4; i++)
                    {
                        if (BouncingPanels[i].GetCompIndex() == -1)
                        {
                            BouncingPanels[i].SetPanel(nClosestComponent, 0, -0.02f);
                            break;
                        }
                        else if (BouncingPanels[i].GetCompIndex() == nClosestComponent)
                        {
                            break;
                        }
                    }
                }
                else if (Damage.GetAeroplaneCompStatus(nClosestComponent) == 2)
                {
                    SetComponentVisibility(m_aCarNodes[nClosestComponent], 2);
                }
            }

            dmgDrawCarCollidingParticles(*pVecDamagePos, fAffectHealthMult * fImpulse, weaponType);

            vecComponentPos = CVector(RwFrameGetMatrix(m_aCarNodes[nClosestComponent])->pos);

            if (m_fxSysFire)
            {
                m_fxSysFire->Kill();
                m_fxSysFire = NULL;
            }

            RwMatrix *pParentMat = GetRwMatrix();
            if (pParentMat)
            {
                m_fxSysFire = g_fxMan.CreateFxSystem("fire_med", &vecComponentPos, pParentMat, false);

                if (m_fxSysFire)
                {
                    m_fxSysFire->Play();
                    RwV3d velAdd = -m_vecMoveSpeed * 5.0f;
                    m_fxSysFire->SetVelAdd(&velAdd);
                    m_fxSysFire->SetLocalParticles(true);
                    m_fireTime = CGeneral::GetRandomNumberInRange(2000, 4000);
                }
            }
        }
    }
}

void CPlane::SetGearUp()
{
    m_fLGearAngle = 1.0f;
    m_fAirResistance = pFlyingHandling->fGearUpResMult * (pHandling->fDragCoeff * 0.5f / 1000.0f);

    for (int32 i = 0; i < 4; i++)
        Damage.m_Wheel[i] = 2;
}

void CPlane::SetGearDown()
{
    m_fLGearAngle = 0.0f;
    m_fAirResistance = pHandling->fDragCoeff * 0.5f / 1000.0f;

    for (int32 i = 0; i < 4; i++)
        Damage.m_Wheel[i] = 0;
}

void CPlane::OpenDoor(CPed *pPed, int32 index, eDoors DoorID, float timeRatio, bool bPlaySoundSample)
{
    CAutomobile::OpenDoor(pPed, index, DoorID, timeRatio, bPlaySoundSample);
}

void CPlane::FindPlaneCreationCoors(CVector *pCoors, CVector *pTargetCoors, float *pPlaneOrientation,
                                    float *pFlightHeight, bool bBigPlane)
{
    Int32 IncreasedHeight = 0;
    float CreateDist, BaseHeight;

    if (bBigPlane)
    {
        CreateDist = 340.0f;
        BaseHeight = 200.0f;
    }
    else
    {
        CreateDist = 140.0f;
        BaseHeight = 25.0f;
    }

    bool bClearRun = false;
    while (!bClearRun && IncreasedHeight < 500)
    {
        float RandomAngle;
        RandomAngle = (CGeneral::GetRandomNumber() % 360) * PI / 180.0f;
        *pCoors = FindPlayerCoors(-1);
        *pFlightHeight = BaseHeight + (CGeneral::GetRandomNumber() & 15) + IncreasedHeight;
        pCoors->x += CreateDist * CMaths::Cos(RandomAngle);
        pCoors->y += CreateDist * CMaths::Sin(RandomAngle);
        pCoors->z = *pFlightHeight + pCoors->z;
        *pTargetCoors = FindPlayerCoors(-1);
        *pTargetCoors += ((CGeneral::GetRandomNumber() & 31) + 20) * TheCamera.m_cameraMatrix.GetForward();
        pTargetCoors->z += *pFlightHeight;
        *pPlaneOrientation = CGeneral::GetATanOfXY(pTargetCoors->x - pCoors->x, pTargetCoors->y - pCoors->y);

        CVector VecEnd = *pTargetCoors + (*pTargetCoors - *pCoors);
        CWorld::AdvanceCurrentScanCode();
        CColBox NotUsed;
        CColSphere Sphere;
        Sphere.Set(15.0f, *pCoors, 0, 0, 255);
        if (CWorld::GetIsLineOfSightClear(*pCoors, VecEnd, true, false, false, false, false, false, false) == true &&
            CCollision::CheckCameraCollisionBuildings(pCoors->x, pCoors->y, &NotUsed, &Sphere, &Sphere, &Sphere) !=
                true)
            bClearRun = true;
        else
            IncreasedHeight += 10;
    }

    *pFlightHeight += 20.0f;
    pTargetCoors->z += 20.0f;
}

Int32 CPlane::CountPlanesAndHelis()
{
    Int32 Number = 0;
    CVehiclePool &VehPool = CPools::GetVehiclePool();
    int32 i = VehPool.GetSize();
    while (i--)
    {
        CVehicle *pVehicle = VehPool.GetSlot(i);
        if (pVehicle)
        {
            if (pVehicle->GetVehicleType() == VEHICLE_TYPE_HELI || pVehicle->GetVehicleType() == VEHICLE_TYPE_PLANE)
                Number++;
        }
    }
    return Number;
}

bool CPlane::AreWeInNoPlaneZone()
{
    CVector CamPos = TheCamera.GetPosition();

    if ((CamPos - CVector(-1073.0f, -675.0f, 50.0f)).Magnitude() < 200.0f)
        return true;

    if (CamPos.x > -2743.0f && CamPos.x < -2626.0f && CamPos.y > 1300.0f && CamPos.y < 2200.0f)
        return true;

    if (CamPos.x > -1668.0f && CamPos.x < -1122.0f && CamPos.y > 541.0f && CamPos.y < 1118.0f)
        return true;

    return false;
}

bool CPlane::AreWeInNoBigPlaneZone()
{
    CVector CamPos = TheCamera.GetPosition();

    if ((CamPos - CVector(1522.0f, -1237.0f, 0.0f)).Magnitude2D() < 800.0f)
        return true;

    if ((CamPos - CVector(-1836.0f, 659.0f, 0.0f)).Magnitude2D() < 800.0f)
        return true;

    return false;
}

void CPlane::DoPlaneGenerationAndRemoval()
{
    if ((CTimer::m_FrameCounter & 31) == 30 && GenPlane_Active)
    {
        Int32 NumPlanesAndHelis = CountPlanesAndHelis();
        switch (GenPlane_Status)
        {
        case 0:
            if (NumPlanesAndHelis > 4 || CGame::currArea != 0 || AreWeInNoPlaneZone() ||
                CCutsceneMgr::IsCutsceneProcessing())
            {
                GenPlane_LastTimeGenerated = CTimer::GetTimeInMilliseconds();
                break;
            }

            if (FindPlayerPed(-1)->GetWantedLevel() >= 4 && FindPlayerVehicle(-1, false) &&
                (FindPlayerVehicle(-1, false)->GetVehicleType() == VEHICLE_TYPE_PLANE ||
                 FindPlayerVehicle(-1, false)->GetVehicleType() == VEHICLE_TYPE_HELI) &&
                FindPlayerVehicle(-1, false)->GetModelIndex() != 577 &&
                FindPlayerVehicle(-1, false)->GetModelIndex() != 592 &&
                CTimer::GetTimeInMilliseconds() > GenPlane_LastTimeGenerated + 60000)
            {
                Int32 NumPolicePlanes = 0;
                CVehiclePool &VehPool = CPools::GetVehiclePool();
                CVehicle *pVehicle;
                int32 i = VehPool.GetSize();
                while (i--)
                {
                    pVehicle = VehPool.GetSlot(i);
                    if (pVehicle)
                    {
                        if (pVehicle->AutoPilot.Mission == 59)
                            NumPolicePlanes++;
                    }
                }

                if (NumPolicePlanes < 1 || (NumPolicePlanes == 1 && FindPlayerPed(-1)->GetWantedLevel() >= 5))
                {
                    GenPlane_ModelIndex = 520;
                    GenPlane_Status = 1;
                }
            }

            if (NumPlanesAndHelis > 0)
                break;

            if (GenPlane_Status == 0)
            {
                if ((CWeather::WeatherRegion == 0 || CWeather::WeatherRegion == 4) && CWeather::OldWeatherType != 19 &&
                    CWeather::NewWeatherType != 19 &&
                    !(FindPlayerVehicle(-1, false) && (FindPlayerVehicle(-1, false)->GetVehicleAppearance() == 3 ||
                                                       FindPlayerVehicle(-1, false)->GetVehicleAppearance() == 5)) &&
                    CTimer::GetTimeInMilliseconds() > GenPlane_LastTimeGenerated + 120000)
                {
                    switch (CGeneral::GetRandomNumber() & 7)
                    {
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                        GenPlane_ModelIndex = 476;
                        break;
                    case 4:
                        GenPlane_ModelIndex = 512;
                        break;
                    case 5:
                    case 6:
                        GenPlane_ModelIndex = 511;
                        break;
                    case 7:
                        GenPlane_ModelIndex = 476;
                        break;
                    }
                    GenPlane_Status = 1;
                }
            }

            if (GenPlane_Status == 0 && CPopCycle::m_bCurrentZoneIsGangArea)
            {
                if (!CTheScripts::IsPlayerOnAMission() &&
                    CTimer::GetTimeInMilliseconds() > GenPlane_LastTimeGenerated + 350000)
                {
                    GenPlane_Status = 1;
                    GenPlane_ModelIndex = 497;
                }
            }

            if (GenPlane_Status == 0)
            {
                if (CGameLogic::LaRiotsActiveHere() == true)
                {
                    GenPlane_Status = 1;
                    GenPlane_ModelIndex = 497;
                }
                else if (GenPlane_Status == 0 && CWeather::WeatherRegion != 0 && CWeather::WeatherRegion != 4 &&
                         !CPopCycle::m_bCurrentZoneIsGangArea && CWeather::OldWeatherType != 19 &&
                         CWeather::NewWeatherType != 19 &&
                         CTimer::GetTimeInMilliseconds() > GenPlane_LastTimeGenerated + 200000 &&
                         !AreWeInNoBigPlaneZone() &&
                         !(FindPlayerVehicle(-1, false) && (FindPlayerVehicle(-1, false)->GetVehicleAppearance() == 3 ||
                                                            FindPlayerVehicle(-1, false)->GetVehicleAppearance() == 5)))
                {
                    GenPlane_ModelIndex = (CGeneral::GetRandomNumber() & 1) ? 592 : 577;
                    GenPlane_Status = 1;
                }
            }
            break;
        case 1:
            if (CStreaming::HasModelLoaded(GenPlane_ModelIndex))
            {
                if (GenPlane_ModelIndex == 497)
                {
                    CVector TargetCoors, Coors;
                    float PlaneOrientation, FlightHeight;
                    FindPlaneCreationCoors(&Coors, &TargetCoors, &PlaneOrientation, &FlightHeight, false);

                    CHeli *pHeli = new CHeli(GenPlane_ModelIndex, 1);
                    pHeli->SetPosition(Coors);
                    pHeli->SetMatrixForOrientation(PlaneOrientation);
                    CCarCtrl::JoinCarWithRoadSystem(pHeli);
                    pHeli->m_aWheelAngularVelocity[1] = 0.22f;
                    pHeli->SetStatus(STATUS_PHYSICS);

                    CWorld::Add(pHeli);

                    pHeli->AutoPilot.Mission = 38;
                    pHeli->m_FlightDirection = PlaneOrientation;
                    pHeli->m_LowestFlightHeight = FlightHeight;
                    pHeli->m_MinHeightAboveTerrain = FlightHeight;
                    float FlightSpeed = 2.0f / 3.0f;
                    pHeli->SetMoveSpeed(CMaths::Cos(PlaneOrientation) * FlightSpeed,
                                        CMaths::Sin(PlaneOrientation) * FlightSpeed, 0.0f);
                    pHeli->m_nVehicleFlags.bNeverUseSmallerRemovalRange = true;
                    pHeli->SetEngineOn(true);
                    pHeli->ExtendedRemovalRange = 255;
                    pHeli->AutoPilot.CruiseSpeed = 50;

                    Int32 Random = CGeneral::GetRandomNumber() % 2;
                    switch (Random)
                    {
                    case 0:
                    {
                        CVehicle *pVictimCar =
                            CWorld::FindUnsuspectingTargetCar(pHeli->GetPosition(), FindPlayerCoors(-1));
                        if (pVictimCar)
                        {
                            pHeli->AutoPilot.Mission = 39;
                            pHeli->AutoPilot.pTargetEntity = pVictimCar;
                            pVictimCar->RegisterReference(&pHeli->AutoPilot.pTargetEntity);
                            pHeli->m_nHeliFlags.bUseSearchLightOnTarget = true;
                            pHeli->AutoPilot.bWarnTargetEntity = true;
                            pHeli->AutoPilot.bLeaveAfterAWhile = true;
                        }
                        break;
                    }
                    case 1:
                    {
                        CPed *pVictimPed = CWorld::FindUnsuspectingTargetPed(pHeli->GetPosition(), FindPlayerCoors(-1));
                        if (pVictimPed)
                        {
                            pHeli->AutoPilot.Mission = 39;
                            pHeli->AutoPilot.pTargetEntity = pVictimPed;
                            pVictimPed->RegisterReference(&pHeli->AutoPilot.pTargetEntity);
                            pHeli->m_nHeliFlags.bUseSearchLightOnTarget = true;
                            pHeli->AutoPilot.bWarnTargetEntity = true;
                            pHeli->AutoPilot.bLeaveAfterAWhile = true;
                            CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(pVictimPed);
                            if (pPedGroup && pPedGroup->GetGroupCreatedBy() != 1)
                            {
                                CEventDanger eventDanger(pHeli, 200.0f);
                                eventDanger.SetResponseTaskType(1505);
                                pPedGroup->GetGroupIntelligence()->AddEvent(eventDanger);
                            }
                            else if (!pVictimPed->IsPlayer() && pVictimPed->GetCharCreatedBy() != 2 &&
                                     pVictimPed->GetPedType() != 6)
                            {
                                CEventDanger eventDanger(pHeli, 200.0f);
                                eventDanger.SetResponseTaskType(911);
                                pVictimPed->GetPedIntelligence()->AddEvent(eventDanger, false);
                            }
                        }
                        break;
                    }
                    }
                }
                else
                {
                    CVector Coors, TargetCoors;
                    float PlaneOrientation, FlightHeight;
                    bool bBigPlane = GenPlane_ModelIndex == 577 || GenPlane_ModelIndex == 592;
                    FindPlaneCreationCoors(&Coors, &TargetCoors, &PlaneOrientation, &FlightHeight, bBigPlane);

                    CPlane *pPlane = new CPlane(GenPlane_ModelIndex, 1);
                    pPlane->SetPosition(Coors);
                    pPlane->m_TakeOffDirection = PlaneOrientation;
                    pPlane->SetMatrixForOrientation(PlaneOrientation);
                    CCarCtrl::JoinCarWithRoadSystem(pPlane);
                    pPlane->SetStatus(STATUS_PHYSICS);

                    CWorld::Add(pPlane);

                    pPlane->AutoPilot.Mission = 36;
                    pPlane->m_FlightDirection = PlaneOrientation;
                    pPlane->m_FlightDirectionAvoidingTerrain = PlaneOrientation;
                    pPlane->m_LowestFlightHeight = FlightHeight;
                    pPlane->m_MinHeightAboveTerrain = FlightHeight;
                    float FlightSpeed = 2.0f / 3.0f;
                    pPlane->SetMoveSpeed(CMaths::Cos(PlaneOrientation) * FlightSpeed,
                                         CMaths::Sin(PlaneOrientation) * FlightSpeed, 0.0f);
                    pPlane->m_nVehicleFlags.bNeverUseSmallerRemovalRange = true;
                    if (GenPlane_ModelIndex == 520 || bBigPlane)
                    {
                        pPlane->ExtendedRemovalRange = 360;
                        if (bBigPlane)
                            pPlane->SetUsesCollision(false);

                        if (GenPlane_ModelIndex == 520)
                        {
                            pPlane->AutoPilot.Mission = 59;
                            pPlane->m_nSuspensionHydraulics = 0;
                        }
                    }
                    else
                    {
                        pPlane->ExtendedRemovalRange = 150;
                    }
                    pPlane->SetGearUp();
                    pPlane->SetEngineOn(true);

                    CStreaming::SetModelIsDeletable(GenPlane_ModelIndex);
                    CStreaming::SetModelTxdIsDeletable(GenPlane_ModelIndex);
                }

                GenPlane_LastTimeGenerated = CTimer::GetTimeInMilliseconds();
                GenPlane_Status = 0;
            }
            else
            {
                CStreaming::RequestModel(GenPlane_ModelIndex, 8);
            }
            break;
        }
    }
}

void CPlane::InitPlaneGenerationAndRemoval()
{
    GenPlane_Status = 0;
    GenPlane_LastTimeGenerated = 0;
    GenPlane_Active = true;
}

void CPlane::SwitchAmbientPlanes(bool bActive)
{
    if (GenPlane_Active && !bActive)
    {
        CVehiclePool &VehPool = CPools::GetVehiclePool();
        CVehicle *pVehicle;
        int32 i = VehPool.GetSize();
        while (i--)
        {
            pVehicle = VehPool.GetSlot(i);
            if (pVehicle)
            {
                if (pVehicle->GetVehicleType() == VEHICLE_TYPE_HELI || pVehicle->GetVehicleType() == VEHICLE_TYPE_PLANE)
                {
                    if (pVehicle->GetVehicleCreatedBy() == 1)
                    {
                        CWorld::Remove(pVehicle);
                        delete pVehicle;
                    }
                }
            }
        }
    }

    GenPlane_Active = bActive;
}

void CPlane::BlowUpCar(CEntity *pCulprit, Bool8 bInACutscene)
{
    if (!m_nVehicleFlags.bCanBeDamaged)
        return;

    if (GetStatus() != STATUS_PLAYER)
    {
        if (AutoPilot.Mission != 57 && GetModelIndex() != 464)
        {
            AutoPilot.Mission = 57;
            m_nHealth = 0.0f;
            return;
        }
    }

    if (pCulprit == FindPlayerPed(-1) || pCulprit == FindPlayerVehicle(-1, false))
    {
        CWorld::Players[CWorld::PlayerInFocus].HavocCaused += 20;
        CWorld::Players[CWorld::PlayerInFocus].CurrentChaseValue += 10.0f;
        CStats::IncrementStat(125, CGeneral::GetRandomNumber() % 6000 + 4000);
    }

    if (GetStatus() == STATUS_PLAYER)
    {
        if (pDriver)
            pDriver->m_nPedFlags.bDontRender = true;

        for (int32 i = 0; i < 8; i++)
        {
            if (pPassengers[i])
                pPassengers[i]->m_nPedFlags.bDontRender = true;
        }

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

    if (GetModelIndex() != 464)
    {
        SetBumperDamage((ePanels)5, false);
        SetBumperDamage((ePanels)6, false);

        SetDoorDamage((eDoors)0, false);
        SetDoorDamage((eDoors)1, false);

        SetDoorDamage((eDoors)2, false);
        SetDoorDamage((eDoors)3, false);
        SetDoorDamage((eDoors)4, false);
        SetDoorDamage((eDoors)5, false);

        SpawnFlyingComponent(5, 1);

        if (m_aCarNodes[5])
        {
            RpAtomic *pCurrentAtomic = NULL;
            RpAtomic **ppAtomicData = &pCurrentAtomic;

            RwFrameForAllObjects(m_aCarNodes[5], GetCurrentAtomicObjectCB, ppAtomicData);
            if (pCurrentAtomic)
                RpAtomicSetFlags(pCurrentAtomic, 0);
        }
    }

    m_nHealth = 0.0f;
    DelayedExplosion = 0;
    BombOnBoard = 0;

    TheCamera.CamShake(0.4f, GetPosition().x, GetPosition().y, GetPosition().z);

    CVector Temp;
    KillPedsInVehicle();

    m_nVehicleFlags.bSirenOrAlarm = false;
    m_fxActive = false;
    OverrideLights = 0;
    m_nVehicleFlags.bEngineOn = false;
    m_nVehicleFlags.bLightsOn = false;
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

    if (GetModelIndex() == 464)
        CExplosion::AddExplosion(this, pCulprit, (eExplosionType)12, GetPosition(), 0, true, -1.0f, false);
    else
        CExplosion::AddExplosion(this, pCulprit, (eExplosionType)7, GetPosition(), 0, true, -1.0f, false);
}
