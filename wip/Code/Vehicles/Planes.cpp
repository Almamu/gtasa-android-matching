// Doesn't match yet. All 38 functions are written; 34 match.
// - ProcessFlyingCarStuff is the same size (idiff 0.85): register allocation and spill slots only (MIN for
//   fDamageControlSpeed, as line 642's single column says, and m_nModelIndex where the DWARF has no GetModelIndex()
//   didn't change it). The original holds fDamageRatio in s19 and the pitch/roll factor -0.2 in s22 (ours swaps
//   them) and has one more spill slot among the hoisted CTimer::ms_fTimeStep addresses; fDamageRatio's
//   initialisation and spelling didn't change it.
// - PreRender is the same size: in the landing-gear model switch, the original orders the phi copies in cases 553
//   and 592 differently (vmov s20 / mov r8); declaration order, a default case, assignment order and case order
//   didn't change it, and ascending case order is the only one that keeps the size (tools/m2rorder.py: the join's phi
//   order is fSecondRetractAngleR..nMainGearAxis, but the copies' order in the two cases contradicts a single phi
//   order).
// - ProcessControlInputs is the same size (idiff 0.984; 16 bytes longer before). The roll/pitch clamps use the
//   MIN/MAX macros (every instruction of line 408 has column 19, the macro's), the wheel stores of the gear-up branch
//   are one chained assignment (no loop counter in the DWARF; column 22 is the first `=`), and SetIsHandbrakeOn(false)
//   comes before SetGasPedal(0.0f) (lines 581, 590). What's left is the yaw smoothing (lines 429-433): the original
//   loads CTimer::ms_fTimeStep and m_fYawControl before the `== 539` branch, and every instruction of lines 430 and
//   433 has column 19 (a macro, like the roll/pitch lines 405/406, which also have one column each). The hydraulics
//   lines 549/558 are also one column each (31), but MAX there gives a compare and select where the original has
//   vmax, so CMaths::Max stays (the DWARF lists no CMaths::Max inlined there).
// - DoPlaneGenerationAndRemoval is 4 bytes short (idiff 0.999, every instruction aligned): one tail merge. Ours
//   merges the LaRiots block's last `str r0, [r1]; b` with the timer block (line 2105), which falls through into the
//   exit when the control-flow optimizer runs (-debug-only=branchfolding: "which has fall-through from BB#78");
//   the original keeps both. Matched so far from the line table: case 0's body sits in an if whose else is line
//   2105's timer store (the early exit at line 1967 jumps there), `if (bBigPlane || (GenPlane_ModelIndex == 520))`
//   (column 21 is the `||`, 24 the reload), the 520 test after that if/else (line 2231, same depth as 2217), the
//   big-plane choice as `== 0 ? 577 : 592` (the original's select; the exact spelling at line 2082 is unconfirmed)
//   and the heli's `CVector Coors, TargetCoors;` (StackColoring then shares Coors with the plane's TargetCoors as
//   the original's offsets do; the DWARF lists both orders the same way).
// - ProcessControlInputs' yaw smoothing (above), from the IR (lines 430/433). Our IR hoists the load of
//   m_fYawControl, the fsub and the ms_fTimeStep load above the `== 539` branch (SimplifyCFG's
//   HoistThenElseCodeToIf); the original keeps the fsub in each arm and only the two loads come out above the
//   branch, probably hoisted at the MI level (BranchFolding's HoistCommonCode), so the arms' first IR instructions
//   differ in the original: the macro's evaluation order is still unknown.
// - PreRender: the original doesn't list CColPoint::GetNormal()/CColModel::GetBoundBox() as inlined, but they leave no
//   instructions (members are private, so they stay).
#include "Planes.h"
#include "../Maths/Quaternion.h"
#include "../Renderer/Shadows.h"
#include "../Collision/ColModel.h"
#include "../Collision/ColLine.h"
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

    m_fRollControl = MIN(MAX(m_fRollControl, -1.0f), 1.0f);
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

            Damage.m_Wheel[0] = Damage.m_Wheel[1] = Damage.m_Wheel[2] = Damage.m_Wheel[3] = 2;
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

    SetIsHandbrakeOn(false);

    SetGasPedal(0.0f);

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

float PLANE_DAMAGE_WAVE_COUNTER_VAR = 0.75f;

void CPlane::ProcessFlyingCarStuff()
{
    if (CTimer::GetTimeStep() <= 0.0f)
        return;

    CVector vecSmokePosn;
    m_nDamageControlWaveCounter += (uint32)(CTimer::GetTimeElapsedInMilliseconds() *
                                            CGeneral::GetRandomNumberInRange(1.0f - PLANE_DAMAGE_WAVE_COUNTER_VAR,
                                                                             1.0f + PLANE_DAMAGE_WAVE_COUNTER_VAR));
    float fDamageControlSpeed = MIN(m_vecMoveSpeed.Magnitude() * 3.0f, 1.0f);

    float fApplyYawControl = m_fYawControl;
    float fApplyPitchControl = m_fPitchControl;
    float fApplyRollControl = m_fRollControl;

    if (m_nHealth < 250.0f && GetStatus() == STATUS_PLAYER)
    {
        Damage.SetAeroplaneCompStatus(12, 2);
        Damage.SetAeroplaneCompStatus(13, 2);

        fApplyYawControl += 0.5f;
        if (CMaths::Abs(GetRoll()) < 3.0f * PI / 4.0f)
            fApplyRollControl += 0.75f;
        if (CMaths::Abs(GetRoll()) > PI / 2.0f)
            fApplyPitchControl += 0.5f;
    }

    if (GetModelIndex() != 464)
    {
        for (int nComp = 12; nComp < 25; nComp++)
        {
            float fDamageRatio = 0.0f;
            int nDamageLevel = Damage.GetAeroplaneCompStatus(nComp);

            if (nDamageLevel > 0 && m_aCarNodes[nComp])
            {
                int nBounceIndex = -1;
                for (int i = 0; i < 4; i++)  // reads past BouncingPanels[2] into ChassisDoor, as the original does
                {
                    if (nComp == BouncingPanels[i].m_nComponentIndex)
                    {
                        nBounceIndex = i;
                        break;
                    }
                }

                switch (nComp)
                {
                case 12:
                case 13:
                case 14:
                case 15:
                {
                    static float PLANE_THROTTLE_DAMAGE_MULT = 0.2f;
                    static float PLANE_THROTTLE_DAMAGE_VAR = 0.8f;
                    static uint32 PLANE_THROTTLE_WAVE_PERIOD = 2500;

                    if (m_fThrottleControl > 0.0f)
                    {
                        m_fThrottleControl +=
                            PLANE_THROTTLE_DAMAGE_MULT * nDamageLevel * nDamageLevel * CTimer::GetTimeStep() *
                            CGeneral::GetRandomNumberInRange(1.0f - PLANE_THROTTLE_DAMAGE_VAR,
                                                             1.0f + PLANE_THROTTLE_DAMAGE_VAR) *
                            (CMaths::Sin(m_nDamageControlWaveCounter * TWOPI / PLANE_THROTTLE_WAVE_PERIOD) - 1.0f);
                    }

                    fDamageRatio = 0.5f * nDamageLevel;
                    break;
                }
                case 16:
                {
                    static float PLANE_YAW_DAMAGE_VAR = 0.05f;
                    static float PLANE_YAW_DAMAGE_BOUNCEVAR = 0.002f;
                    static float PLANE_YAW_DAMAGE_BOUNCEMULT = -10.0f;

                    m_fYawControl *= (1.0f - 0.2f * nDamageLevel);
                    m_fYawControl += nDamageLevel * nDamageLevel * fDamageControlSpeed *
                                     CGeneral::GetRandomNumberInRange(-PLANE_YAW_DAMAGE_VAR, PLANE_YAW_DAMAGE_VAR) *
                                     CTimer::GetTimeStep();
                    fApplyYawControl = m_fYawControl;

                    if (nBounceIndex >= 0)
                    {
                        BouncingPanels[nBounceIndex].m_vecBounceTurnSpeed.y +=
                            nDamageLevel * nDamageLevel * fDamageControlSpeed *
                            CGeneral::GetRandomNumberInRange(-PLANE_YAW_DAMAGE_BOUNCEVAR, PLANE_YAW_DAMAGE_BOUNCEVAR) *
                            CTimer::GetTimeStep();

                        fApplyYawControl +=
                            PLANE_YAW_DAMAGE_BOUNCEMULT * BouncingPanels[nBounceIndex].m_vecBounceAngle.y;
                    }

                    fDamageRatio = 0.2f * nDamageLevel;
                    break;
                }
                case 17:
                case 18:
                {
                    static float PLANE_PITCH_DAMAGE_VAR = 0.05f;
                    static float PLANE_PITCH_DAMAGE_BOUNCEVAR = 0.002f;
                    static float PLANE_PITCH_DAMAGE_BOUNCEMULT = -10.0f;

                    m_fPitchControl *= (1.0f - 0.2f * nDamageLevel);
                    m_fPitchControl +=
                        nDamageLevel * nDamageLevel * fDamageControlSpeed *
                        CGeneral::GetRandomNumberInRange(-PLANE_PITCH_DAMAGE_VAR, PLANE_PITCH_DAMAGE_VAR) *
                        CTimer::GetTimeStep();
                    fApplyPitchControl = m_fPitchControl;

                    if (nBounceIndex >= 0)
                    {
                        BouncingPanels[nBounceIndex].m_vecBounceTurnSpeed.y +=
                            nDamageLevel * nDamageLevel * fDamageControlSpeed *
                            CGeneral::GetRandomNumberInRange(-PLANE_PITCH_DAMAGE_BOUNCEVAR,
                                                             PLANE_PITCH_DAMAGE_BOUNCEVAR) *
                            CTimer::GetTimeStep();

                        fApplyPitchControl +=
                            PLANE_PITCH_DAMAGE_BOUNCEMULT * BouncingPanels[nBounceIndex].m_vecBounceAngle.y;
                    }

                    fDamageRatio = 0.15f * nDamageLevel;
                    break;
                }
                case 19:
                case 20:
                {
                    static float PLANE_ROLL_DAMAGE_VAR = 0.05f;
                    static float PLANE_ROLL_DAMAGE_BOUNCEVAR = 0.002f;
                    static float PLANE_ROLL_DAMAGE_BOUNCEMULT = 10.0f;

                    m_fRollControl *= (1.0f - 0.2f * nDamageLevel);
                    m_fRollControl += nDamageLevel * nDamageLevel * fDamageControlSpeed *
                                      CGeneral::GetRandomNumberInRange(-PLANE_ROLL_DAMAGE_VAR, PLANE_ROLL_DAMAGE_VAR) *
                                      CTimer::GetTimeStep();
                    fApplyRollControl = m_fRollControl;

                    if (nBounceIndex >= 0)
                    {
                        BouncingPanels[nBounceIndex].m_vecBounceTurnSpeed.y +=
                            nDamageLevel * nDamageLevel * fDamageControlSpeed *
                            CGeneral::GetRandomNumberInRange(-PLANE_ROLL_DAMAGE_BOUNCEVAR,
                                                             PLANE_ROLL_DAMAGE_BOUNCEVAR) *
                            CTimer::GetTimeStep();

                        if (nComp == 19)
                            fApplyRollControl +=
                                PLANE_ROLL_DAMAGE_BOUNCEMULT * BouncingPanels[nBounceIndex].m_vecBounceAngle.y;
                        else
                            fApplyRollControl -=
                                PLANE_ROLL_DAMAGE_BOUNCEMULT * BouncingPanels[nBounceIndex].m_vecBounceAngle.y;
                    }

                    fDamageRatio = 0.25f * nDamageLevel;
                    break;
                }
                }

                if (fDamageRatio > 0.0f && !m_nVehicleFlags.bIsDrowning &&
                    (fDamageControlSpeed > 0.3f || (CGeneral::GetRandomNumber() & 7) == 0))
                {
                    CVector camToVeh = GetPosition() - TheCamera.GetPosition();
                    float distToVehSqr = camToVeh.MagnitudeSqr();

                    if ((distToVehSqr < 6400.0f || GetStatus() == STATUS_PLAYER) && m_aCarNodes[nComp])
                    {
                        vecSmokePosn = *m_pMat * CVector(RwFrameGetMatrix(m_aCarNodes[nComp])->pos);

                        FxPrtMult_c fxMults(0.0f, 0.0f, 0.0f, 0.2f, 1.0f, 1.0f, fDamageRatio);
                        RwV3d velAdd = 0.25f * m_vecMoveSpeed * 50.0f;
                        velAdd.x *= CGeneral::GetRandomNumberInRange(0.9f, 1.1f);
                        velAdd.y *= CGeneral::GetRandomNumberInRange(0.9f, 1.1f);
                        velAdd.z *= CGeneral::GetRandomNumberInRange(0.9f, 1.1f);
                        fxMults.m_life = CGeneral::GetRandomNumberInRange(0.0f, 1.0f);
                        vecSmokePosn.x += CGeneral::GetRandomNumberInRange(-fDamageRatio, fDamageRatio);
                        vecSmokePosn.y += CGeneral::GetRandomNumberInRange(-fDamageRatio, fDamageRatio);
                        vecSmokePosn.z += CGeneral::GetRandomNumberInRange(-fDamageRatio, fDamageRatio);
                        g_fx.m_fxSysSmokeHuge->AddParticle(&vecSmokePosn, &velAdd, 0.0f, &fxMults, -1.0f, 1.2f, 0.6f,
                                                           false);
                    }
                }
            }
        }
    }

    if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PHYSICS || GetStatus() == STATUS_PLAYER_REMOTE)
    {
        float fDesEngineSpeed = PLANE_STD_PROP_SPEED;
        if (m_fThrottleControl > 0.0f)
            fDesEngineSpeed += m_fThrottleControl * (PLANE_MAX_PROP_SPEED - PLANE_STD_PROP_SPEED);
        else if (m_fThrottleControl < 0.0f)
            fDesEngineSpeed += m_fThrottleControl * (PLANE_STD_PROP_SPEED - PLANE_MIN_PROP_SPEED);

        if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE)
        {
            eFlightModel nType = m_nModelIndex == 464 ? FLIGHTMODEL_RCPLANE : FLIGHTMODEL_PLANE;
            if (HeightAboveCeiling(GetPosition().z, nType) > 0.0f)
            {
                fDesEngineSpeed *= CMaths::Max(0.0f, HeightAboveCeiling(GetPosition().z, nType) / 50.0f);
                m_fThrottleControl =
                    CMaths::Max(-1.0f, m_fThrottleControl + HeightAboveCeiling(GetPosition().z, nType) / -25.0f);
            }
        }

        m_fEngineSpeed += (fDesEngineSpeed - m_fEngineSpeed) * PLANE_ROC_PROP_SPEED * CTimer::GetTimeStep();

        if (m_nVehicleFlags.bIsDrowning)
        {
            m_fEngineSpeed = 0.0f;
            m_fThrottleControl = 0.0f;
            m_nVehicleFlags.bEngineOn = false;
        }

        if (m_nModelIndex == 464)
        {
            if (m_nVehicleFlags.bEngineOn && !m_nVehicleFlags.bIsDrowning)
                FlyingControl(FLIGHTMODEL_RCPLANE, fApplyYawControl, fApplyPitchControl, fApplyRollControl,
                              m_fThrottleControl);
        }
        else if (m_nVehicleFlags.bEngineOn &&
                 (m_fEngineSpeed > PLANE_MIN_PROP_SPEED || m_vecMoveSpeed.MagnitudeSqr() > 0.05))
        {
            if (GetModelIndex() == 520 && GetStatus() == STATUS_PLAYER &&
                m_nSuspensionHydraulics >= HARRIER_NOZZLE_SWITCH_LIMIT)
            {
                tFlyingHandlingData *pPlaneHandling = pFlyingHandling;
                CVehicleModelInfo *pHeliModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(425);
                pFlyingHandling = mod_HandlingManager.GetFlyingPointer(pHeliModelInfo->m_handlingId);

                static float HARRIER_HOVER_THRUST_MULT = 0.25f;
                if (m_fThrottleControl > 0.0f || !(nNoOfContactWheels > 3 || m_nPhysicalFlags.bForceFullWaterCheck))
                    FlyingControl(FLIGHTMODEL_HELI, fApplyYawControl, fApplyPitchControl, -fApplyRollControl,
                                  HARRIER_HOVER_THRUST_MULT * m_fThrottleControl);

                pFlyingHandling = pPlaneHandling;
            }
            else
                FlyingControl(FLIGHTMODEL_PLANE, fApplyYawControl, fApplyPitchControl, fApplyRollControl,
                              m_fThrottleControl);
        }
    }
    else
    {
        if (m_fEngineSpeed > 0.001f * CTimer::GetTimeStep())
        {
            if (m_fEngineSpeed > PLANE_STD_PROP_SPEED)
                m_fEngineSpeed -= 0.003f * CTimer::GetTimeStep();
            else
                m_fEngineSpeed -= 0.001f * CTimer::GetTimeStep();

            m_nNoOfStaticFrames = 0;
        }
        else
        {
            m_fEngineSpeed = 0.0f;
            m_nVehicleFlags.bEngineOn = false;
        }
    }
}

void CPlane::PreRender()
{
    const int32 alpha = 255;
    CQuaternion quat;
    CMatrix matrix;
    CVector posn;
    CVector vecDirn;
    CVector vecDamageSkewDirn;
    CVector vecDamageSkewPos;
    float fAngle;
    RpAtomic *pRotorAtomic = NULL;
    RpAtomic **ppAtomicData = &pRotorAtomic;
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
    CColModel &colModel = GetColModel();

    CVehicle::PreRender();

    if (GetModelIndex() == 539)
        DoHoverSuspensionRatios();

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

            if (GetModelIndex() == 592)
            {
                if (m_aWheelRatios[i] < 1.0f)
                {
                    float fGroundNormalFwd = DotProduct(m_aWheelColPoints[i].GetNormal(), GetMatrix().GetForward());
                    m_aWheelPitchAngles[i] = -CMaths::ASin(MIN(MAX(fGroundNormalFwd, -1.0f), 1.0f));
                }
                else
                    m_aWheelPitchAngles[i] *= 0.95f;
            }
        }
    }

    int nWheelOptions = 1;
    UpdateWheelMatrix(4, nWheelOptions);
    UpdateWheelMatrix(7, nWheelOptions);
    UpdateWheelMatrix(2, nWheelOptions);
    if (GetModelIndex() == 520)
        nWheelOptions = 3;
    UpdateWheelMatrix(5, nWheelOptions);

    m_fPropellerAngle += m_fEngineSpeed * CTimer::GetTimeStep();
    while (m_fPropellerAngle > TWOPI)
        m_fPropellerAngle -= TWOPI;

    if (GetStatus() < STATUS_ABANDONED)
    {
        if (m_aCarNodes[16])
        {
            matrix.Attach(RwFrameGetMatrix(m_aCarNodes[16]), false);
            matrix.UpdateRW();

            vecDirn = pModelInfo->GetPosnOnVehicle(VEHICLE_MISC_C_POSN);
            if (vecDirn.x == 0.0f && vecDirn.y == 0.0f && vecDirn.z == 0.0f)
                vecDirn.z = 1.0f;
            else
            {
                vecDirn -= matrix.GetTranslate();
                vecDirn.Normalise();
            }

            fAngle = m_fYawControl * (40.0f * PI / 180.0f);

            quat.Set((RwV3d *)&vecDirn, fAngle);
            quat.Get(matrix.GetRwMatrix());

            if (GetModelIndex() == 539 && m_aCarNodes[24])
            {
                matrix.Attach(RwFrameGetMatrix(m_aCarNodes[24]), false);
                matrix.UpdateRW();
                quat.Get(matrix.GetRwMatrix());
            }
        }

        if (m_aCarNodes[20])
        {
            float fExtendFlapsMult = 1.0f;
            float fExtendFlapAngle = 0.0f;
            if (pFlyingHandling->fGearDownLiftMult > 1.0f && CMaths::Abs(m_fLGearAngle) < 1.0f &&
                (m_aCarNodes[21] || m_aCarNodes[22]))
            {
                fExtendFlapsMult = 1.0f + 0.5f * (1.0f - CMaths::Abs(m_fLGearAngle));
                fExtendFlapAngle = 0.3f * (1.0f - CMaths::Abs(m_fLGearAngle));
            }

            matrix.Attach(RwFrameGetMatrix(m_aCarNodes[20]), false);
            matrix.UpdateRW();

            vecDirn = pModelInfo->GetPosnOnVehicle(VEHICLE_HOOKUP_POSN);
            if (vecDirn.x == 0.0f && vecDirn.y == 0.0f && vecDirn.z == 0.0f)
                vecDirn.x = 1.0f;
            else
            {
                vecDirn -= matrix.GetTranslate();
                vecDirn.Normalise();
            }

            fAngle = fExtendFlapAngle + m_fRollControl * (-30.0f * PI / 180.0f);

            quat.Set((RwV3d *)&vecDirn, fAngle);
            quat.Get(matrix.GetRwMatrix());
            if (fExtendFlapsMult > 1.0f)
            {
                matrix.Update();
                if (vecDirn.x == 1.0f)
                    matrix.GetForward().y *= fExtendFlapsMult;
                else if (pModelInfo->GetOriginalCompPosition(posn, 20))
                {
                    posn.y += (1.0f - fExtendFlapsMult) * (colModel.GetBoundBox().m_vecMax.y * 0.03f);
                    matrix.SetTranslateOnly(posn);
                }
                matrix.UpdateRW();
            }

            if (m_aCarNodes[19])
            {
                matrix.Attach(RwFrameGetMatrix(m_aCarNodes[19]), false);
                matrix.UpdateRW();

                vecDirn.x = -vecDirn.x;

                fAngle = m_fRollControl * (-30.0f * PI / 180.0f) - fExtendFlapAngle;

                quat.Set((RwV3d *)&vecDirn, fAngle);
                quat.Get(matrix.GetRwMatrix());
                if (fExtendFlapsMult > 1.0f)
                {
                    matrix.Update();
                    if (vecDirn.x == -1.0f)
                        matrix.GetForward().y *= fExtendFlapsMult;
                    else if (pModelInfo->GetOriginalCompPosition(posn, 19))
                    {
                        posn.y += (1.0f - fExtendFlapsMult) * (colModel.GetBoundBox().m_vecMax.y * 0.03f);
                        matrix.SetTranslateOnly(posn);
                    }
                    matrix.UpdateRW();
                }
            }
        }

        if (m_aCarNodes[18])
        {
            matrix.Attach(RwFrameGetMatrix(m_aCarNodes[18]), false);
            matrix.UpdateRW();

            vecDirn = pModelInfo->GetPosnOnVehicle(VEHICLE_PEDARM_POSN);
            if (vecDirn.x == 0.0f && vecDirn.y == 0.0f && vecDirn.z == 0.0f)
                vecDirn.x = 1.0f;
            else
            {
                vecDirn -= matrix.GetTranslate();
                vecDirn.Normalise();
            }

            fAngle = m_fPitchControl * (-25.0f * PI / 180.0f);

            quat.Set((RwV3d *)&vecDirn, fAngle);
            quat.Get(matrix.GetRwMatrix());

            if (m_aCarNodes[17])
            {
                matrix.Attach(RwFrameGetMatrix(m_aCarNodes[17]), false);
                matrix.UpdateRW();

                fAngle = m_fPitchControl * (25.0f * PI / 180.0f);

                vecDirn.x = -vecDirn.x;
                quat.Set((RwV3d *)&vecDirn, fAngle);
                quat.Get(matrix.GetRwMatrix());
            }
        }
    }

    int32 nCompStatic = 12;
    int32 nCompMoving = 13;
    float fRotationDirn = 1.0f;
    while (nCompStatic < 16)
    {
        if (m_aCarNodes[nCompStatic])
        {
            SetComponentRotation(m_aCarNodes[nCompStatic], 1, fRotationDirn * m_fPropellerAngle * 2.0f, true);

            pRotorAtomic = NULL;
            RwFrameForAllObjects(m_aCarNodes[nCompStatic], GetCurrentAtomicObjectCB, ppAtomicData);
            if (pRotorAtomic)
                SetComponentAtomicAlpha(pRotorAtomic, alpha);
        }

        if (m_aCarNodes[nCompMoving])
        {
            SetComponentRotation(m_aCarNodes[nCompMoving], 1, -fRotationDirn * m_fPropellerAngle, true);

            pRotorAtomic = NULL;
            RwFrameForAllObjects(m_aCarNodes[nCompMoving], GetCurrentAtomicObjectCB, ppAtomicData);
            if (pRotorAtomic)
                SetComponentAtomicAlpha(pRotorAtomic, 0);
        }

        nCompStatic += 2;
        nCompMoving += 2;
        fRotationDirn = -fRotationDirn;
    }

    int nMainGearAxis = -1;
    int nSecondaryGearAxis = -1;
    float fRetractAngleL = -85.0f * PI / 180.0f;
    float fRetractAngleR = 85.0f * PI / 180.0f;
    float fSecondRetractAngleL = 0.0f;
    float fSecondRetractAngleR = 0.0f;
    switch (GetModelIndex())
    {
    case 476:
        nMainGearAxis = 1;
        break;
    case 519:
    case 577:
        nMainGearAxis = 1;
        nSecondaryGearAxis = 0;
        fSecondRetractAngleL = 130.0f * PI / 180.0f;
        break;
    case 520:
        nMainGearAxis = 0;
        fRetractAngleL = -90.0f * PI / 180.0f;
        fRetractAngleR = -90.0f * PI / 180.0f;
        nSecondaryGearAxis = 0;
        fSecondRetractAngleL = -80.0f * PI / 180.0f;
        fSecondRetractAngleR = 130.0f * PI / 180.0f;
        break;
    case 553:
        nMainGearAxis = 0;
        fRetractAngleL = 75.0f * PI / 180.0f;
        fRetractAngleR = 75.0f * PI / 180.0f;
        break;
    case 592:
        nMainGearAxis = 0;
        fRetractAngleL = 130.0f * PI / 180.0f;
        fRetractAngleR = 130.0f * PI / 180.0f;
        nSecondaryGearAxis = 0;
        fSecondRetractAngleL = -130.0f * PI / 180.0f;
        break;
    }

    if (nMainGearAxis >= 0)
    {
        SetComponentRotation(m_aCarNodes[21], nMainGearAxis, fRetractAngleL * CMaths::Abs(m_fLGearAngle), true);
        SetComponentRotation(m_aCarNodes[22], nMainGearAxis, fRetractAngleR * CMaths::Abs(m_fLGearAngle), true);
    }
    if (nSecondaryGearAxis >= 0)
    {
        SetComponentRotation(m_aCarNodes[23], nSecondaryGearAxis, fSecondRetractAngleL * CMaths::Abs(m_fLGearAngle),
                             true);
        if (fSecondRetractAngleR > 0.0f)
            SetComponentRotation(m_aCarNodes[24], nSecondaryGearAxis, fSecondRetractAngleR * CMaths::Abs(m_fLGearAngle),
                                 true);
    }

    if (GetModelIndex() == 592)
    {
        SetComponentRotation(m_aCarNodes[24], 0, ANDROM_COL_ANGLE_MULT * m_nSuspensionHydraulics, true);
    }
    else if (GetModelIndex() == 520)
    {
        float fNozzleAngle = m_nSuspensionHydraulics * HALFPI / HARRIER_NOZZLE_ROTATE_LIMIT;

        SetComponentRotation(m_aCarNodes[6], 0, fNozzleAngle, true);
        SetComponentRotation(m_aCarNodes[3], 0, fNozzleAngle, true);

        if (m_nVehicleFlags.bEngineOn)
        {
            float thrust = (m_fThrottleControl + 1.0f) * 0.5f;

            if (m_nSuspensionHydraulics >= HARRIER_NOZZLE_SWITCH_LIMIT)
                DoHeliDustEffect(thrust, 2.0f);
            else if (m_fxSysHeliDust)
            {
                m_fxSysHeliDust->Kill();
                m_fxSysHeliDust = NULL;
                m_heliDustRatio = 0.0f;
            }

            RwMatrix *pNozzleMat1 = RwFrameGetMatrix(m_aCarNodes[6]);
            RwMatrix *pNozzleMat2 = RwFrameGetMatrix(m_aCarNodes[3]);

            for (int32 i = 0; i < 4; i++)
            {
                RwMatrix *pParentMat = GetRwMatrix();
                if (pParentMat && m_fxSysNozzle[i] == NULL)
                {
                    CVector offset(0.0f, 0.0f, 0.0f);
                    m_fxSysNozzle[i] = g_fxMan.CreateFxSystem("jetthrust", (RwV3d *)&offset, pParentMat, false);
                    if (m_fxSysNozzle[i])
                    {
                        m_fxSysNozzle[i]->Play();
                        m_fxSysNozzle[i]->SetLocalParticles(true);
                        m_fxSysNozzle[i]->CopyParentMatrix();
                    }
                }
            }

            if (m_fxSysNozzle[0])
            {
                CVector offset0(0.7f, -0.45f, 0.05f);
                // the original passes the frame's RwMatrix itself as operator*'s CMatrix (no conversion is called)
                CMatrix nozzleMat = GetMatrix() * *(CMatrix *)pNozzleMat1;
                m_fxSysNozzle[0]->SetMatrix((RwMatrix *)&nozzleMat);
                m_fxSysNozzle[0]->SetOffsetPos((RwV3d *)&offset0);
                m_fxSysNozzle[0]->SetConstTime(true, thrust);
            }

            if (m_fxSysNozzle[1])
            {
                CVector offset1(-0.82f, -0.45f, 0.05f);
                CMatrix nozzleMat = GetMatrix() * *(CMatrix *)pNozzleMat1;
                m_fxSysNozzle[1]->SetMatrix((RwMatrix *)&nozzleMat);
                m_fxSysNozzle[1]->SetOffsetPos((RwV3d *)&offset1);
                m_fxSysNozzle[1]->SetConstTime(true, thrust);
            }

            if (m_fxSysNozzle[2])
            {
                CVector offset2(0.63f, -0.45f, 0.07f);
                CMatrix nozzleMat = GetMatrix() * *(CMatrix *)pNozzleMat2;
                m_fxSysNozzle[2]->SetMatrix((RwMatrix *)&nozzleMat);
                m_fxSysNozzle[2]->SetOffsetPos((RwV3d *)&offset2);
                m_fxSysNozzle[2]->SetConstTime(true, thrust);
            }

            if (m_fxSysNozzle[3])
            {
                CVector offset3(-0.75f, -0.45f, 0.07f);
                CMatrix nozzleMat = GetMatrix() * *(CMatrix *)pNozzleMat2;
                m_fxSysNozzle[3]->SetMatrix((RwMatrix *)&nozzleMat);
                m_fxSysNozzle[3]->SetOffsetPos((RwV3d *)&offset3);
                m_fxSysNozzle[3]->SetConstTime(true, thrust);
            }
        }
        else
        {
            for (int32 i = 0; i < 4; i++)
            {
                if (m_fxSysNozzle[i])
                {
                    m_fxSysNozzle[i]->Kill();
                    m_fxSysNozzle[i] = NULL;
                }
            }

            if (m_fxSysHeliDust)
            {
                m_fxSysHeliDust->Kill();
                m_fxSysHeliDust = NULL;
                m_heliDustRatio = 0.0f;
            }
        }
    }
    else if (GetModelIndex() == 539)
    {
        if (m_aCarNodes[23])
        {
            CColModel &colModel = GetColModel();
            CCollisionData *pColData = colModel.GetCollisionData();

            CVector wheelPosn;
            pModelInfo->GetWheelPosn(0, wheelPosn, false);
            matrix.Attach(RwFrameGetMatrix(m_aCarNodes[23]), false);

            const float SKIRT_DRAG_SHEAR_MULT = 2.0f;
            const float SKIRT_DRAG_SHEAR_LIMIT = 0.3f;
            matrix.GetUp().y = MAX(-SKIRT_DRAG_SHEAR_LIMIT,
                                   MIN(SKIRT_DRAG_SHEAR_LIMIT,
                                       SKIRT_DRAG_SHEAR_MULT * DotProduct(m_vecMoveSpeed, GetMatrix().GetForward())));
            matrix.GetUp().x = MAX(-SKIRT_DRAG_SHEAR_LIMIT,
                                   MIN(SKIRT_DRAG_SHEAR_LIMIT,
                                       SKIRT_DRAG_SHEAR_MULT * DotProduct(m_vecMoveSpeed, GetMatrix().GetRight())));

            const float SKIRT_LEAN_BLEND_RATE = 0.9f;
            float fRate = CMaths::Pow(SKIRT_LEAN_BLEND_RATE, CTimer::GetTimeStep());

            float fAveFwdDiffZ = ((m_aWheelSuspensionHeights[0] - m_aWheelSuspensionHeights[1]) +
                                  (m_aWheelSuspensionHeights[2] - m_aWheelSuspensionHeights[3])) *
                                 0.5f;
            fAveFwdDiffZ /= pColData->m_pLineArray[0].m_vecStart.y - pColData->m_pLineArray[1].m_vecStart.y;

            const float SKIRT_LEAN_SHEAR_FWD_LIMIT = 0.1f;
            if (fAveFwdDiffZ > SKIRT_LEAN_SHEAR_FWD_LIMIT)
                fAveFwdDiffZ = SKIRT_LEAN_SHEAR_FWD_LIMIT;
            else if (fAveFwdDiffZ < -SKIRT_LEAN_SHEAR_FWD_LIMIT)
                fAveFwdDiffZ = -SKIRT_LEAN_SHEAR_FWD_LIMIT;

            matrix.GetForward().z = (1.0f - fRate) * fAveFwdDiffZ + fRate * matrix.GetForward().z;

            float fAveRightDiffZ = ((m_aWheelSuspensionHeights[2] - m_aWheelSuspensionHeights[0]) +
                                    (m_aWheelSuspensionHeights[3] - m_aWheelSuspensionHeights[1])) *
                                   0.5f;
            fAveRightDiffZ /= pColData->m_pLineArray[3].m_vecStart.x - pColData->m_pLineArray[1].m_vecStart.x;

            const float SKIRT_LEAN_SHEAR_SIDE_LIMIT = 0.1f;
            if (fAveRightDiffZ > SKIRT_LEAN_SHEAR_SIDE_LIMIT)
                fAveRightDiffZ = SKIRT_LEAN_SHEAR_SIDE_LIMIT;
            else if (fAveRightDiffZ < -SKIRT_LEAN_SHEAR_SIDE_LIMIT)
                fAveRightDiffZ = -SKIRT_LEAN_SHEAR_SIDE_LIMIT;

            matrix.GetRight().z = (1.0f - fRate) * fAveRightDiffZ + fRate * matrix.GetRight().z;

            float fAveWheelZ = (m_aWheelSuspensionHeights[0] + m_aWheelSuspensionHeights[2] +
                                m_aWheelSuspensionHeights[1] + m_aWheelSuspensionHeights[3]) *
                               0.25f;
            fAveWheelZ = 1.0f + (fAveWheelZ - wheelPosn.z) / (pModelInfo->m_wheelScale * -0.5f);

            const float SKIRT_SCALE_Z_MAX_LIMIT = 1.3f;
            fAveWheelZ = MIN(fAveWheelZ, SKIRT_SCALE_Z_MAX_LIMIT);

            matrix.GetUp().z = fRate * matrix.GetUp().z + (1.0f - fRate) * fAveWheelZ;

            matrix.UpdateRW();
        }
    }

    const float PLANE_BOUNCE_PANEL_RETURN_MULT = 0.03f;
    const float PLANE_BOUNCE_PANEL_DAMP_MULT = 0.98f;
    for (int i = 0; i < 3; i++)
    {
        if (BouncingPanels[i].GetCompIndex() > -1)
            BouncingPanels[i].ProcessPanel(this, m_aCarNodes[BouncingPanels[i].GetCompIndex()], m_vecOldMoveSpeed,
                                           m_vecOldTurnSpeed, PLANE_BOUNCE_PANEL_RETURN_MULT,
                                           PLANE_BOUNCE_PANEL_DAMP_MULT);
    }

    m_vecOldMoveSpeed = m_vecMoveSpeed + m_vecMoveFriction;
    m_vecOldTurnSpeed = m_vecTurnSpeed + m_vecTurnFriction;

    if (GetModelIndex() == 539)
        CShadows::StoreShadowForVehicle(this, VEHICLE_SHADOW_CAR);
    else if (GetModelIndex() == 577 || GetModelIndex() == 592)
        CShadows::StoreShadowForVehicle(this, VEHICLE_SHADOW_HUGEPLANE);
    else
        CShadows::StoreShadowForVehicle(this, VEHICLE_SHADOW_PLANE);

    if (!m_nVehicleFlags.bIsDrowning && GetModelIndex() != 464 && GetModelIndex() != 539)
    {
        float dotProd = DotProduct(m_vecMoveSpeed, GetMatrix().GetUp()) * (pFlyingHandling->fAttackLiftMult * 6400.0f);
        dotProd = CMaths::Abs(dotProd) - 32.0f;
        dotProd = MAX(dotProd, 0.0f);
        uint8 alpha = dotProd;

        CVector wingOffset = pModelInfo->GetPosnOnVehicle(VEHICLE_MISC_D_POSN);
        CVector wingOffset2 = pModelInfo->GetPosnOnVehicle(VEHICLE_MISC_D_POSN);
        wingOffset2.x -= 0.1f;

        CVector wingPos1 = GetMatrix() * wingOffset;
        CVector wingPos2 = GetMatrix() * wingOffset2;
        CMotionBlurStreaks::RegisterStreak((u_native)this, 255, 255, 255, alpha, wingPos1, wingPos2);

        wingOffset.x = -wingOffset.x;
        wingOffset2.x = -wingOffset2.x;
        wingPos1 = GetMatrix() * wingOffset;
        wingPos2 = GetMatrix() * wingOffset2;
        CMotionBlurStreaks::RegisterStreak((u_native)this + 1, 255, 255, 255, alpha, wingPos1, wingPos2);
    }

    if (m_fxActive)
    {
        if (GetModelIndex() == 512)
        {
            FxPrtMult_c fxMults(1.0f, 1.0f, 1.0f, 0.4f, 1.0f, 1.0f, 0.2f);
            CVector cropSprayOffset(0.0f, -0.5f, -0.5f);
            CVector pos = GetMatrix() * cropSprayOffset;
            CVector vel = m_vecMoveSpeed * 10.0f;
            vel.z -= 3.0f;
            g_fx.m_fxSysSmokeHuge->AddParticle((RwV3d *)&pos, (RwV3d *)&vel, 0.0f, &fxMults, -1.0f, 1.2f, 0.6f, false);
        }
        else if (GetModelIndex() == 513)
        {
            FxPrtMult_c fxMults(1.0f, 0.0f, 0.0f, 0.4f, 1.0f, 1.0f, 0.3f);
            CVector smokeOffset(0.0f, -5.0f, 0.0f);
            CVector pos = GetMatrix() * smokeOffset;
            CVector vel = m_vecMoveSpeed * 10.0f;
            g_fx.m_fxSysSmokeHuge->AddParticle((RwV3d *)&pos, (RwV3d *)&vel, 0.0f, &fxMults, -1.0f, 1.2f, 0.6f, false);
        }
    }

    if (GetModelIndex() == 460 && m_nPhysicalFlags.bIsInWater)
        DoBoatSplashes(GunElevation);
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

    Damage.m_Wheel[0] = 2;
    Damage.m_Wheel[1] = 2;
    Damage.m_Wheel[2] = 2;
    Damage.m_Wheel[3] = 2;
}

void CPlane::SetGearDown()
{
    m_fLGearAngle = 0.0f;
    m_fAirResistance = pHandling->fDragCoeff * 0.5f / 1000.0f;

    Damage.m_Wheel[0] = 0;
    Damage.m_Wheel[1] = 0;
    Damage.m_Wheel[2] = 0;
    Damage.m_Wheel[3] = 0;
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
    CVector TestCoors = TheCamera.GetPosition();

    if ((TestCoors - CVector(-1073.0f, -675.0f, 50.0f)).Magnitude() < 200.0f)
        return true;

    if (TestCoors.x > -2743.0f && TestCoors.x < -2626.0f && TestCoors.y > 1300.0f && TestCoors.y < 2200.0f)
        return true;

    if (TestCoors.x > -1668.0f && TestCoors.x < -1122.0f && TestCoors.y > 541.0f && TestCoors.y < 1118.0f)
        return true;

    return false;
}

bool CPlane::AreWeInNoBigPlaneZone()
{
    CVector TestCoors = TheCamera.GetPosition();

    if ((TestCoors - CVector(1522.0f, -1237.0f, 0.0f)).Magnitude2D() < 800.0f)
        return true;

    if ((TestCoors - CVector(-1836.0f, 659.0f, 0.0f)).Magnitude2D() < 800.0f)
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
            if (!(NumPlanesAndHelis > 4 || CGame::currArea != 0 || AreWeInNoPlaneZone() ||
                  CCutsceneMgr::IsCutsceneProcessing()))
            {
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
                    if ((CWeather::WeatherRegion == 0 || CWeather::WeatherRegion == 4) &&
                        CWeather::OldWeatherType != 19 && CWeather::NewWeatherType != 19 &&
                        !(FindPlayerVehicle(-1, false) &&
                          (FindPlayerVehicle(-1, false)->GetVehicleAppearance() == 3 ||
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
                             !(FindPlayerVehicle(-1, false) &&
                               (FindPlayerVehicle(-1, false)->GetVehicleAppearance() == 3 ||
                                FindPlayerVehicle(-1, false)->GetVehicleAppearance() == 5)))
                    {
                        GenPlane_ModelIndex = (CGeneral::GetRandomNumber() & 1) == 0 ? 577 : 592;
                        GenPlane_Status = 1;
                    }
                }
            }
            else
                GenPlane_LastTimeGenerated = CTimer::GetTimeInMilliseconds();
            break;
        case 1:
            if (CStreaming::HasModelLoaded(GenPlane_ModelIndex))
            {
                if (GenPlane_ModelIndex == 497)
                {
                    CVector Coors, TargetCoors;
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
                    if (bBigPlane || (GenPlane_ModelIndex == 520))
                    {
                        pPlane->ExtendedRemovalRange = 360;
                        if (bBigPlane)
                            pPlane->SetUsesCollision(false);
                    }
                    else
                    {
                        pPlane->ExtendedRemovalRange = 150;
                    }

                    if (GenPlane_ModelIndex == 520)
                    {
                        pPlane->AutoPilot.Mission = 59;
                        pPlane->m_nSuspensionHydraulics = 0;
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
