// Not matching yet (38 of 41 functions match with `tools/funcdiff.py`; build it from `src/Code/Task/` to check):
// - CTaskUtilityLineUpPedWithCar::ProcessPed: same size now (4252 bytes), three spots differ: the moves that rotate
//   r5/r8/r10 around the cosf/sinf calls of GetRight's no-matrix path (+0x79a, +0x7ac: the cycle goes the other way)
//   and, in both slerp branches, the order of the translate stores after UpdateMatrix (the original has the x/y strd
//   before the z reload; the pre-RA order is the same in both: z, y, x). The getout slerp (lines 2734-2772) was vector
//   code because the SLP vectorizer turned the merge block's four rwQuatSlerp phis (x, y, z, real) into one <4 x
//   float> phi; the original's phis there come in another order (its sin pair has rSclFrom first, the getin pair
//   rSclTo first), which SLP can't vectorize. That order is mem2reg's: SROA's first run hands it the allocas from the
//   last declared to the first, and each quick-path one is replaced by the list's last entry, so the getout group
//   (positions 19-24 after the 19 quick-path locals of its RtQuatConvertToMatrix and sin macros) keeps its own order
//   only if at least ~4 more allocas declared before it take the phi path. The DWARF's four flags bBlendUpToGround ...
//   bBlendToPosition (lines 2109-2112, all const 0) do that once they are stored to outside the entry block: the
//   FAKEMATCH stores in `if (pAnim)`. Where the original stored them is unknown; any block but the entry gives the
//   same bytes (a placement sweep, 2026-11-02). Also from the DWARF: bIsUpsideDown is `= false` and set in an `if`
//   (line 2118's columns fit `if(pVehicle->GetMatrix().GetUp().z <= -0.8f)`, 2122 tests it), fTotalTime holds 600
//   (`= 600.0f;` before the division), and the bike branch's getin blend is `MIN(1.0f, 2.0f * t)` (one location,
//   `vmovle`). Left in the DWARF: fGravityZStep has a location (d1, the sum movespeed.z + step) in the original and
//   none in ours; line 2467:27 is `pPed->m_vecMoveSpeed.z = <that sum>`, 2454:37 reads the ped's z and 2457 holds
//   the sum (40/41/64), so the original likely assigns the sum to fGravityZStep; not decoded.
// - CCarEnterExit::GetNearestCarPassengerDoor: 1092 bytes against 1008. The structure follows the line table (the
//   rear doors are checked after the tandem/front if-else, pModelInfo at function scope); ours spends the extra
//   bytes normalising bFreeDoor (cmp/movne) at several merges and placing the 999.0 defaults. The first InstCombine
//   (cc-debug.sh -debug-only=instcombine) slices the i8 phi web from bFreeDoor.1 (the merge after the tandem/front
//   if-else) and leaves bFreeDoor.0 (after the tandem's first door) an i8 phi read through `extract.t` truncs. The
//   original does the same (corrected 2026-10-31): it also normalises bFreeDoor.0 once, `cmp r5, #0; it ne; movne r5,
//   #1` at 0x507768, but in one block reached only by the tandem's second door's three failing tests (and the
//   threaded passenger test of the first door), which also sets that door's 999.0 defaults. Ours puts a trunc in
//   each of the three tests' blocks (the incoming blocks of bFreeDoor.1), so the cmp/movne runs before each branch
//   and moves bFreeDoor to another register. IR surgery (a non-empty block joining the three failing edges before
//   SROA, the success path going past it) gives 1012; so does writing that door as one `if (A && B && C) {...}
//   else {...}` whose else only stores to promoted locals (`v2DToBackRight.x = 999.0f; ...` or even `bFreeDoor =
//   bFreeDoor;`): the else block survives the first SimplifyCFG and holds the single trunc. Not used: the line table
//   has that door's three tests on lines 109, 111 and 113 (each line's first operand at the `||` column of a nested
//   if, as for lines 95-99 and 125-129), and their last branches at 109:68, 111:71, 113:88, past the end of the
//   draft's lines, where clang puts an `&&`'s column (the RHS of an `||` that is the LHS of an `&&` branches at the
//   `&&`'s column); the same columns at lines 78/80 (the AnimGroup 15/16 case) are unexplained, and an `&&` chain
//   puts its last operand's branch at the condition's start, not at 113:88. `int bFreeDoor` (diagnostic, the DWARF
//   says bool) gives 1020.
// - CCarEnterExit::GetPositionToOpenCarDoor: 904 bytes against 908. The original keeps the front-door test of
//   iOffsetType a branch that the `bRearDoor && AnimGroup == 101` path jumps past; ours turns it into selects, and
//   GVN's load PRE makes a phi [AnimGroup, 101] because the AnimGroup load sits behind the rear-door test. The result
//   and pModelInfo also swap r4/r5. Traced (2026-10-31, -print-after-all, -debug-only=simplifycfg): the pre-inliner
//   SimplifyCFG folds the rear test (FoldTwoEntryPHINode) and then the front test into selects; the original's front
//   test is still a branch at JumpThreading (LVI knows (iDoor|2)==11 on the `&& AnimGroup == 101` true edge and
//   threads it to the rear select). The `movs r1, #0x65` is GVN: the 907 AnimGroup load is PRE'd into a phi and the
//   second iteration's propagateEquality rewrites its true-edge incoming to 101; in the original the 883 load
//   dominates the 907 one before GVN (no phi). `bRearDoor & (AnimGroup == 101)` (non-short-circuit) removes the 101
//   but not the selects; 15 shapes of the iOffsetType chain (else-if with the explicit rear test, default 2,
//   ternary, switch, nested) all stay at 904, and so do the chain in a bare `{ int iOffsetType; ... }` block (912
//   with iOffsetType left unset on the 101 path, 916 with `iOffsetType = 1` there: the original's 101 path does go
//   through the rear select). bRearDoor's DW_AT_const_value 0 and fWideVehicleXBlendOffset's leading `=0` location
//   entry need `= false` / `= 0.0f` on their declarations (dwcmp --loclists is clean with them; no byte change).
//   Columns: iOffsetType (line 893) is in a lexical block that covers the whole non-bike branch from line 883's first instruction
//   ([0x507d26,0x507d86) and [0x507ec6,0x508056)); line 890's fSeatOffsetDist (col 50) is one tab deeper than 883
//   (the else's statement); 894's `||` is at 29 and 898's at 34, which fit `if (iDoor == CAR_DOOR_RF || iDoor ==
//   CAR_DOOR_LF)` and `else if (iDoor == CAR_DOOR_RR || iDoor == CAR_DOOR_LR)` (the explicit rear test) one tab
//   deeper than the draft's chain (tab-indented draft: 28). Line 883's ldrb (39) and cmp (49) are AnimGroup's and
//   `==`'s columns of `if (bRearDoor && vehicle.pHandling->AnimGroup == 101)`, where ours puts the merged test at the
//   `&&` (17); its orr (the rear test) at 883:75 is past the end of that text: unexplained.
// CCarEnterExit::IsVehicleStealable matched with the DWARF's locals: the parameter is `vehicleToSteal` with a local
// `CVehicle &vehicle` (line 1259), and upsideDownCarChecker (1264) and pPedGroup (1278) in nested blocks: two nested
// ifs whose conditions chain the tests, `return true` innermost and one `return false` at the end.
// IsClearToDriveAway matched with the line table's declaration order: `const CVector &vCentre =
// vehicle.GetPosition();` (line 1305) before vDir, colPoint and `pColEntity = NULL` after the scale (1309-1310).
#include "TaskCarUtils.h"
#include "../Collision/ColModel.h"
#include "../Collision/ColLine.h"
#include "../Collision/ColPoint.h"
#include "../Collision/ColSphere.h"
#include "../Collision/Collision.h"
#include "../Event/Events.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Control/script.h"
#include "../Core/World.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedType.h"
#include "../Core/Camera.h"
#include "../Core/Pad.h"
#include "../Core/Timer.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/pedplacement.h"
#include "../Maths/matrix.h"
#include "../../RWMBR/SDK/include/mbr/rtquat.h"
#include "../../RWMBR/SDK/tool/slerp/rtslerp.h"
#include "../Animation/AnimBlendHierarchy.h"
#include "../Animation/AnimBlendSequence.h"
#include "../Renderer/Streaming.h"
#include "TaskCar.h"
#include "TaskCarAccessories.h"
#include "../Vehicles/Automobile.h"
#include "../Vehicles/Bike.h"
#include "../Vehicles/VehicleAnimGroupData.h"
#include "../Vehicles/Vehicle.h"
#include "../Vehicles/handlingMgr.h"

const float CCarEnterExit::ms_fSmallTurnAmount = 0.01f;
const float CCarEnterExit::ms_fMinSpeedPlayerCanStepOutCar = 0.24f;
const float CCarEnterExit::ms_fMinSpeedPlayerCanJumpOutCar = 0.4f;
const float CCarEnterExit::ms_fMaxSpeed_CanDragPedOut = 0.1f;
const float CCarEnterExit::ms_fMaxSpeed_PlayerCanDragPedOut = 0.2f;
float CCarEnterExit::ms_fPlayerMinQuitTime = 500.0f;
CVector CCarEnterExit::ms_vecPedGetUpAnimOffset;
CVector CCarEnterExit::ms_vecPedQuickDraggedOutCarAnimOffset;
bool CCarEnterExit::ms_bPedOffsetsCalculated;
CVector CCarEnterExit::ms_vecPedBedLAnimOffset;
CVector CCarEnterExit::ms_vecPedBedRAnimOffset;
CVector CCarEnterExit::ms_vecPedDeskAnimOffset;
CVector CCarEnterExit::ms_vecPedChairAnimOffset;

bool CCarEnterExit::GetNearestCarPassengerDoor(const CPed &ped, const CVehicle &vehicle, CVector &vDoorPos, int &iDoor,
                                               const bool bRequireSeatNotBeingUsed, const bool bRequireDoorNotBeingUsed,
                                               const bool bRequireDoorNotBlocked)
{
    CVector vDoorPositionFrontRight;
    CVector vDoorPositionBackLeft;
    CVector vDoorPositionBackRight;

    CVector2D v2DToFrontRight(999.0f, 999.0f);
    CVector2D v2DToBackLeft(999.0f, 999.0f);
    CVector2D v2DToBackRight(999.0f, 999.0f);

    CVector2D v2DToNearestDoor;

    bool bFreeDoor = false;

    switch (vehicle.pHandling->AnimGroup)
    {
    case 15:
    case 16:
        if (bRequireDoorNotBeingUsed && (vehicle.m_nGettingInFlags & 4))
            return false;
        if (bRequireDoorNotBlocked && !IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RF, NULL))
            return false;

        vDoorPos = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_RF);
        iDoor = CAR_DOOR_RF;
        return true;
    }

    if (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || (vehicle.pHandling->mFlags & MF_TANDEM_SEATING))
    {
        if (!bRequireSeatNotBeingUsed || !vehicle.pPassengers[0])
        {
            if (!bRequireDoorNotBeingUsed || !(vehicle.m_nGettingInFlags & 2))
            {
                if (!bRequireDoorNotBlocked || IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LR, NULL))
                {
                    vDoorPositionBackLeft = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_LR);
                    v2DToBackLeft.x = vDoorPositionBackLeft.x - ped.GetPosition().x;
                    v2DToBackLeft.y = vDoorPositionBackLeft.y - ped.GetPosition().y;
                    bFreeDoor = true;
                }
            }
        }

        if (!bRequireSeatNotBeingUsed || !vehicle.pPassengers[0])
        {
            if (!bRequireDoorNotBeingUsed || !(vehicle.m_nGettingInFlags & 8))
            {
                if (!bRequireDoorNotBlocked || IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RR, NULL))
                {
                    vDoorPositionBackRight = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_RR);
                    v2DToBackRight.x = vDoorPositionBackRight.x - ped.GetPosition().x;
                    v2DToBackRight.y = vDoorPositionBackRight.y - ped.GetPosition().y;
                    bFreeDoor = true;
                }
            }
        }
    }
    else
    {
        if (!bRequireSeatNotBeingUsed || !vehicle.pPassengers[0])
        {
            if (!bRequireDoorNotBeingUsed || !(vehicle.m_nGettingInFlags & 4))
            {
                if (!bRequireDoorNotBlocked || IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RF, NULL))
                {
                    vDoorPositionFrontRight = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_RF);
                    v2DToFrontRight.x = vDoorPositionFrontRight.x - ped.GetPosition().x;
                    v2DToFrontRight.y = vDoorPositionFrontRight.y - ped.GetPosition().y;
                    bFreeDoor = true;
                }
            }
        }
    }

    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(vehicle.GetModelIndex());
    if (pModelInfo->GetNumberOfDoors() > 2)
    {
        if (!(vehicle.pHandling->mFlags & MF_FORCE_DOORS_CHECK) ||
            (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_CAR && ((CAutomobile &)vehicle).m_aCarNodes[CAR_DOOR_LR]))
        {
            if (!bRequireSeatNotBeingUsed || !vehicle.pPassengers[1])
            {
                if (!bRequireDoorNotBeingUsed || !(vehicle.m_nGettingInFlags & 2))
                {
                    if (!bRequireDoorNotBlocked || IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LR, NULL))
                    {
                        vDoorPositionBackLeft = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_LR);
                        v2DToBackLeft.x = vDoorPositionBackLeft.x - ped.GetPosition().x;
                        v2DToBackLeft.y = vDoorPositionBackLeft.y - ped.GetPosition().y;
                        bFreeDoor = true;
                    }
                }
            }
        }

        if (!(vehicle.pHandling->mFlags & MF_FORCE_DOORS_CHECK) ||
            (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_CAR && ((CAutomobile &)vehicle).m_aCarNodes[CAR_DOOR_RR]))
        {
            if (!bRequireSeatNotBeingUsed || !vehicle.pPassengers[2])
            {
                if (!bRequireDoorNotBeingUsed || !(vehicle.m_nGettingInFlags & 8))
                {
                    if (!bRequireDoorNotBlocked || IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RR, NULL))
                    {
                        vDoorPositionBackRight = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_RR);
                        v2DToBackRight.x = vDoorPositionBackRight.x - ped.GetPosition().x;
                        v2DToBackRight.y = vDoorPositionBackRight.y - ped.GetPosition().y;
                        bFreeDoor = true;
                    }
                }
            }
        }
    }

    vDoorPos = vDoorPositionFrontRight;
    iDoor = CAR_DOOR_RF;
    v2DToNearestDoor = v2DToFrontRight;

    if (v2DToBackLeft.MagnitudeSqr() < v2DToNearestDoor.MagnitudeSqr())
    {
        iDoor = CAR_DOOR_LR;
        v2DToNearestDoor = v2DToBackLeft;
        vDoorPos = vDoorPositionBackLeft;
    }

    if (v2DToBackRight.MagnitudeSqr() < v2DToNearestDoor.MagnitudeSqr())
    {
        iDoor = CAR_DOOR_RR;
        vDoorPos = vDoorPositionBackRight;
    }

    return bFreeDoor;
}

bool CCarEnterExit::IsRoomForPedToLeaveCar(const CVehicle &vehicle, const int iDoor, CVector *pvecCarJackOffset)
{
    CVector vecLocalSeatPosition, Seat, ExitPoint, ExtendedExitPoint, AnimExitPoint, vecAnimPos, Diff;
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(vehicle.GetModelIndex());
    CColPoint TestColPoint;
    CEntity *TestEntity = NULL;
    TestColPoint.SetPosition(0.0f, 0.0f, 0.0f);
    float Length, ZCeiling, ZFloor;
    bool bReturnValue = false;

    if ((vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.UsesTandemSeating()))
    {
        if (iDoor == CAR_DOOR_RR || iDoor == CAR_DOOR_LR)
            vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
        else
            vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();

        if (iDoor == CAR_DOOR_LF || iDoor == CAR_DOOR_LR)
            vecLocalSeatPosition.x = -vecLocalSeatPosition.x;
    }
    else
    {
        switch (iDoor)
        {
        case CAR_DOOR_LF:
            vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
            vecLocalSeatPosition.x = -vecLocalSeatPosition.x;
            break;
        case CAR_DOOR_RF:
            vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
            break;
        case CAR_DOOR_LR:
            vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
            vecLocalSeatPosition.x = -vecLocalSeatPosition.x;
            break;
        case CAR_DOOR_RR:
            vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
            break;
        default:
            return false;
        }
    }

    Seat = vehicle.GetMatrix() * vecLocalSeatPosition;
    ExitPoint = GetPositionToOpenCarDoor(vehicle, iDoor);

    if (pvecCarJackOffset)
    {
        vecAnimPos = *pvecCarJackOffset;
        if (iDoor == CAR_DOOR_RF || iDoor == CAR_DOOR_RR)
            vecAnimPos.x = -vecAnimPos.x;
        AnimExitPoint = Multiply3x3(vehicle.GetMatrix(), vecAnimPos);
        ExitPoint += AnimExitPoint;
    }

    if (vehicle.GetMatrix().GetUp().z < 0.0f)
    {
        Seat.z += 0.5f;
        ExitPoint.z += 0.5f;
    }

    Diff = ExitPoint - Seat;
    Diff.z = 0.0f;

    if (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        ExitPoint.z += 0.2f;
        ExtendedExitPoint = ExitPoint;
        ExitPoint.z += 0.35f;
    }
    else
    {
        Length = Diff.Magnitude();
        ExtendedExitPoint = Seat + Diff * ((Length + 0.35f) / Length);
        ExtendedExitPoint.z = ExitPoint.z;
    }

    if (!CWorld::GetIsLineOfSightClear(Seat, ExtendedExitPoint, true, false, false, true, false, false, false))
        return false;

    bool bTestBuildings = vehicle.GetBaseVehicleType() != VEHICLE_TYPE_TRAIN;
    CEntity *pHitEntity = CWorld::TestSphereAgainstWorld(ExitPoint, 0.35f, (CEntity *)&vehicle, bTestBuildings, true,
                                                         false, true, false, false);
    if (pHitEntity && !(pHitEntity->GetModelIndex() == 608 && vehicle.GetModelIndex() == 577))
    {
        if (pHitEntity != vehicle.m_pAttachToEntity)
            return false;
    }

    if (CWorld::ProcessVerticalLine(ExitPoint, 1000.0f, TestColPoint, TestEntity, true, false, false, true, false,
                                    false, NULL))
    {
        ZCeiling = TestColPoint.GetPosition().z;
        if (ZCeiling > ExitPoint.z && ZCeiling < ExitPoint.z + 0.6f)
            return false;
    }
    else
        ZCeiling = TestColPoint.GetPosition().z;

    if (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BOAT || vehicle.GetModelIndex() == 417 ||
        vehicle.GetModelIndex() == 447 || vehicle.GetModelIndex() == 460 || vehicle.GetModelIndex() == 539)
    {
        ZFloor = ZCeiling - 1.0f;
    }
    else
    {
        if (!CWorld::ProcessVerticalLine(ExitPoint, -1000.0f, TestColPoint, TestEntity, true, false, false, true, false,
                                         false, NULL))
            return false;
        ZFloor = TestColPoint.GetPosition().z;
    }

    if (ZCeiling >= ZFloor || ZCeiling == 0.0f)
        bReturnValue = true;
    return bReturnValue;
}

bool CCarEnterExit::GetNearestCarDoor(const CPed &ped, const CVehicle &vehicle, CVector &vDoorPos, int &iDoor)
{
    CVector *pvecJackingDriverDoor = vehicle.pDriver ? &ms_vecPedQuickDraggedOutCarAnimOffset : NULL;
    CVector *pvecJackingPassengerDoor = vehicle.pPassengers[0] ? &ms_vecPedQuickDraggedOutCarAnimOffset : NULL;

    const CVector vecDoorPositionLeft = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_LF);
    const CVector vecDoorPositionRight = GetPositionToOpenCarDoor(vehicle, CAR_DOOR_RF);

    if ((vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE && vehicle.GetVehicleType() != VEHICLE_TYPE_BMX) ||
        vehicle.GetVehicleType() == VEHICLE_TYPE_QUADBIKE)
    {
        pvecJackingDriverDoor = NULL;
        pvecJackingPassengerDoor = NULL;

        if (ped.GetPedIntelligence()->GetTaskActive()->GetTaskType() !=
                CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER &&
            CMaths::Abs(vehicle.GetMatrix().GetRight().z) < 0.1f)
        {
            CVector vecTemp = ped.GetPosition() - vehicle.GetPosition();
            float f2PedHeading = CMaths::ATan2(-vecTemp.x, vecTemp.y);
            f2PedHeading -= vehicle.GetHeading();

            if (f2PedHeading > PI)
                f2PedHeading -= TWOPI;
            else if (f2PedHeading < -PI)
                f2PedHeading += TWOPI;

            if (CMaths::Abs(f2PedHeading) < PI / 6.0f)
            {
                if ((ped.IsPlayer() && ped.GetPlayerData()->m_moveBlendRatio > 1.5f && iDoor == 0) ||
                    (!ped.IsPlayer() && ped.GetPedType() != PEDTYPE_COP && ped.GetMoveState() == PEDMOVE_RUN &&
                     ped.m_pPedStats->m_nTemper > 65 && iDoor == 0) ||
                    iDoor == CAR_WINDSCREEN)
                {
                    if (IsRoomForPedToLeaveCar(vehicle, CAR_WINDSCREEN, pvecJackingDriverDoor))
                    {
                        iDoor = CAR_WINDSCREEN;
                        vDoorPos = GetPositionToOpenCarDoor(vehicle, CAR_WINDSCREEN);
                        return true;
                    }
                }
            }
        }
    }
    else if (vehicle.m_nVehicleFlags.bIsBus || vehicle.m_nVehicleFlags.bLowVehicle)
    {
        pvecJackingDriverDoor = NULL;
        pvecJackingPassengerDoor = NULL;
    }

    CVector2D vec2DToLeft;
    vec2DToLeft.x = vecDoorPositionLeft.x - ped.GetPosition().x;
    vec2DToLeft.y = vecDoorPositionLeft.y - ped.GetPosition().y;

    CVector2D vec2DToRight;
    vec2DToRight.x = vecDoorPositionRight.x - ped.GetPosition().x;
    vec2DToRight.y = vecDoorPositionRight.y - ped.GetPosition().y;

    if (vehicle.m_pVehicleBeingTowed)
    {
        if (vec2DToLeft.MagnitudeSqr() < vec2DToRight.MagnitudeSqr())
        {
            if (IsPathToDoorBlockedByVehicleCollisionModel(ped, *vehicle.m_pVehicleBeingTowed, vecDoorPositionLeft))
            {
                vec2DToLeft.x = 999.9f;
                vec2DToLeft.y = 999.9f;
            }
        }
        else
        {
            if (IsPathToDoorBlockedByVehicleCollisionModel(ped, *vehicle.m_pVehicleBeingTowed, vecDoorPositionRight))
            {
                vec2DToRight.x = 999.9f;
                vec2DToRight.y = 999.9f;
            }
        }
    }

    if ((vehicle.pHandling->mFlags & MF_FORCE_DOORS_CHECK) && vehicle.GetBaseVehicleType() == VEHICLE_TYPE_CAR &&
        (!((CAutomobile &)vehicle).m_aCarNodes[CAR_DOOR_LF] || !((CAutomobile &)vehicle).m_aCarNodes[CAR_DOOR_RF]))
    {
        if (((CAutomobile &)vehicle).m_aCarNodes[CAR_DOOR_LF] &&
            IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, pvecJackingDriverDoor))
        {
            iDoor = CAR_DOOR_LF;
            vDoorPos = vecDoorPositionLeft;
            return true;
        }
        if (((CAutomobile &)vehicle).m_aCarNodes[CAR_DOOR_RF] &&
            IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RF, pvecJackingDriverDoor))
        {
            iDoor = CAR_DOOR_RF;
            vDoorPos = vecDoorPositionLeft;
            return true;
        }
        return false;
    }

    if (iDoor && IsRoomForPedToLeaveCar(vehicle, iDoor, pvecJackingDriverDoor))
    {
        if (iDoor == CAR_DOOR_LF)
        {
            vDoorPos = vecDoorPositionLeft;
            return true;
        }
        if (iDoor == CAR_DOOR_RF)
        {
            vDoorPos = vecDoorPositionRight;
            return true;
        }
        return false;
    }

    if (vehicle.pDriver &&
        (CPedGroups::AreInSameGroup(vehicle.pDriver, &ped) || vehicle.pDriver->m_nPedFlags.bDontDragMeOutCar))
        return false;

    if (vehicle.m_nVehicleFlags.bIsBus || vec2DToLeft.MagnitudeSqr() < vec2DToRight.MagnitudeSqr())
    {
        if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, pvecJackingDriverDoor))
        {
            iDoor = CAR_DOOR_LF;
            vDoorPos = vecDoorPositionLeft;
            return true;
        }
        if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RF, pvecJackingPassengerDoor))
        {
            iDoor = CAR_DOOR_RF;
            vDoorPos = vecDoorPositionRight;
            return true;
        }
        return false;
    }

    if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_RF, pvecJackingPassengerDoor))
    {
        if (vehicle.pPassengers[0] &&
            !(vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.UsesTandemSeating()))
        {
            if (CPedGroups::AreInSameGroup(vehicle.pPassengers[0], &ped) ||
                vehicle.pPassengers[0]->m_nPedFlags.bDontDragMeOutCar || vehicle.GetVehicleCreatedBy() == 2)
            {
                if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, pvecJackingDriverDoor))
                {
                    iDoor = CAR_DOOR_LF;
                    vDoorPos = vecDoorPositionLeft;
                    return true;
                }
            }
        }

        if ((vehicle.m_nGettingInFlags & 4) && IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, pvecJackingDriverDoor))
        {
            iDoor = CAR_DOOR_LF;
            vDoorPos = vecDoorPositionLeft;
            return true;
        }

        iDoor = CAR_DOOR_RF;
        vDoorPos = vecDoorPositionRight;
        return true;
    }

    if (IsRoomForPedToLeaveCar(vehicle, CAR_DOOR_LF, pvecJackingDriverDoor))
    {
        iDoor = CAR_DOOR_LF;
        vDoorPos = vecDoorPositionLeft;
        return true;
    }
    return false;
}

int CCarEnterExit::ComputeDoorFlag(const CVehicle &vehicle, const int iDoor, const bool bSettingFlags)
{
    if (bSettingFlags && (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.UsesTandemSeating()))
    {
        switch (iDoor)
        {
        case CAR_DOOR_RF:
            return 5;
        case CAR_DOOR_RR:
            return 10;
        case CAR_DOOR_LF:
            return 5;
        case CAR_DOOR_LR:
            return 10;
        case CAR_WINDSCREEN:
            return 5;
        }
    }
    else
    {
        switch (iDoor)
        {
        case CAR_DOOR_RF:
            return 4;
        case CAR_DOOR_RR:
            return 8;
        case CAR_DOOR_LF:
            return 1;
        case CAR_DOOR_LR:
            return 2;
        case CAR_WINDSCREEN:
            return 1;
        }
    }
    return 0;
}

int CCarEnterExit::ComputeOppositeDoorFlag(const CVehicle &vehicle, const int iDoor, const bool bSettingFlags)
{
    if (bSettingFlags && (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.UsesTandemSeating()))
    {
        switch (iDoor)
        {
        case CAR_DOOR_RF:
            return 5;
        case CAR_DOOR_RR:
            return 10;
        case CAR_DOOR_LF:
            return 5;
        case CAR_DOOR_LR:
            return 10;
        case CAR_WINDSCREEN:
            return 5;
        }
    }
    else
    {
        switch (iDoor)
        {
        case CAR_DOOR_RF:
            return 1;
        case CAR_DOOR_RR:
            return 2;
        case CAR_DOOR_LF:
            return 4;
        case CAR_DOOR_LR:
            return 8;
        case CAR_WINDSCREEN:
            return 4;
        }
    }
    return 0;
}

bool CCarEnterExit::IsDriverDoorFlag(const CVehicle &vehicle, const uint8 flag, const bool bSettingFlags)
{
    bool bIsDriverDoor = false;
    if (bSettingFlags && (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.UsesTandemSeating()))
    {
        if (flag == 5)
            bIsDriverDoor = true;
    }
    else
    {
        if (flag == 1)
            bIsDriverDoor = true;
    }
    return bIsDriverDoor;
}

CVector CCarEnterExit::GetPositionToOpenCarDoor(const CVehicle &vehicle, const int iDoor)
{
    CVector vecLocalSeatPosition;
    CVector vecAnimationOffset;
    CVector vecPositionToRunAnim;
    CVector vecPositionOfCar;
    float fWideVehicleXBlendOffset = 0.0f;
    bool bRearDoor = false;
    CVehicle *pVehicle = (CVehicle *)&vehicle;

    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(vehicle.GetModelIndex());

    if ((vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.UsesTandemSeating()))
    {
        if (iDoor == CAR_WINDSCREEN)
        {
            vecAnimationOffset = CVehicleAnimGroupData::ComputeAnimDoorOffsets(vehicle.pHandling->AnimGroup, 2);
            vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
            vecAnimationOffset.x = -vecAnimationOffset.x;
            vecAnimationOffset.z = -vecAnimationOffset.z;
            vecPositionToRunAnim = vecAnimationOffset + vecLocalSeatPosition;
        }
        else
        {
            vecAnimationOffset = CVehicleAnimGroupData::ComputeAnimDoorOffsets(vehicle.pHandling->AnimGroup, 0);
            if (iDoor == CAR_DOOR_RR || iDoor == CAR_DOOR_LR)
                vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
            else
                vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();

            if (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
            {
                if (iDoor == CAR_DOOR_RF || iDoor == CAR_DOOR_RR)
                    vecAnimationOffset.x = -vecAnimationOffset.x;
                ((CBike *)pVehicle)
                    ->GetCorrectedWorldDoorPosition(vecPositionToRunAnim, vecAnimationOffset, vecLocalSeatPosition);
                return vecPositionToRunAnim;
            }

            fWideVehicleXBlendOffset = vehicle.pHandling->fSeatOffsetDist;
            if (iDoor == CAR_DOOR_RF || iDoor == CAR_DOOR_RR)
            {
                vecAnimationOffset.x = -vecAnimationOffset.x;
                vecLocalSeatPosition.x += fWideVehicleXBlendOffset;
            }
            else
                vecLocalSeatPosition.x -= fWideVehicleXBlendOffset;

            vecPositionToRunAnim = vecLocalSeatPosition - vecAnimationOffset;
        }
        vecPositionToRunAnim = vehicle.GetMatrix() * vecPositionToRunAnim;
    }
    else
    {
        bRearDoor = iDoor == CAR_DOOR_RR || iDoor == CAR_DOOR_LR;
        if (bRearDoor && vehicle.pHandling->AnimGroup == 101)
            fWideVehicleXBlendOffset = 0.0f;
        else
            fWideVehicleXBlendOffset = vehicle.pHandling->fSeatOffsetDist;

        int iOffsetType;
        if (iDoor == CAR_DOOR_RF || iDoor == CAR_DOOR_LF)
            iOffsetType = 0;
        else if (bRearDoor)
            iOffsetType = 1;
        else
            iOffsetType = 2;
        vecAnimationOffset = CVehicleAnimGroupData::ComputeAnimDoorOffsets(vehicle.pHandling->AnimGroup, iOffsetType);

        switch (iDoor)
        {
        case CAR_DOOR_LF:
            vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
            vecLocalSeatPosition.x = -(vecLocalSeatPosition.x + fWideVehicleXBlendOffset);
            break;
        case CAR_DOOR_RF:
            vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
            vecLocalSeatPosition.x += fWideVehicleXBlendOffset;
            vecAnimationOffset.x = -vecAnimationOffset.x;
            break;
        case CAR_DOOR_LR:
            vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
            vecLocalSeatPosition.x = -(vecLocalSeatPosition.x + fWideVehicleXBlendOffset);
            break;
        case CAR_DOOR_RR:
            vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
            vecLocalSeatPosition.x += fWideVehicleXBlendOffset;
            vecAnimationOffset.x = -vecAnimationOffset.x;
            break;
        default:
            vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
            vecAnimationOffset = CVector(0.0f, 0.0f, 0.0f);
            break;
        }

        vecPositionToRunAnim = vecLocalSeatPosition - vecAnimationOffset;

        if (vehicle.GetVehicleType() == VEHICLE_TYPE_MONSTERTRUCK ||
            (vehicle.GetVehicleType() != VEHICLE_TYPE_PLANE && (vehicle.pHandling->mFlags & MF_IS_BIG)))
            vecPositionToRunAnim.z = 0.95f - vehicle.GetHeightAboveRoad();

        vecPositionToRunAnim = Multiply3x3(vehicle.GetMatrix(), vecPositionToRunAnim);
        vecPositionToRunAnim += vehicle.GetPosition();

        vecLocalSeatPosition = Multiply3x3(vehicle.GetMatrix(), vecLocalSeatPosition);
        vecLocalSeatPosition += vehicle.GetPosition();
    }

    return vecPositionToRunAnim;
}

bool CCarEnterExit::IsCarDoorInUse(const CVehicle &vehicle, const int iDoor, const int iDoorOpposite)
{
    bool bDoorInUse = false;
    if (iDoor)
    {
        uint8 doorFlag = 0;
        switch (iDoor)
        {
        case CAR_DOOR_RF:
            doorFlag = 4;
            break;
        case CAR_DOOR_RR:
            doorFlag = 8;
            break;
        case CAR_DOOR_LF:
        case CAR_WINDSCREEN:
            doorFlag = 1;
            break;
        case CAR_DOOR_LR:
            doorFlag = 2;
            break;
        }
        bDoorInUse = (vehicle.m_nGettingInFlags & doorFlag) || (vehicle.m_nGettingOutFlags & doorFlag);
    }

    bool bOppositeDoorInUse = false;
    if (iDoorOpposite)
    {
        uint8 doorFlag = 0;
        switch (iDoorOpposite)
        {
        case CAR_DOOR_RF:
            doorFlag = 4;
            break;
        case CAR_DOOR_RR:
            doorFlag = 8;
            break;
        case CAR_DOOR_LF:
        case CAR_WINDSCREEN:
            doorFlag = 1;
            break;
        case CAR_DOOR_LR:
            doorFlag = 2;
            break;
        }
        bOppositeDoorInUse = (vehicle.m_nGettingInFlags & doorFlag) || (vehicle.m_nGettingOutFlags & doorFlag);
    }

    return bDoorInUse || bOppositeDoorInUse;
}

bool CCarEnterExit::IsCarDoorReady(const CVehicle &vehicle, const int iDoor)
{
    return vehicle.IsDoorReady(iDoor) || vehicle.IsDoorFullyOpen(iDoor);
}

bool CCarEnterExit::CarHasDoorToOpen(const CVehicle &vehicle, const int iDoor)
{
    return !vehicle.IsDoorMissing(iDoor) && !vehicle.IsDoorFullyOpen(iDoor);
}

bool CCarEnterExit::CarHasDoorToClose(const CVehicle &vehicle, const int iDoor)
{
    return !vehicle.IsDoorMissing(iDoor) && !vehicle.IsDoorClosed(iDoor);
}

bool CCarEnterExit::CarHasOpenableDoor(const CVehicle &vehicle, const int iDoor, const CPed &ped)
{
    return vehicle.CanPedOpenLocks(&ped);
}

bool CCarEnterExit::CarHasPartiallyOpenDoor(const CVehicle &vehicle, const int iDoor)
{
    return !vehicle.IsDoorMissing(iDoor) && !vehicle.IsDoorFullyOpen(iDoor) && !vehicle.IsDoorClosed(iDoor);
}

bool CCarEnterExit::IsVehicleHealthy(const CVehicle &vehicle)
{
    return vehicle.GetStatus() != STATUS_WRECKED;
}

bool CCarEnterExit::IsPedHealthy(const CPed &ped)
{
    return ped.m_nHealth > 0.0f;
}

bool CCarEnterExit::IsCarQuickJackPossible(const CVehicle &vehicle, const int iDoor, const CPed &ped)
{
    if (iDoor == CAR_DOOR_LF && vehicle.GetBaseVehicleType() == VEHICLE_TYPE_CAR &&
        !vehicle.IsDoorMissing(CAR_DOOR_LF) && vehicle.IsDoorClosed(CAR_DOOR_LF) && vehicle.CanPedOpenLocks(&ped))
        return false;
    return false;
}

bool CCarEnterExit::IsCarSlowJackRequired(const CVehicle &vehicle, const int iDoor, const CPed &ped)
{
    if ((vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.UsesTandemSeating()))
    {
        switch (iDoor)
        {
        case CAR_DOOR_RF:
        case CAR_DOOR_LF:
        case CAR_WINDSCREEN:
            return vehicle.pDriver != NULL;
        case CAR_DOOR_RR:
        case CAR_DOOR_LR:
            return vehicle.pPassengers[0] != NULL;
        }
        return false;
    }

    switch (vehicle.pHandling->AnimGroup)
    {
    case 15:
    case 16:
        if (iDoor == CAR_DOOR_LF)
            return vehicle.pDriver != NULL;
        return false;
    }

    switch (iDoor)
    {
    case CAR_DOOR_LF:
        return vehicle.pDriver != NULL;
    case CAR_DOOR_RF:
        return vehicle.pPassengers[0] != NULL;
    case CAR_DOOR_LR:
        return vehicle.pPassengers[1] != NULL;
    case CAR_DOOR_RR:
        return vehicle.pPassengers[2] != NULL;
    }
    return false;
}

CPed *CCarEnterExit::ComputeQuickJackedPed(const CVehicle &vehicle, const int iDoor)
{
    CPed *pJackedPed = NULL;
    switch (iDoor)
    {
    case CAR_DOOR_LF:
        pJackedPed = vehicle.pDriver;
        break;
    case CAR_DOOR_LR:
        pJackedPed = vehicle.pPassengers[1];
        break;
    }
    return pJackedPed;
}

CPed *CCarEnterExit::ComputeSlowJackedPed(const CVehicle &vehicle, const int iDoor)
{
    CPed *pJackedPed = NULL;
    if ((vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.UsesTandemSeating()))
    {
        switch (iDoor)
        {
        case CAR_DOOR_RF:
        case CAR_DOOR_LF:
        case CAR_WINDSCREEN:
            pJackedPed = vehicle.pDriver;
            break;
        case CAR_DOOR_RR:
        case CAR_DOOR_LR:
            pJackedPed = vehicle.pPassengers[0];
            break;
        }
    }
    else
    {
        switch (iDoor)
        {
        case CAR_DOOR_LF:
            pJackedPed = vehicle.pDriver;
            break;
        case CAR_DOOR_RF:
            pJackedPed = vehicle.pPassengers[0];
            break;
        case CAR_DOOR_LR:
            pJackedPed = vehicle.pPassengers[1];
            break;
        case CAR_DOOR_RR:
            pJackedPed = vehicle.pPassengers[2];
            break;
        }
    }
    return pJackedPed;
}

bool CCarEnterExit::IsVehicleStealable(const CVehicle &vehicleToSteal, const CPed &ped)
{
    CVehicle &vehicle = (CVehicle &)vehicleToSteal;
    if (vehicle.GetVehicleType() == VEHICLE_TYPE_HELI || vehicle.GetVehicleType() == VEHICLE_TYPE_PLANE)
        return false;

    if ((vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.GetBaseVehicleType() == VEHICLE_TYPE_CAR) &&
        (vehicle.GetVehicleCreatedBy() == 1 || vehicle.GetVehicleCreatedBy() == 3 || ped.m_pMyVehicle == &vehicle))
    {
        CUpsideDownCarCheck upsideDownCarChecker;
        if (!upsideDownCarChecker.IsCarUpsideDown(&vehicle) && vehicle.CanBeDriven() == true &&
            !vehicle.IsLawEnforcementVehicle() &&
            !(vehicle.pDriver && (vehicle.pDriver->GetCharCreatedBy() == MISSION_CHAR || vehicle.pDriver->IsPlayer() ||
                                  ped.GetPedIntelligence()->IsFriendlyWith(*vehicle.pDriver) ||
                                  CPedGroups::AreInSameGroup(&ped, vehicle.pDriver))))
        {
            CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(&ped);
            if (!(pPedGroup && pPedGroup->IsAnyoneUsingCar(vehicle)) && !vehicle.m_pFire &&
                vehicle.m_nHealth > 600.0f && !vehicle.IsUpsideDown() && !vehicle.IsOnItsSide() &&
                IsClearToDriveAway(vehicle))
                return true;
        }
    }
    return false;
}

bool CCarEnterExit::IsClearToDriveAway(const CVehicle &vehicle)
{
    CColModel &colModel = CModelInfo::GetColModel(vehicle.GetModelIndex());
    const CBox &colBox = colModel.GetBoundBox();
    const float fLength = colBox.m_vecMax.y - colBox.m_vecMin.y;
    const CVector &vCentre = vehicle.GetPosition();
    CVector vDir = vehicle.GetMatrix().GetForward();
    vDir *= fLength * 0.5f + 1.5f;

    CColPoint colPoint;
    CEntity *pColEntity = NULL;
    const bool bHit = CWorld::ProcessLineOfSight(vCentre + vDir, vCentre, colPoint, pColEntity, true, true, false,
                                                 false, false, true, true, false);
    return !bHit || pColEntity == &vehicle;
}

int CCarEnterExit::ComputeTargetDoorToExit(const CVehicle &vehicle, const CPed &ped)
{
    int iTargetDoor = -1;

    if (vehicle.pDriver == &ped)
        return CAR_DOOR_LF;

    switch (vehicle.pHandling->AnimGroup)
    {
    case 15:
    case 16:
        return CAR_DOOR_RF;
    default:
        if (vehicle.pPassengers[0] == &ped)
        {
            iTargetDoor =
                (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || (vehicle.pHandling->mFlags & MF_TANDEM_SEATING))
                    ? CAR_DOOR_LR
                    : CAR_DOOR_RF;
        }
        else if (vehicle.pPassengers[1] == &ped)
            iTargetDoor = CAR_DOOR_LR;
        else if (vehicle.pPassengers[2] == &ped)
            iTargetDoor = CAR_DOOR_RR;
        break;
    }
    return iTargetDoor;
}

int CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(const CVehicle &vehicle, const int iSeat)
{
    int iTargetDoor = -1;

    if (vehicle.m_nVehicleFlags.bIsBus)
        return CAR_DOOR_RF;

    switch (iSeat)
    {
    case 0:
        iTargetDoor =
            (vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || (vehicle.pHandling->mFlags & MF_TANDEM_SEATING))
                ? CAR_DOOR_LR
                : CAR_DOOR_RF;
        break;
    case 1:
        iTargetDoor = CAR_DOOR_LR;
        break;
    case 2:
        iTargetDoor = CAR_DOOR_RR;
        break;
    }
    return iTargetDoor;
}

int CCarEnterExit::ComputePassengerIndexFromCarDoor(const CVehicle &vehicle, const int iDoor)
{
    if ((vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE || vehicle.UsesTandemSeating()))
    {
        switch (iDoor)
        {
        case CAR_DOOR_RR:
        case CAR_DOOR_LR:
            return 0;
        }
    }
    else
    {
        switch (iDoor)
        {
        case CAR_DOOR_RF:
            return 0;
        case CAR_DOOR_RR:
            return 2;
        case CAR_DOOR_LR:
            return 1;
        }
    }
    return -1;
}

bool CCarEnterExit::IsPlayerToQuitCarEnter(const CPed &ped, const CVehicle &vehicle, const int iEnterCarStartTime,
                                           CTask *pSubTask)
{
    CPad *pPad = ((CPlayerPed &)ped).GetPadFromPlayer();
    float fTaskHeading = ped.GetCurrentHeading();
    bool bResult = false;
    bool bAtTheCar = false;

    if (pSubTask)
    {
        switch (pSubTask->GetTaskType())
        {
        case CTaskTypes::TASK_COMPLEX_LEAVE_CAR:
        case CTaskTypes::TASK_SIMPLE_CAR_OPEN_DOOR_FROM_OUTSIDE:
        case CTaskTypes::TASK_SIMPLE_CAR_OPEN_LOCKED_DOOR_FROM_OUTSIDE:
        case CTaskTypes::TASK_SIMPLE_BIKE_PICK_UP:
        case CTaskTypes::TASK_SIMPLE_CAR_QUICK_DRAG_PED_OUT:
        case CTaskTypes::TASK_SIMPLE_CAR_SLOW_DRAG_PED_OUT:
            bAtTheCar = true;
        case CTaskTypes::TASK_SIMPLE_STAND_STILL:
        case CTaskTypes::TASK_COMPLEX_FALL_AND_GET_UP:
        case CTaskTypes::TASK_SIMPLE_CAR_ALIGN:
        case CTaskTypes::TASK_SIMPLE_CAR_CLOSE_DOOR_FROM_INSIDE:
        case CTaskTypes::TASK_SIMPLE_CAR_GET_IN:
        case CTaskTypes::TASK_SIMPLE_CAR_SHUFFLE:
        case CTaskTypes::TASK_SIMPLE_CAR_SET_PED_IN_AS_DRIVER:
        case CTaskTypes::TASK_SIMPLE_CAR_SET_PED_OUT:
        case CTaskTypes::TASK_SIMPLE_WAIT_UNTIL_PED_OUT_CAR:
            if (DotProduct(ped.GetPosition() - vehicle.GetPosition(), vehicle.GetMatrix().GetRight()) > 0.0f)
                fTaskHeading = (PI / 2.0f) + vehicle.GetHeading();
            else
                fTaskHeading = -(PI / 2.0f) + vehicle.GetHeading();

            if (vehicle.GetMatrix().GetUp().z < 0.0f)
            {
                fTaskHeading += PI;
                if (fTaskHeading > PI)
                    fTaskHeading -= (2.0f * PI);
            }
            if (fTaskHeading > PI)
                fTaskHeading -= (2.0f * PI);
            else if (fTaskHeading < -PI)
                fTaskHeading += (2.0f * PI);
            break;
        }
    }

    if (vehicle.m_pFire)
        bResult = true;
    else if (pPad->DisablePlayerControls)
    {
    }
    else if (bAtTheCar && pPad->MeleeAttackJustDown())
        bResult = true;
    else if (bAtTheCar || (float)(CTimer::GetTimeInMilliseconds() - iEnterCarStartTime) > ms_fPlayerMinQuitTime)
    {
        CVector2D vecStick(pPad->GetPedWalkLeftRight(), pPad->GetPedWalkUpDown());
        float fInputDirn =
            CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -vecStick.x, vecStick.y) - TheCamera.Orientation;
        float fInputMag = vecStick.Magnitude() * (1.0f / 128.0f);
        if (fInputDirn > fTaskHeading + PI)
            fInputDirn -= (2.0f * PI);
        else if (fInputDirn < fTaskHeading - PI)
            fInputDirn += (2.0f * PI);
        if (fInputMag > 0.75f && CMaths::Abs(fInputDirn - fTaskHeading) > (PI / 4.0f))
            bResult = true;
    }
    return bResult;
}

bool CCarEnterExit::IsPathToDoorBlockedByVehicleCollisionModel(const CPed &ped, CVehicle &vehicle,
                                                               const CVector &door_pos)
{
    if (vehicle.GetModelIndex() == 577)
        return false;

    CColModel &cm = vehicle.GetColModel();
    CCollisionData *pColData = cm.GetCollisionData();
    CMatrix &mat = vehicle.GetMatrix();
    CMatrix objspace_mat;
    Invert(mat, objspace_mat);
    CVector objspace_pedpos;
    objspace_pedpos.FromMultiply(objspace_mat, ped.GetPosition());
    CVector objspace_doorpos;
    objspace_doorpos.FromMultiply(objspace_mat, door_pos);

    CColSphere csphere;
    CColLine line;
    int i;

    line.m_vecStart = objspace_pedpos;
    line.m_vecEnd = objspace_doorpos;
    line.m_vecEnd.z = line.m_vecStart.z;

    for (i = 0; i < pColData->m_nNoOfSpheres; i++)
    {
        csphere.m_vecCentre = pColData->m_pSphereArray[i].m_vecCentre;
        csphere.m_vecCentre.z = line.m_vecStart.z;
        csphere.m_fRadius = pColData->m_pSphereArray[i].m_fRadius;
        bool isects = CCollision::TestLineSphere(line, csphere);
        if (isects)
            break;
    }

    return i != pColData->m_nNoOfSpheres;
}

void CCarEnterExit::MakeUndraggedPassengerPedsLeaveCar(const CVehicle &vehicle, const CPed *pDraggedPed,
                                                       const CPed *pDraggingPed)
{
    for (int i = 0; i < vehicle.m_nMaxPassengers; i++)
    {
        CPed *pPassenger = vehicle.pPassengers[i];
        if (pPassenger && pPassenger != pDraggedPed && !pPassenger->m_nPedFlags.bStayInCarOnJack)
        {
            CEventPedEnteredMyVehicle event(pDraggingPed, &vehicle, ComputeTargetDoorToExit(vehicle, *pPassenger));
            pPassenger->GetPedIntelligence()->AddEvent(event, false);
        }
    }
}

void CCarEnterExit::MakeUndraggedDriverPedLeaveCar(const CVehicle &vehicle, const CPed &pedGettingIn)
{
    CPed *pDriver = vehicle.pDriver;
    CEventDraggedOutCar event(&vehicle, &pedGettingIn, true);
    pDriver->GetPedIntelligence()->AddEvent(event, false);
}

void CCarEnterExit::RemoveCarSitAnim(const CPed &ped)
{
    CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)ped.m_pRwObject, 0x1000);
    while (pAnim)
    {
        pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
        pAnim->SetBlendDelta(-1000.0f);
        pAnim = RpAnimBlendGetNextAssociation(pAnim, 0x1000);
    }

    CAnimManager::BlendAnimation((RpClump *)ped.m_pRwObject, ped.m_motionAnimGroup, ANIM_STD_IDLE, 1000.0f);
}

void CCarEnterExit::RemoveGetInAnims(const CPed &ped)
{
    CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)ped.m_pRwObject, ASSOC_PARTIAL);
    while (pAnim)
    {
        pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
        pAnim->SetBlendDelta(-1000.0f);
        pAnim = RpAnimBlendGetNextAssociation(pAnim, ASSOC_PARTIAL);
    }
}

void CCarEnterExit::AddInCarAnim(const CVehicle &Vehicle, CPed *pPed, bool bDriver)
{
    if (bDriver)
    {
        if (((CVehicle &)Vehicle).GetRideAnimData())
        {
            CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject,
                                         ((CVehicle &)Vehicle).GetRideAnimData()->m_animGroup, ANIM_BIKE_RIDE, 1000.0f);
        }
        else if (Vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BOAT)
        {
            if (Vehicle.pHandling->mFlags & MF_SIT_IN_BOAT)
                CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_CAR_SIT, 1000.0f);
            else
                CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_BOAT_DRIVE, 1000.0f);
        }
        else if (Vehicle.m_nVehicleFlags.bLowVehicle)
            CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_CAR_SIT_LO, 1000.0f);
        else
            CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_CAR_SIT, 1000.0f);
    }
    else
    {
        if (((CVehicle &)Vehicle).GetRideAnimData())
        {
            CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject,
                                         ((CVehicle &)Vehicle).GetRideAnimData()->m_animGroup, ANIM_BIKE_RIDE, 1000.0f);
        }
        else if (Vehicle.m_nVehicleFlags.bLowVehicle)
            CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_CAR_SIT_P_LO, 1000.0f);
        else
            CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, ANIM_STD_PED, ANIM_STD_CAR_SIT_P, 1000.0f);
    }
    pPed->StopNonPartialAnims();
}

void CCarEnterExit::SetAnimOffsetForEnterOrExitVehicle()
{
    if (ms_bPedOffsetsCalculated)
        return;

    int iHouseBlock = CAnimManager::GetAnimationBlockIndex("int_house");
    int iOfficeBlock = CAnimManager::GetAnimationBlockIndex("int_office");
    CStreaming::RequestAnimations(iOfficeBlock, 8);
    CStreaming::RequestAnimations(iHouseBlock, 8);
    CStreaming::LoadAllRequestedModels(false);
    CAnimManager::AddAnimBlockRef(iOfficeBlock);
    CAnimManager::AddAnimBlockRef(iHouseBlock);

    {
        CAnimBlendHierarchy *pHier =
            CAnimManager::GetAnimAssociation(ANIM_STD_PED, ANIM_STD_GET_UP)->GetAnimHierarchy();
        CAnimBlendSequence *pSeq = pHier->GetAnimSequences();
        CAnimManager::UncompressAnimation(pHier);
        if (pSeq->GetNumKeyFrames() > 0)
            ms_vecPedGetUpAnimOffset = pSeq->GetKeyFrame(0).m_vecTranslation;
    }

    ms_vecPedQuickDraggedOutCarAnimOffset = CVector(-1.841797f, -0.3261719f, -0.01269531f);

    {
        CAnimBlendHierarchy *pHier =
            CAnimManager::GetAnimAssociation(ANIM_INT_HOUSE_PED, ANIM_INT_BEDRM_BED_IN_L)->GetAnimHierarchy();
        CAnimBlendSequence *pSeq = pHier->GetAnimSequences();
        CAnimManager::UncompressAnimation(pHier);
        if (pSeq->GetNumKeyFrames() > 0)
        {
            ms_vecPedBedLAnimOffset = pSeq->GetKeyFrame(pSeq->GetNumKeyFrames() - 1).m_vecTranslation;
            ms_vecPedBedLAnimOffset -= pSeq->GetKeyFrame(0).m_vecTranslation;
        }
    }
    {
        CAnimBlendHierarchy *pHier =
            CAnimManager::GetAnimAssociation(ANIM_INT_HOUSE_PED, ANIM_INT_BEDRM_BED_IN_R)->GetAnimHierarchy();
        CAnimBlendSequence *pSeq = pHier->GetAnimSequences();
        CAnimManager::UncompressAnimation(pHier);
        if (pSeq->GetNumKeyFrames() > 0)
        {
            ms_vecPedBedRAnimOffset = pSeq->GetKeyFrame(pSeq->GetNumKeyFrames() - 1).m_vecTranslation;
            ms_vecPedBedRAnimOffset -= pSeq->GetKeyFrame(0).m_vecTranslation;
        }
    }
    {
        CAnimBlendHierarchy *pHier =
            CAnimManager::GetAnimAssociation(ANIM_INT_OFFICE_PED, ANIM_INT_OFFICE_DESK_IN)->GetAnimHierarchy();
        CAnimBlendSequence *pSeq = pHier->GetAnimSequences();
        CAnimManager::UncompressAnimation(pHier);
        if (pSeq->GetNumKeyFrames() > 0)
        {
            ms_vecPedDeskAnimOffset = pSeq->GetKeyFrame(pSeq->GetNumKeyFrames() - 1).m_vecTranslation;
            ms_vecPedDeskAnimOffset -= pSeq->GetKeyFrame(0).m_vecTranslation;
        }
    }
    {
        CAnimBlendHierarchy *pHier =
            CAnimManager::GetAnimAssociation(ANIM_INT_HOUSE_PED, ANIM_INT_LOUNGE_CHAIR_IN)->GetAnimHierarchy();
        CAnimBlendSequence *pSeq = pHier->GetAnimSequences();
        CAnimManager::UncompressAnimation(pHier);
        if (pSeq->GetNumKeyFrames() > 0)
        {
            ms_vecPedChairAnimOffset = pSeq->GetKeyFrame(pSeq->GetNumKeyFrames() - 1).m_vecTranslation;
            ms_vecPedChairAnimOffset -= pSeq->GetKeyFrame(0).m_vecTranslation;
        }
    }

    CAnimManager::RemoveAnimBlockRef(iHouseBlock);
    CAnimManager::RemoveAnimBlockRef(iOfficeBlock);
    ms_bPedOffsetsCalculated = true;
}

CTaskUtilityLineUpPedWithCar::CTaskUtilityLineUpPedWithCar(const CVector &vInitialBlendVector, const int iBlendTime,
                                                           const int nZFlag, const int iTargetDoor)
    : m_vInitialBlendVector(vInitialBlendVector),
      m_fGroundZCoord(-999.99f),
      m_iBlendTime(CTimer::GetTimeInMilliseconds() + iBlendTime),
      m_nZFlag(nZFlag),
      m_iTargetDoor(iTargetDoor)
{
}

CTaskUtilityLineUpPedWithCar::~CTaskUtilityLineUpPedWithCar()
{
}

bool CTaskUtilityLineUpPedWithCar::ProcessPed(CPed *pPed, CVehicle *pVehicle, CAnimBlendAssociation *pAnim)
{
    CVector vecOffset;
    float fTotalTime, fCurrTime;
    float fTimeleft, fBlendDelta, fTimeStep;
    float fXBlend = 0.0f, fZBlend = 0.0f;
    bool bBlendUpToGround = false;
    bool bBlendUpFromGround = false;
    bool bBlendDownToSeat = false;
    bool bBlendToPosition = false;
    bool bIsUpsideDown = false;

    if (m_nZFlag == 0)
        pPed->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));

    if (pVehicle->GetMatrix().GetUp().z <= -0.8f)
    {
        bIsUpsideDown = true;
    }

    if (bIsUpsideDown)
    {
        if (m_iTargetDoor == CAR_DOOR_RF || m_iTargetDoor == CAR_DOOR_RR)
            pPed->m_fDesiredHeading = pVehicle->GetHeading() - PI;
        else
            pPed->m_fDesiredHeading = pVehicle->GetHeading();
    }
    else if (m_iTargetDoor == CAR_WINDSCREEN)
    {
        pPed->m_fDesiredHeading = pVehicle->GetHeading() + PI;
    }
    else if (m_nZFlag != 2)
    {
        pPed->m_fDesiredHeading = pVehicle->GetHeading();
    }

    if (pAnim)
    {
        // FAKEMATCH (#1277): the DWARF has these four flags (const 0) but no use of them; stores in a block other than
        // the entry take them off mem2reg's quick path, which is what leaves the getout branch's slerp scalar. Where
        // the original stored them is unknown.
        bBlendUpToGround = false;
        bBlendUpFromGround = false;
        bBlendDownToSeat = false;
        bBlendToPosition = false;
        switch (pAnim->GetAnimId())
        {
        case ANIM_VEH_ALIGN_LHS:
        case ANIM_VEH_ALIGN_RHS:
        case ANIM_VEH_ALIGNHI_LHS:
        case ANIM_VEH_ALIGNHI_RHS:
        {
            fXBlend = 1.0f;
            float f =
                CVehicleAnimGroupData::ComputeCriticalBlendTime(pVehicle->pHandling->AnimGroup, pAnim->GetAnimId());
            float fMod = CMaths::Abs(f);
            if (fMod >= 10.0f)
            {
                f -= 11.0f;
                fMod -= 11.0f;
                const float t = pAnim->GetCurrentTime() / pAnim->GetTotalTime();
                if (f > 0.0f)
                {
                    if (t < fMod)
                        fZBlend = t / fMod;
                    else
                        fZBlend = 1.0f;
                }
                else
                {
                    if (t < fMod)
                        fZBlend = 0.0f;
                    else
                        fZBlend = (t - fMod) / (1.0f - fMod);
                }
            }
            if (pVehicle->GetModelIndex() == 577)
                fZBlend = 1.0f;
            break;
        }
        case ANIM_VEH_OPEN_OUTSIDE_LOCKED_LHS:
        case ANIM_VEH_OPEN_OUTSIDE_LOCKED_RHS:
            fXBlend = 1.0f;
            if (CVehicleAnimGroupData::RunSpecialLockedDoor(pVehicle->pHandling->AnimGroup))
                fZBlend = 1.0f;
            else
                fZBlend = 0.0f;
            break;
        case ANIM_VEH_OPEN_OUTSIDE_FRONT_LHS:
        case ANIM_VEH_OPEN_OUTSIDE_FRONT_RHS:
        case ANIM_VEH_OPEN_OUTSIDE_REAR_LHS:
        case ANIM_VEH_OPEN_OUTSIDE_REAR_RHS:
        {
            fXBlend = 1.0f;
            float f =
                CVehicleAnimGroupData::ComputeCriticalBlendTime(pVehicle->pHandling->AnimGroup, pAnim->GetAnimId());
            if (CMaths::Abs(f) >= 10.0f)
                fZBlend = 1.0f;
            else
                fZBlend = 0.0f;
            if (pVehicle->GetModelIndex() == 577)
                fZBlend = 1.0f;
            break;
        }
        case ANIM_VEH_GETIN_FRONT_LHS:
        case ANIM_VEH_GETIN_FRONT_RHS:
        case ANIM_VEH_GETIN_REAR_LHS:
        case ANIM_VEH_GETIN_REAR_RHS:
        case ANIM_VEH_GETIN_WINDOW:
        {
            fXBlend = 1.0f - pAnim->GetCurrentTime() / pAnim->GetTotalTime();
            const float f =
                CVehicleAnimGroupData::ComputeCriticalBlendTime(pVehicle->pHandling->AnimGroup, pAnim->GetAnimId());
            const float fMod = CMaths::Abs(f);
            if (fMod < 10.0f)
            {
                const float t = pAnim->GetCurrentTime() / pAnim->GetTotalTime();
                if (f > 0.0f)
                {
                    if (t < fMod)
                        fZBlend = t / fMod;
                    else
                        fZBlend = 1.0f;
                }
                else
                {
                    if (t < fMod)
                        fZBlend = 0.0f;
                    else
                        fZBlend = (t - fMod) / (1.0f - fMod);
                }
            }
            else
                fZBlend = 1.0f;
            if (pVehicle->GetModelIndex() == 577)
                fZBlend = 1.0f;
            break;
        }
        case ANIM_VEH_PULLOUT_LHS:
        case ANIM_VEH_PULLOUT_RHS:
        case ANIM_VEH_PULLOUT_WINDOW:
        case ANIM_VEH_CLOSE_OUTSIDE_FRONT_LHS:
        case ANIM_VEH_CLOSE_OUTSIDE_FRONT_RHS:
        case ANIM_VEH_CLOSE_OUTSIDE_REAR_LHS:
        case ANIM_VEH_CLOSE_OUTSIDE_REAR_RHS:
            fXBlend = 1.0f;
            fZBlend = 0.0f;
            break;
        case ANIM_VEH_CLOSE_INSIDE_FRONT_LHS:
        case ANIM_VEH_CLOSE_INSIDE_FRONT_RHS:
        case ANIM_VEH_CLOSE_INSIDE_REAR_LHS:
        case ANIM_VEH_CLOSE_INSIDE_REAR_RHS:
        case ANIM_VEH_SHUFFLE_LHS:
        case ANIM_VEH_SHUFFLE_RHS:
        case ANIM_VEH_CLOSE_DOOR_ROLLING:
            fXBlend = 0.0f;
            fZBlend = 1.0f;
            break;
        case ANIM_VEH_GETOUT_FRONT_LHS:
        case ANIM_VEH_GETOUT_FRONT_RHS:
        case ANIM_VEH_GETOUT_REAR_LHS:
        case ANIM_VEH_GETOUT_REAR_RHS:
        case ANIM_VEH_JACKED_LHS:
        case ANIM_VEH_JACKED_RHS:
        case ANIM_VEH_JUMPOUT_LHS:
        case ANIM_VEH_JUMPOUT_RHS:
        case ANIM_VEH_FALL_OUT_LHS:
        case ANIM_VEH_FALL_OUT_RHS:
        {
            fXBlend = pAnim->GetCurrentTime() / pAnim->GetTotalTime();
            const float f =
                CVehicleAnimGroupData::ComputeCriticalBlendTime(pVehicle->pHandling->AnimGroup, pAnim->GetAnimId());
            const float fMod = CMaths::Abs(f);
            const float t = pAnim->GetCurrentTime() / pAnim->GetTotalTime();
            if (f > 0.0f)
            {
                if (t < fMod)
                    fZBlend = 1.0f - t / fMod;
                else
                    fZBlend = 0.0f;
            }
            else
            {
                if (t < fMod)
                    fZBlend = 1.0f;
                else
                    fZBlend = 1.0f - (t - fMod) / (1.0f - fMod);
            }
            break;
        }
        case ANIM_STD_CRAWLOUT_LHS:
        case ANIM_STD_CRAWLOUT_RHS:
            fXBlend = pAnim->GetCurrentTime() / pAnim->GetTotalTime();
            fZBlend = 0.0f;
            break;
        default:
            break;
        }
    }

    if (m_nZFlag == 2)
        vecOffset = pPed->GetPosition();
    else
        vecOffset = GetPositionToOpenCarDoor(pVehicle, fXBlend, pAnim);

    {
        CVector vecRoadHeight = vecOffset;
        if (pVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BIKE && m_nZFlag != 2)
            vecRoadHeight = GetPositionToOpenCarDoor(pVehicle, 1.0f, pAnim);

        if (!pVehicle->m_nPhysicalFlags.bIsInWater)
        {
            float fSidePos = DotProduct(vecRoadHeight - pVehicle->GetPosition(), pVehicle->GetRight());
            float fMinHeight =
                pVehicle->GetPosition().z - pVehicle->GetHeightAboveRoad() + fSidePos * pVehicle->GetRight().z + 1.0f;
            float fOriginalHeight = vecRoadHeight.z;
            CPedPlacement::FindZCoorForPed(&vecRoadHeight);
            if (vecRoadHeight.z < fMinHeight - 0.5f)
                vecRoadHeight.z = fOriginalHeight;
        }
        else if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BOAT && pVehicle->IsUpsideDown())
            vecRoadHeight.z += 1.0f;

        m_fGroundZCoord = vecRoadHeight.z;
    }

    if (m_nZFlag == 1 || m_nZFlag == 2)
    {
        float fGravityZStep = CTimer::GetTimeStep() * -0.008f;
        if (pPed->GetPosition().z + (pPed->m_vecMoveSpeed.z + fGravityZStep) < m_fGroundZCoord)
        {
            vecOffset.z = m_fGroundZCoord;
            pPed->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
        }
        else
        {
            pPed->m_vecMoveSpeed.z += fGravityZStep;
            vecOffset.z = pPed->GetPosition().z;
        }
    }

    if (m_fGroundZCoord > vecOffset.z)
    {
        if (pAnim && pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE && pAnim->GetAnimId() != ANIM_VEH_GETIN_WINDOW)
        {
            float fBlendDelta = 0.0f;
            if (pAnim->GetAnimId() == ANIM_VEH_GETOUT_FRONT_LHS || pAnim->GetAnimId() == ANIM_VEH_GETOUT_FRONT_RHS ||
                pAnim->GetAnimId() == ANIM_VEH_GETOUT_REAR_LHS || pAnim->GetAnimId() == ANIM_VEH_GETOUT_REAR_RHS)
                fBlendDelta = 1.0f - fXBlend;
            else if (pAnim->GetAnimId() == ANIM_VEH_GETIN_FRONT_LHS || pAnim->GetAnimId() == ANIM_VEH_GETIN_FRONT_RHS ||
                     pAnim->GetAnimId() == ANIM_VEH_GETIN_REAR_LHS || pAnim->GetAnimId() == ANIM_VEH_GETIN_REAR_RHS)
            {
                fBlendDelta = MIN(1.0f, 2.0f * pAnim->GetCurrentTime() / pAnim->GetTotalTime());
            }
            float fFlatRoadHeight = pVehicle->GetPosition().z - pVehicle->GetHeightAboveRoad() + 1.0f;
            vecOffset.z = m_fGroundZCoord + fBlendDelta * (fFlatRoadHeight - m_fGroundZCoord);
        }
        else
            vecOffset.z = m_fGroundZCoord + fZBlend * (vecOffset.z - m_fGroundZCoord);
    }
    else if (m_nZFlag == 0)
        vecOffset.z = m_fGroundZCoord + fZBlend * (vecOffset.z - m_fGroundZCoord);

    if (CTimer::GetTimeInMilliseconds() < m_iBlendTime)
    {
        CVector vecDiffToBlend;
        float fDesiredHeading = CGeneral::LimitRadianAngle(pPed->m_fDesiredHeading);
        float fCurrentHeading = pPed->m_fCurrentHeading;

        fTimeleft = m_iBlendTime - CTimer::GetTimeInMilliseconds();
        fTotalTime = 600.0f;
        fBlendDelta = fTimeleft / fTotalTime;

        if (fBlendDelta <= 0.0f)
        {
            m_vInitialBlendVector.x = 0.0f;
            m_vInitialBlendVector.y = 0.0f;
        }
        m_vInitialBlendVector.z = 0.0f;
        vecDiffToBlend = m_vInitialBlendVector * fBlendDelta;
        vecOffset = vecOffset - vecDiffToBlend;

        if (fCurrentHeading + PI < fDesiredHeading)
            fDesiredHeading -= (2.0f * PI);
        else if (fCurrentHeading - PI > fDesiredHeading)
            fDesiredHeading += (2.0f * PI);

        float fHeadingChange = fCurrentHeading - fDesiredHeading;
        fHeadingChange *= 1.0f - fBlendDelta;
        fCurrentHeading -= fHeadingChange;
        pPed->m_fCurrentHeading = fCurrentHeading;
    }
    else
        pPed->m_fCurrentHeading = pPed->m_fDesiredHeading;

    if (pAnim && (pAnim->GetAnimId() == ANIM_VEH_GETIN_FRONT_LHS || pAnim->GetAnimId() == ANIM_VEH_GETIN_FRONT_RHS ||
                  pAnim->GetAnimId() == ANIM_VEH_GETIN_REAR_LHS || pAnim->GetAnimId() == ANIM_VEH_GETIN_REAR_RHS ||
                  pAnim->GetAnimId() == ANIM_VEH_GETIN_WINDOW))
    {
        CMatrix matCar(pVehicle->GetMatrix());
        if (pAnim->GetAnimId() == ANIM_VEH_GETIN_WINDOW)
        {
            CMatrix matRotZ;
            matRotZ.SetRotateZ(PI);
            matCar *= matRotZ;
        }
        RwMatrix rwMatrixCar;
        RtQuat rwQuatCar;
        matCar.CopyToRwMatrix(&rwMatrixCar);
        RtQuatConvertFromMatrix(&rwQuatCar, &rwMatrixCar);

        CMatrix matPed(pPed->GetMatrix());
        RwMatrix rwMatrixPed;
        RtQuat rwQuatPed;
        matPed.CopyToRwMatrix(&rwMatrixPed);
        RtQuatConvertFromMatrix(&rwQuatPed, &rwMatrixPed);

        const float fFrac = pAnim->GetCurrentTime() / pAnim->GetTotalTime();
        RtQuat rwQuatSlerp;
        RtQuatSlerpCache slerpCache;
        RtQuatSetupSlerpCache(&rwQuatPed, &rwQuatCar, &slerpCache);
        RtQuatSlerp(&rwQuatSlerp, &rwQuatPed, &rwQuatCar, fFrac, &slerpCache);

        CMatrix matNew;
        RwMatrix rwNewMatrix;
        RtQuatConvertToMatrix(&rwQuatSlerp, &rwNewMatrix);
        matNew.UpdateMatrix(&rwNewMatrix);
        matNew.GetTranslate().x = vecOffset.x;
        matNew.GetTranslate().y = vecOffset.y;
        matNew.GetTranslate().z = vecOffset.z;
        pPed->SetMatrix(matNew);
    }
    else if (pAnim &&
             (pAnim->GetAnimId() == ANIM_VEH_GETOUT_FRONT_LHS || pAnim->GetAnimId() == ANIM_VEH_GETOUT_FRONT_RHS ||
              pAnim->GetAnimId() == ANIM_VEH_GETOUT_REAR_LHS || pAnim->GetAnimId() == ANIM_VEH_GETOUT_REAR_RHS ||
              pAnim->GetAnimId() == ANIM_VEH_GETOUT_WINDOW))
    {
        CMatrix matCar(pVehicle->GetMatrix());
        RwMatrix rwMatrixCar;
        RtQuat rwQuatCar;
        matCar.CopyToRwMatrix(&rwMatrixCar);
        RtQuatConvertFromMatrix(&rwQuatCar, &rwMatrixCar);

        CMatrix matPed(pPed->GetMatrix());
        matPed.SetRotateZOnly(pPed->m_fCurrentHeading);
        RwMatrix rwMatrixPed;
        RtQuat rwQuatPed;
        matPed.CopyToRwMatrix(&rwMatrixPed);
        RtQuatConvertFromMatrix(&rwQuatPed, &rwMatrixPed);

        const float fFrac = pAnim->GetCurrentTime() / pAnim->GetTotalTime();
        RtQuat rwQuatSlerp;
        RtQuatSlerpCache slerpCache;
        RtQuatSetupSlerpCache(&rwQuatCar, &rwQuatPed, &slerpCache);
        RtQuatSlerp(&rwQuatSlerp, &rwQuatCar, &rwQuatPed, fFrac, &slerpCache);

        CMatrix matNew;
        RwMatrix rwNewMatrix;
        RtQuatConvertToMatrix(&rwQuatSlerp, &rwNewMatrix);
        matNew.UpdateMatrix(&rwNewMatrix);
        matNew.GetTranslate().x = vecOffset.x;
        matNew.GetTranslate().y = vecOffset.y;
        matNew.GetTranslate().z = vecOffset.z;
        pPed->SetMatrix(matNew);
    }
    else if (fXBlend <= 0.2f && !bIsUpsideDown && pVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BIKE &&
             pVehicle->GetVehicleType() != VEHICLE_TYPE_QUADBIKE)
    {
        CMatrix Matrix(pVehicle->GetMatrix());
        CVector vecDiff, vecFinal;
        vecDiff = GetLocalPositionToOpenCarDoor(pVehicle, 0.0f, pAnim);
        vecFinal = Multiply3x3(Matrix, vecDiff);
        Matrix.GetTranslate().x += vecFinal.x;
        Matrix.GetTranslate().y += vecFinal.y;
        Matrix.GetTranslate().z += vecFinal.z;
        pPed->SetMatrix(Matrix);
    }
    else
    {
        pPed->SetPosition(vecOffset);
        pPed->SetOrientation(0.0f, 0.0f, pPed->m_fCurrentHeading);
    }

    return false;
}

CVector CTaskUtilityLineUpPedWithCar::GetPositionToOpenCarDoor(CVehicle *pVehicle, float XBlend,
                                                               CAnimBlendAssociation *pAnim)
{
    CVector vecPositionToRunAnim;
    CMatrix Matrix(pVehicle->GetMatrix());
    vecPositionToRunAnim = GetLocalPositionToOpenCarDoor(pVehicle, XBlend, pAnim);
    vecPositionToRunAnim = Multiply3x3(Matrix, vecPositionToRunAnim);
    CVector vecPositionOfCar = pVehicle->GetPosition();
    vecPositionToRunAnim += vecPositionOfCar;
    return vecPositionToRunAnim;
}

CVector CTaskUtilityLineUpPedWithCar::GetLocalPositionToOpenCarDoor(CVehicle *pVehicle, float XBlend,
                                                                    CAnimBlendAssociation *pAnim)
{
    CVector vecPositionToRunAnim;
    CVector vecLocalSeatPosition;
    CVector vecAnimationOffset;
    CVector vecPositionOfCar;
    float fWideVehicleXBlendOffset;
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex());

    if (pVehicle->m_nVehicleFlags.bIsVan && (m_iTargetDoor == CAR_DOOR_RR || m_iTargetDoor == CAR_DOOR_LR))
        fWideVehicleXBlendOffset = 0.0f;
    else
        fWideVehicleXBlendOffset = pVehicle->pHandling->fSeatOffsetDist * XBlend;

    int iOffsetType;
    if (pAnim && (pAnim->GetAnimId() == ANIM_VEH_JACKED_LHS || pAnim->GetAnimId() == ANIM_VEH_JACKED_RHS))
        iOffsetType = 0;
    else if (!pAnim ||
             !(pAnim->GetAnimId() == ANIM_STD_CRAWLOUT_LHS || pAnim->GetAnimId() == ANIM_STD_CRAWLOUT_RHS ||
               pAnim->GetAnimId() == ANIM_VEH_GETOUT_FRONT_LHS || pAnim->GetAnimId() == ANIM_VEH_GETOUT_FRONT_RHS ||
               pAnim->GetAnimId() == ANIM_VEH_GETOUT_REAR_LHS || pAnim->GetAnimId() == ANIM_VEH_GETOUT_REAR_RHS ||
               pAnim->GetAnimId() == ANIM_VEH_CLOSE_OUTSIDE_FRONT_LHS ||
               pAnim->GetAnimId() == ANIM_VEH_CLOSE_OUTSIDE_FRONT_RHS ||
               pAnim->GetAnimId() == ANIM_VEH_CLOSE_OUTSIDE_REAR_LHS ||
               pAnim->GetAnimId() == ANIM_VEH_CLOSE_OUTSIDE_REAR_RHS || pAnim->GetAnimId() == ANIM_VEH_FALL_OUT_LHS ||
               pAnim->GetAnimId() == ANIM_VEH_FALL_OUT_RHS))
    {
        if (m_iTargetDoor == CAR_WINDSCREEN)
            iOffsetType = 2;
        else if (m_iTargetDoor == CAR_DOOR_RR || m_iTargetDoor == CAR_DOOR_LR)
            iOffsetType = 1;
        else
            iOffsetType = 0;
    }
    else
    {
        switch (m_iTargetDoor)
        {
        case CAR_DOOR_RF:
        case CAR_DOOR_LF:
            iOffsetType = 0;
            break;
        case CAR_DOOR_RR:
        case CAR_DOOR_LR:
            iOffsetType = 1;
            break;
        case CAR_WINDSCREEN:
            iOffsetType = 2;
            break;
        default:
            iOffsetType = 3;
            break;
        }
    }

    if (pAnim &&
        (pAnim->GetAnimId() == ANIM_VEH_OPEN_OUTSIDE_LOCKED_LHS ||
         pAnim->GetAnimId() == ANIM_VEH_OPEN_OUTSIDE_LOCKED_RHS) &&
        CVehicleAnimGroupData::RunSpecialLockedDoor(pVehicle->pHandling->AnimGroup))
    {
        vecAnimationOffset = CVehicleAnimGroupData::ComputeAnimDoorOffsets(pVehicle->pHandling->AnimGroup, iOffsetType);
        vecAnimationOffset = pAnim->GetBlendAmount() * CVehicleAnimGroupData::ComputeAnimDoorOffsets(0, iOffsetType) +
                             (1.0f - pAnim->GetBlendAmount()) * vecAnimationOffset;
    }
    else
        vecAnimationOffset = CVehicleAnimGroupData::ComputeAnimDoorOffsets(pVehicle->pHandling->AnimGroup, iOffsetType);

    switch (m_iTargetDoor)
    {
    case CAR_DOOR_LF:
        vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
        vecLocalSeatPosition.x = -(vecLocalSeatPosition.x + fWideVehicleXBlendOffset);
        vecPositionToRunAnim = vecLocalSeatPosition - vecAnimationOffset;
        break;
    case CAR_DOOR_RF:
        vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
        vecLocalSeatPosition.x += fWideVehicleXBlendOffset;
        vecAnimationOffset.x = -vecAnimationOffset.x;
        vecPositionToRunAnim = vecLocalSeatPosition - vecAnimationOffset;
        break;
    case CAR_DOOR_LR:
        vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
        vecLocalSeatPosition.x = -(vecLocalSeatPosition.x + fWideVehicleXBlendOffset);
        vecPositionToRunAnim = vecLocalSeatPosition - vecAnimationOffset;
        break;
    case CAR_DOOR_RR:
        vecLocalSeatPosition = pModelInfo->GetBackSeatPosn();
        vecLocalSeatPosition.x += fWideVehicleXBlendOffset;
        vecAnimationOffset.x = -vecAnimationOffset.x;
        vecPositionToRunAnim = vecLocalSeatPosition - vecAnimationOffset;
        break;
    case CAR_WINDSCREEN:
        vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
        vecPositionToRunAnim = vecAnimationOffset + vecLocalSeatPosition;
        break;
    default:
        vecLocalSeatPosition = pModelInfo->GetFrontSeatPosn();
        vecAnimationOffset = CVector(0.0f, 0.0f, 0.0f);
        vecPositionToRunAnim = vecLocalSeatPosition - vecAnimationOffset;
        break;
    }

    if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE && m_iTargetDoor != CAR_WINDSCREEN)
    {
        ((CBike *)pVehicle)
            ->GetCorrectedWorldDoorPosition(vecPositionToRunAnim, vecAnimationOffset, vecLocalSeatPosition);
        vecPositionToRunAnim -= pVehicle->GetPosition();
        vecPositionToRunAnim = Multiply3x3(vecPositionToRunAnim, pVehicle->GetMatrix());
    }

    return vecPositionToRunAnim;
}

void CCarEnterExit::QuitEnteringCar(CPed *pPed, CVehicle *pVehicle, const int iTargetDoor, bool bCarJacker)
{
    RemoveGetInAnims(*pPed);
    pPed->RestartNonPartialAnims();

    if (!RpAnimBlendClumpGetAssociation((RpClump *)pPed->m_pRwObject, ANIM_STD_IDLE))
        CAnimManager::BlendAnimation((RpClump *)pPed->m_pRwObject, pPed->m_motionAnimGroup, ANIM_STD_IDLE, 1000.0f);

    if (bCarJacker)
        pVehicle->m_nVehicleFlags.bIsBeingCarJacked = false;

    if (pVehicle->m_nNumGettingIn)
        pVehicle->m_nNumGettingIn--;

    if ((pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE || pVehicle->UsesTandemSeating()))
    {
        if (iTargetDoor == CAR_DOOR_RF || iTargetDoor == CAR_DOOR_LF)
            pVehicle->ClearGettingInFlags(5);
        else if (iTargetDoor == CAR_DOOR_RR || iTargetDoor == CAR_DOOR_LR)
            pVehicle->ClearGettingInFlags(10);
        ((CBike *)pVehicle)->m_nBikeFlags.bGettingPickedUp = false;
    }
    else
    {
        switch (iTargetDoor)
        {
        case CAR_DOOR_LF:
            if (pVehicle->m_nMaxPassengers)
                pVehicle->ClearGettingInFlags(1);
            else
                pVehicle->ClearGettingInFlags(3);
            break;
        case CAR_DOOR_LR:
            if (pVehicle->m_nMaxPassengers)
                pVehicle->ClearGettingInFlags(2);
            else
                pVehicle->ClearGettingInFlags(3);
            break;
        case CAR_DOOR_RF:
            pVehicle->ClearGettingInFlags(4);
            break;
        case CAR_DOOR_RR:
            pVehicle->ClearGettingInFlags(8);
            break;
        }
    }

    pPed->SetUsesCollision(true);
}

bool CCarEnterExit::SetPedInCarDirect(CPed *pPed, CVehicle *pVehicle, const int iTargetDoor, bool bDriver)
{
    if (bDriver)
    {
        CTaskSimpleCarSetPedInAsDriver task(pVehicle, NULL);
        task.SetIsWarpingPedIntoCar();
        task.ProcessPed(pPed);

        CTaskComplexCarDriveWander *pTask = new CTaskComplexCarDriveWander(pVehicle, pVehicle->AutoPilot.DrivingMode,
                                                                           (float)pVehicle->AutoPilot.CruiseSpeed);
        pTask->SetAsDriver(true);
        pPed->GetPedIntelligence()->AddTaskPrimary(pTask, false);
    }
    else
    {
        const int iPassengerIndex = ComputePassengerIndexFromCarDoor(*pVehicle, iTargetDoor);
        CTaskSimpleCarSetPedInAsPassenger task(pVehicle, iTargetDoor, NULL);
        task.SetIsWarpingPedIntoCar();
        task.ProcessPed(pPed);

        if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
        {
            CTaskComplexCarDrive *pTask = new CTaskComplexCarDrive(pVehicle);
            pTask->SetAsDriver(false);
            pPed->GetPedIntelligence()->AddTaskPrimary(pTask, false);
        }

        if (pVehicle->pDriver && pPed->GetCharCreatedBy() != MISSION_CHAR)
            pPed->m_acquaintances.SetAsAcquaintance(ACQUAINTANCE_TYPE_PED_RESPECT,
                                                    CPedType::GetPedFlag(pVehicle->pDriver->GetPedType()));
        if (pVehicle->pDriver && pVehicle->pDriver->GetCharCreatedBy() != MISSION_CHAR)
            pVehicle->pDriver->m_acquaintances.SetAsAcquaintance(ACQUAINTANCE_TYPE_PED_RESPECT,
                                                                 CPedType::GetPedFlag(pPed->GetPedType()));

        for (int i = 0; i < iPassengerIndex; i++)
        {
            CPed *pPassenger = pVehicle->pPassengers[i];
            if (pPassenger)
            {
                if (pPed->GetCharCreatedBy() != MISSION_CHAR)
                    pPed->m_acquaintances.SetAsAcquaintance(ACQUAINTANCE_TYPE_PED_RESPECT,
                                                            CPedType::GetPedFlag(pPassenger->GetPedType()));
                if (pPassenger->GetCharCreatedBy() != MISSION_CHAR)
                    pPassenger->m_acquaintances.SetAsAcquaintance(ACQUAINTANCE_TYPE_PED_RESPECT,
                                                                  CPedType::GetPedFlag(pPed->GetPedType()));
            }
        }
    }
    return true;
}
