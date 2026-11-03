// CRope::Update doesn't match: it is the original's size (5468 bytes) and listed in config/nonmatching.csv, so the
// build takes the original's bytes. `tools/idiff.py`: 0.685 with registers, 0.926 with `-m` (registers ignored).
// Everything before the pickup switch (line 785) agrees instruction for instruction with registers ignored; what is
// left is register allocation, which is global here (`this` is r11 in the original, r9 in ours), and the reloads
// below. The switch's cases are in the order 3, 1, 2, 4..7 only to keep the original's size, and that order
// contradicts the DWARF: the flags' location lists (`tools/dwcmp.py --loclists`) record which case blocks survived.
// The original's bPickUpRCTiger/bPickUpObjects4..7 are `=0 =1` (case 3 has its own block), bPickUpObjects1 is
// `const=0` (case 4's block tail-merged into case 6's, losing its DBG_VALUE) and case 1 has no block (folded into
// the switch). All 240 orders with case 1 first and case 3 after cases 4 and 6 (e.g. 1, 2, 4, 5, 6, 3, 7) reproduce
// every location list, and all 720 orders with case 1 first give 5464 bytes (4 short) without the reloads below
// (with them, 5476 in any order). So the real order is one of those, and switching to it waits for the reloads.
// The CMaths::Min/Max clamps of m_fWinchHeight take the constant first and DotPr is DotProduct(Diff, WeightSpeed),
// as the inlined calls' parameters in the DWARF say (`dwcmp.py --inlined`; same code either way).
// What the original's code still shows:
// - case 2's ped test and case 7's objects test reload m_pWinchCarriedObject (through &m_pWinchCarriedObject spilled
//   to sp+0x74; the arm64 build reloads it too, so it is the IR). Ours reuses the value line 738 loaded. Mechanism
//   (`-debug-only=jump-threading,gvn`): the first JumpThreading threads the `if (bPickUpCars)` block after the switch
//   (cost 0), which makes bPickUpPeds and the objects flags constants on the vehicle paths, so it then threads the
//   vehicle exits past the ped test and case 7 past the objects flags' `or` block (cost 3). GVN then finds the ped
//   load fully available (case 2 only) and PREs the objects load. If that first `if (bPickUpCars)` block costs 7 or
//   more, nothing after it is threaded until the second JumpThreading, after GVN gave up on both loads: both reloads
//   appear, in every case order (5476 bytes, 0.730). A dead statement after the switch does it (a FAKEMATCH, e.g.
//   `EndOfRopeSpeed = aSpeeds[31] * CTimer::GetTimeStep();`: EarlyCSE keeps the loads it visited while they still had
//   a user; InstCombine deletes them after JumpThreading). With m_RopeLength in it instead it is 5488 bytes, 0.877:
//   `this` in r11, the frame is the original's (0x138) and all code before the switch matches with registers, but
//   the GEP &m_RopeLength (fp+0x308) is then shared with the GapZ code and spilled, which the original doesn't have.
//   Which real code costs 7 there and leaves nothing is open (the line table has no rows between 785 and 826). After
//   the vehicle block is unlikely: its two code-less lines (865-866) mirror 902-903 after the ped block. The
//   unused locals EndOfRopeSpeed, EndOfRopeCoorsLittleHigher and ObjUp (501) fit a dead statement there, but no
//   candidate tried (about 50: aSpeeds/aCoors/member arithmetic into them or GapZ) gives more than 5476 or 0.877.
//   With the aSpeeds statement and the DWARF's case order 1, 2, 4, 5, 6, 3, 7 the dispatch is the original's (tbh
//   targets: case 1 straight into the vehicle code, case 2 the ped test with its reload, case 5 the objects flags
//   test, case 7 its reload; that test reads three flag values, as the original's r4/lr/sp+0x7c): what is left is
//   register allocation and the vehicle pickup block's placement (`idiff -m` 0.937, `this` in r10, frame 0x130).
// - `__builtin_expect(Dist < 2.5f, 1)` on the vehicle loop's test (probe only) gives `idiff -m` 0.964 and frame
//   0x138, but it isn't the original's IR: the arm64 build (`GTASA_CLANG=linux tools/cc.sh --arch arm64`, compared
//   with lib/arm64-v8a by mnemonics) drops from 0.991 to 0.876 with it, and the original's arm64 lays the pickup
//   block out late like ours. With the aSpeeds statement and the DWARF's case order, arm64 is 5564 bytes (original
//   5588), mnemonics 0.991 (0.989, 5548 without the statement); what is left there is flag phi copies: the original
//   keeps bPickUpRCTiger in w22 through the vehicle loop and copies it to w21 at the loop exits, and moves
//   bPickUpObjects1 from w21 to w12 in the vehicle preheader. Letting case 4 or 6 fall into case 1 gives arm64
//   0.995 (5600/5596) but armv7 5436-5484 in every order (2160 shapes); all 720 orders with case 1 first give one
//   object on arm64 too; the objects test's `||` order changes nothing.
// - the loops are written `while(i--)` (826/872: rows at 7, the `while`, and 13, the `i`), so they test nothing else.
// - line 829's columns (`lines.py --cols`, one line with six tabs: 11 pVehicle, 20 &&, 71 ||, 137 pDriver, 146 ||,
//   257 the 539/473 `||`, 341/358/361 the flags) put the bike clause second, `CAR || (BIKE && !pDriver) || ...`,
//   with 75 characters between it and the model tests (MONSTERTRUCK's alternative is 59); that order gives the
//   same object.
// - the original keeps ConstantHoisting's base -2566 in r12 from the switch through the ped loop (saved in r8 around
//   IsPlayer) and the vehicle loop, with the vehicle loop's flags on the stack; ours rematerialises -2566 and keeps
//   flags in r12/lr. The original lays the vehicle pickup block out right after the vehicle loop; ours (and the
//   original's arm64 build) late: ours tail-merges its SetPosition/SetUsesCollision tail with the objects' pickup
//   block, which the original's reload of lr inside it prevents (register allocation again).
// - the DWARF has no location at all for bPickUpObjects1/2 in the original (ours: 1 from case 4's block).
// Settled (same object or further): case 3 falling through into case 1, `default: break;`, no `case 5`, the vehicle
// type tests reordered, `i = 0` instead of break, `bPickUpCars == true`, `m_pWinchCarriedObject == NULL`, the ped
// test's operand order, `bPickUpCars && !m_pWinchCarriedObject` (adds a test), for loops instead of `while (i--)`
// (also against the line table: 825/826 and 871/872 are separate lines), -jump-threading-threshold=0..4,
// -memdep-block-scan-limit=4..40, `!prof` weights, the objects if in a bare block or the ped if's else; after the
// switch (with the DWARF's order), `!m_pWinchCarriedObject && bPickUpCars` (5456) and 16 more dead statements on
// aSpeeds, aCoors, m_pWinchHookObject and pConnectedTo (none past 5476/0.877; arm64 none past 0.991). Code-less
// lines inside the switch (the original's is ~5 lines longer) change nothing: explicit `= false` stores, `default:`
// in any position or with stores, case 5 merged with it, braced cases, case 3's (or 4's, 6's) store order, flags
// copied from bPickUpRCTiger or `= (RopeType == 3)` all give the identical arm64 object. The aSpeeds dead statement
// in case 1's body (any other cases with it, none after the switch) keeps the pickup tails apart on arm64 (5588
// bytes, 8 fdiv, but 0.984 and no reloads; armv7 5484, 0.778/0.924); in every case but 5, arm64 0.994 at 5620.
// Shapes the DWARF fixed: the objects test is `(bPickUpObjects4 && WONG_DISH) || (bPickUpObjects5 && KMB_ROCK) || ...`
// one flag per model (lines 917-920); `pVehicle->WinchType == 0` (834:24); the hook-follows-the-carried-object block
// (725-729) sits inside `if (pWeightPhys)`; line 981 negates (`GetUp() = -Temp`, Temp a copy of GetRight()); case 3
// also sets bPickUpObjects5..7; the static locals RelHookWeightHook/RelHookWeightCar (653-654) in
// `Min(0.5f, RelHookWeightHook + LoadMass * RelHookWeightCar)` with LoadMass = 750 for model 428; the clamp as Max then
// Min (649/650); the vehicle code computes RoofCoors (837); the three pool loops as nested positive ifs; `else { if
// (m_WinchDisabled) ... else { ... } }` (768/770); bCheckController = false before the fMoveDistance assignment (its
// location list); line 545 is the `MAX` macro and 702 `RelHookWeight * SpeedChange` (debug info only).
#include "ropes.h"
#include "Camera.h"
#include "General.h"
#include "Timer.h"
#include "World.h"
#include "ModelIndices.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Objects/Object.h"
#include "../Vehicles/Vehicle.h"
#include "Pad.h"
#include "Pools.h"
#include "../Peds/Ped.h"
#include "../Peds/copped.h"
#include "../Objects/CutsceneObject.h"
#include "../Vehicles/Heli.h"
#include "../Vehicles/Planes.h"
#include "player.h"
#include "../Audio/AudioEngine.h"
#include "../Control/script.h"
#include "../FrontEnd/TouchInterface.h"
#include "../Renderer/Sprite.h"
#include "../../RWMBR/SDK/src/plcore/baimmedi.h"
#include "../../RWMBR/SDK/src/pipe/p2/baim3d.h"

void DefinedState();

CRope CRopes::aRopes[8];
Int32 CRopes::PlayerControlsCrane;

RwImVertexIndex RopeIndices[64] = {
    0,  1,  1,  2,  2,  3,  3,  4,  4,  5,  5,  6,  6,  7,  7,  8,  8,  9,  9,  10, 10, 11,
    11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16, 17, 17, 18, 18, 19, 19, 20, 20, 21, 21, 22,
    22, 23, 23, 24, 24, 25, 25, 26, 26, 27, 27, 28, 28, 29, 29, 30, 30, 31, 31, 32,
};

void CRopes::Init()
{
    for (Int32 C = 0; C < 8; C++)
        aRopes[C].RopeType = 0;
    PlayerControlsCrane = 0;
}

void CRopes::Update()
{
    for (Int32 C = 0; C < 8; C++)
    {
        if (aRopes[C].RopeType)
            aRopes[C].Update();
    }
}

void CRopes::Render()
{
    for (Int32 C = 0; C < 8; C++)
    {
        if (aRopes[C].RopeType)
            aRopes[C].Render();
    }
}

void CRopes::Shutdown()
{
    for (Int32 C = 0; C < 8; C++)
    {
        if (aRopes[C].RopeType)
            aRopes[C].Remove();
    }
}

Int32 CRopes::RegisterRope(u_native ID, UInt32 ArgRopeType, CVector Coors, bool bKeepAliveForAWhile,
                           UInt8 ArgFixedAtNode, bool bArgSitOnGround, CPhysical *pArgConnectedTo, Int32 LifeTime)
{
    Int32 C, Point;

    for (C = 0; C < 8; C++)
    {
        if (aRopes[C].RopeType && aRopes[C].ID == ID)
        {
            aRopes[C].aCoors[0] = Coors;
            aRopes[C].aSpeeds[0] = CVector(0.0f, 0.0f, 0.0f);
            aRopes[C].bUpdatedThisFrame = true;
            aRopes[C].FixedAtNode = ArgFixedAtNode;
            for (Int32 i = 0; i <= aRopes[C].FixedAtNode; i++)
            {
                aRopes[C].aCoors[i] = Coors;
                aRopes[C].aSpeeds[i] = CVector(0.0f, 0.0f, 0.0f);
            }
            aRopes[C].CreateHookObjectForRope();
            return true;
        }
    }

    C = 0;
    while (aRopes[C].RopeType)
    {
        C++;
        if (C >= 8)
            return false;
    }

    aRopes[C].ID = ID;
    aRopes[C].aCoors[0] = Coors;
    aRopes[C].aSpeeds[0] = CVector(0.0f, 0.0f, 0.0f);
    aRopes[C].bUpdatedThisFrame = true;
    aRopes[C].FixedAtNode = ArgFixedAtNode;
    aRopes[C].GroundHeight = 0.0f;
    aRopes[C].bWeightInRope = false;
    aRopes[C].bSitOnGround = bArgSitOnGround;
    aRopes[C].m_pWinchHookObject = NULL;
    aRopes[C].m_pWinchCarriedObject = NULL;
    if (pArgConnectedTo && pArgConnectedTo->GetIsTypeVehicle())
        aRopes[C].m_fWinchHeight = 0.9f;
    else
        aRopes[C].m_fWinchHeight = 0.5f;
    aRopes[C].m_WinchDisabled = 0;
    aRopes[C].pConnectedTo = pArgConnectedTo;
    aRopes[C].RopeType = ArgRopeType;
    if (pArgConnectedTo)
        aRopes[C].pConnectedTo->RegisterReference((CEntity **)&aRopes[C].pConnectedTo);
    if (bKeepAliveForAWhile)
        aRopes[C].TimeToBeKeptAliveTill = CTimer::GetTimeInMilliseconds() + LifeTime;
    else
        aRopes[C].TimeToBeKeptAliveTill = 0;

    switch (aRopes[C].RopeType)
    {
    case 5:
    case 6:
    case 7:
        aRopes[C].m_RopeLength = 68.0f;
        aRopes[C].m_SegmentLength = 68.0f / 31.0f;
        break;
    case 4:
        aRopes[C].m_RopeLength = 50.0f;
        aRopes[C].m_SegmentLength = 50.0f / 31.0f;
        break;
    case 3:
        aRopes[C].m_RopeLength = 10.0f;
        aRopes[C].m_SegmentLength = 10.0f / 31.0f;
        break;
    default:
        aRopes[C].m_RopeLength = 20.0f;
        aRopes[C].m_SegmentLength = 20.0f / 31.0f;
        break;
    }

    if (aRopes[C].RopeType == 4 || aRopes[C].RopeType == 5 || aRopes[C].RopeType == 6 || aRopes[C].RopeType == 7)
    {
        for (Point = 1; Point < 32; Point++)
            aRopes[C].aCoors[Point] = aRopes[C].aCoors[Point - 1] - CVector(0.0f, 0.0f, aRopes[C].m_SegmentLength);
    }
    else
    {
        for (Point = 1; Point < 32; Point++)
        {
            if (Point & 1)
                aRopes[C].aCoors[Point] = aRopes[C].aCoors[Point - 1] + CVector(aRopes[C].m_SegmentLength, 0.0f, 0.0f);
            else
                aRopes[C].aCoors[Point] = aRopes[C].aCoors[Point - 1] - CVector(aRopes[C].m_SegmentLength, 0.0f, 0.0f);
            aRopes[C].aSpeeds[Point] = CVector(0.0f, 0.0f, 0.0f);
        }
    }

    aRopes[C].CreateHookObjectForRope();
    return true;
}

void CRope::CreateHookObjectForRope()
{
    Int32 MI;

    if (m_pWinchHookObject)
        return;

    switch (RopeType)
    {
    case 1:
        MI = MI_CRANE_MAGNET;
        break;
    case 2:
        MI = MI_CRANE_HARNESS;
        break;
    case 3:
        MI = MI_MINI_MAGNET;
        break;
    case 4:
        MI = MI_CRANE_MAGNET;
        break;
    case 5:
        MI = MI_WRECKING_BALL;
        break;
    case 6:
        MI = MI_CRANE_MAGNET;
        break;
    case 7:
        MI = MI_CRANE_MAGNET;
        break;
    default:
        return;
    }

    m_pWinchHookObject = new CObject(MI, true);
    m_pWinchHookObject->RegisterReference((CEntity **)&m_pWinchHookObject);
    m_pWinchHookObject->SetPosition(aCoors[31]);
    m_pWinchHookObject->ObjectCreatedBy = 5;
    m_pWinchHookObject->SetIsStatic(false);
    m_pWinchHookObject->SetNeverGoStatic(true);
    CWorld::Add(m_pWinchHookObject);
    m_pWinchCarriedObject = NULL;
    m_WinchDisabled = 0;
}

bool CRope::UpdateWeightInRope(CVector WeightCoors, float RelativeWeight, CVector *pNewWeightCoors)
{
    Int32 i;
    CVector RopeBase = aCoors[FixedAtNode];
    float RopeLength = (31 - FixedAtNode) * m_SegmentLength;
    CVector Diff = WeightCoors - RopeBase;
    float Dist = Diff.Magnitude();

    aCoors[31] = WeightCoors;

    if (Dist < RopeLength)
    {
        for (Int32 NumFudgeLoops = 0; NumFudgeLoops < 6; NumFudgeLoops++)
        {
            for (Int32 Point = 31; Point > FixedAtNode + 1; Point--)
            {
                CVector OldCoors = aCoors[Point - 1];
                float DistBetweenLinks = (aCoors[Point] - aCoors[Point - 1]).Magnitude();
                if (DistBetweenLinks > m_SegmentLength)
                {
                    aCoors[Point - 1] =
                        aCoors[Point] + (aCoors[Point - 1] - aCoors[Point]) * (m_SegmentLength / DistBetweenLinks);
                    aSpeeds[Point - 1] = (aCoors[Point - 1] - OldCoors) / CTimer::GetTimeStep();
                }
                else
                    Point = 0;
            }
            for (Int32 Point = FixedAtNode + 1; Point < 31; Point++)
            {
                CVector OldCoors = aCoors[Point];
                float DistBetweenLinks = (aCoors[Point] - aCoors[Point - 1]).Magnitude();
                if (DistBetweenLinks > m_SegmentLength)
                    aCoors[Point] =
                        aCoors[Point - 1] + (aCoors[Point] - aCoors[Point - 1]) * (m_SegmentLength / DistBetweenLinks);
            }
        }
        for (Int32 Point = 31; Point > FixedAtNode + 1; Point--)
        {
            CVector OldCoors = aCoors[Point - 1];
            float DistBetweenLinks = (aCoors[Point] - aCoors[Point - 1]).Magnitude();
            if (DistBetweenLinks > m_SegmentLength)
                aCoors[Point - 1] =
                    aCoors[Point] + (aCoors[Point - 1] - aCoors[Point]) * (m_SegmentLength / DistBetweenLinks);
            else
                break;
        }
        return false;
    }

    *pNewWeightCoors = RopeBase + Diff * (RopeLength / Dist);
    for (i = FixedAtNode + 1; i < 32; i++)
    {
        Diff.Normalise();
        Diff *= m_SegmentLength;
        aCoors[i] = RopeBase + Diff * (float)(i - FixedAtNode);
    }
    return true;
}

void CRopes::SetSpeedOfTopNode(UInt32 ID, CVector Speed)
{
    Int32 C;

    for (C = 0; C < 8; C++)
    {
        if (aRopes[C].RopeType && aRopes[C].ID == ID)
        {
            aRopes[C].aSpeeds[0] = Speed;
            return;
        }
    }
}

bool CRopes::FindCoorsAlongRope(UInt32 ID, float DistAlongRope, CVector *pResult, CVector *pResultSpeed)
{
    Int32 C, Node1, Node2;
    float Node1Float, Inter;

    for (C = 0; C < 8; C++)
    {
        if (aRopes[C].RopeType && aRopes[C].ID == ID)
        {
            DistAlongRope = CMaths::Max(DistAlongRope, 0.0f);
            DistAlongRope = CMaths::Min(DistAlongRope, 0.999f);

            Node1Float = DistAlongRope * 31.0f;
            Node1 = Node1Float;
            Node2 = Node1 + 1;
            Inter = Node1Float - Node1;

            *pResult = aRopes[C].aCoors[Node1] * (1.0f - Inter) + aRopes[C].aCoors[Node2] * Inter;
            if (pResultSpeed)
                *pResultSpeed = aRopes[C].aSpeeds[Node2];
            return true;
        }
    }
    return false;
}

bool CRopes::IsCarriedByRope(CPhysical *pPhysical)
{
    if (!pPhysical)
        return false;

    for (int C = 0; C < 8; C++)
    {
        if (aRopes[C].RopeType && aRopes[C].m_pWinchCarriedObject == pPhysical)
            return true;
    }
    return false;
}

float CRopes::FindPickUpHeight(CEntity *pCarried)
{
    return CModelInfo::GetColModel(pCarried->GetModelIndex()).GetBoundBoxMax().z;
}

bool CRope::DoControlsApply()
{
    return (RopeType == 4 && CRopes::PlayerControlsCrane == 1) || (RopeType == 5 && CRopes::PlayerControlsCrane == 2) ||
           (RopeType == 7 && CRopes::PlayerControlsCrane == 3) || (RopeType == 6 && CRopes::PlayerControlsCrane == 4) ||
           RopeType == 1 || RopeType == 2 || RopeType == 3;
}

void CRope::Update()
{
    Int32 Point;
    CVector OldCoors;
    float DampingFactor = CMaths::Pow(0.8f, CTimer::GetTimeStep());
    CPhysical *pWeightPhys;
    float fMoveDistance, RelHookWeight, GapZ;
    CVector NewWeightCoors, CarriedObjectCoors, RoofCoors;
    CVector EndOfRopeCoors, EndOfRopeSpeed, EndOfRopeCoorsLittleHigher, ObjUp;
    Int32 i;

    float DistToCam = (TheCamera.GetPosition() - aCoors[0]).Magnitude2D();
    if (DistToCam < 200.0f)
    {
        if (!bUpdatedThisFrame && CTimer::GetTimeInMilliseconds() > TimeToBeKeptAliveTill)
        {
            aSpeeds[0].z += CTimer::GetTimeStep() * -0.0015f;
            aCoors[0] += aSpeeds[0] * CTimer::GetTimeStep();
        }
        if (bSitOnGround && (CTimer::m_FrameCounter & 7) == 2)
            GroundHeight = CWorld::FindGroundZFor3DCoord(aCoors[0].x, aCoors[0].y, aCoors[0].z, NULL, NULL);
        if (bSitOnGround && m_pWinchCarriedObject &&
            (m_pWinchCarriedObject->GetIsTypeVehicle() ||
             m_pWinchCarriedObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE1 ||
             m_pWinchCarriedObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE2 ||
             m_pWinchCarriedObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE3 ||
             m_pWinchCarriedObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE5))
            GroundHeight = m_pWinchHookObject->GetPosition().z - 0.5f;

        for (Point = FixedAtNode + 1; Point < 32; Point++)
        {
            OldCoors = aCoors[Point];
            aSpeeds[Point].x += ((CGeneral::GetRandomNumber() & 15) - 8) * 0.001f;
            aSpeeds[Point].y += ((CGeneral::GetRandomNumber() & 15) - 8) * 0.001f;
            aSpeeds[Point] = aSpeeds[Point - 1] * (1.0f - DampingFactor) + aSpeeds[Point] * DampingFactor;
            aCoors[Point].z += CTimer::GetTimeStep() * -0.15f;
            if (bSitOnGround)
                aCoors[Point].z = MAX(aCoors[Point].z, GroundHeight + 0.3f);
            aCoors[Point] = aCoors[Point - 1] + (aCoors[Point] - aCoors[Point - 1]) *
                                                    (m_SegmentLength / (aCoors[Point] - aCoors[Point - 1]).Magnitude());
            aSpeeds[Point] = (aCoors[Point] - OldCoors) / CTimer::GetTimeStep();
        }

        if (RopeType == 1 || RopeType == 2 || RopeType == 3 || RopeType == 4 || RopeType == 5 || RopeType == 6 ||
            RopeType == 7)
        {
            if (DoControlsApply())
            {
                if (RopeType == 1 || RopeType == 2 || RopeType == 3)
                {
                    int16 PadPosition = CPad::GetPad(0)->GetCarGunUpDown(false, NULL, 2500.0f, false);
                    if (FindPlayerVehicle(-1, false) &&
                        FindPlayerVehicle(-1, false)->GetVehicleType() == VEHICLE_TYPE_HELI)
                    {
                        if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_HELICOPTER_MAGNET_UP, NULL, 1))
                            PadPosition = -128;
                        if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_HELICOPTER_MAGNET_DOWN, NULL, 1))
                            PadPosition = 128;
                    }
                    if ((PadPosition < 0 && CTheScripts::bEnableCraneRaise) ||
                        (PadPosition > 0 && CTheScripts::bEnableCraneLower))
                        m_fWinchHeight += CTimer::GetTimeStep() * PadPosition * -0.00001f;
                    m_fWinchHeight = CMaths::Min(0.84f, m_fWinchHeight);
                }
                else
                {
                    bool bCheckController = true;
                    if (CTheScripts::bEnableCraneRaise)
                    {
                        if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_CRANE_UP, NULL, 1) == true)
                        {
                            bCheckController = false;
                            fMoveDistance = CTimer::GetTimeStep() * 0.00255f;
                        }
                        if (bCheckController)
                            fMoveDistance = CTimer::GetTimeStep() * CPad::GetPad(0)->GetButtonSquare() * 0.00001f;
                        if ((RopeType == 4 || RopeType == 5 || RopeType == 7 || RopeType == 6) && fMoveDistance > 0.0f)
                        {
                            if (m_fWinchHeight + fMoveDistance < 0.9f)
                                AudioEngine.ReportMissionAudioEvent(104, pConnectedTo, 0.0f, 1.0f);
                        }
                        m_fWinchHeight += fMoveDistance;
                    }
                    if (CTheScripts::bEnableCraneLower)
                    {
                        bCheckController = true;
                        if (CTouchInterface::IsTouched(CTouchInterface::WIDGET_CRANE_DOWN, NULL, 1) == true)
                        {
                            bCheckController = false;
                            fMoveDistance = CTimer::GetTimeStep() * 0.00255f;
                        }
                        if (bCheckController)
                            fMoveDistance = CTimer::GetTimeStep() * CPad::GetPad(0)->GetButtonCross() * 0.00001f;
                        if ((RopeType == 4 || RopeType == 5 || RopeType == 7 || RopeType == 6) && fMoveDistance > 0.0f)
                        {
                            if (m_fWinchHeight - fMoveDistance > 0.01f)
                                AudioEngine.ReportMissionAudioEvent(104, pConnectedTo, 0.0f, 1.0f);
                        }
                        m_fWinchHeight -= fMoveDistance;
                    }
                }
            }
            m_fWinchHeight = CMaths::Max(0.01f, m_fWinchHeight);
            m_fWinchHeight = CMaths::Min(0.9f, m_fWinchHeight);

            static float RelHookWeightHook = 0.06f;
            static float RelHookWeightCar = 0.13f / 1200.0f;
            if (m_pWinchCarriedObject)
            {
                pWeightPhys = m_pWinchCarriedObject;
                float LoadMass = pWeightPhys->GetMass();
                if (pWeightPhys->GetModelIndex() == 428)
                    LoadMass = 750.0f;
                RelHookWeight = CMaths::Min(0.5f, RelHookWeightHook + LoadMass * RelHookWeightCar);
                m_pWinchCarriedObject->m_nNoOfStaticFrames = 0;
            }
            else
            {
                pWeightPhys = m_pWinchHookObject;
                m_pWinchHookObject->SetUsesCollision(true);
                RelHookWeight = RelHookWeightHook;
            }

            if (pWeightPhys)
            {
                if (UpdateWeightInRope(pWeightPhys->GetPosition(), RelHookWeight, &NewWeightCoors) == true)
                {
                    pWeightPhys->SetPosition(NewWeightCoors);
                    CVector WeightSpeed = pWeightPhys->GetMoveSpeed();
                    CVector OffsetOfRope = aCoors[0] - pConnectedTo->GetPosition();
                    CVector RopeBaseSpeed = pConnectedTo->GetSpeed(OffsetOfRope);
                    if (RopeType == 4 || RopeType == 5 || RopeType == 6 || RopeType == 7)
                        RopeBaseSpeed = CVector(0.0f, 0.0f, 0.0f);
                    WeightSpeed -= RopeBaseSpeed;
                    CVector Diff = pWeightPhys->GetPosition() - aCoors[0];
                    Diff.Normalise();
                    float DotPr = DotProduct(Diff, WeightSpeed);
                    if (DotPr > 0.0f)
                        WeightSpeed -= DotPr * Diff;
                    WeightSpeed += RopeBaseSpeed;
                    CVector SpeedChange = WeightSpeed - pWeightPhys->GetMoveSpeed();
                    pWeightPhys->SetMoveSpeed(pWeightPhys->GetMoveSpeed() + SpeedChange * (1.0f - RelHookWeight));
                    pConnectedTo->SetMoveSpeed(pConnectedTo->GetMoveSpeed() - RelHookWeight * SpeedChange);
                    if (m_pWinchCarriedObject)
                    {
                        CMatrix OriginalMatrix(pWeightPhys->GetMatrix());
                        pWeightPhys->GetMatrix().ForceUpVector(-Diff);
                        CMatrix NewMatrix(pWeightPhys->GetMatrix());
                        pWeightPhys->GetMatrix().GetRight().x =
                            NewMatrix.GetRight().x * 0.1f + OriginalMatrix.GetRight().x * 0.9f;
                        pWeightPhys->GetMatrix().GetRight().y =
                            NewMatrix.GetRight().y * 0.1f + OriginalMatrix.GetRight().y * 0.9f;
                        pWeightPhys->GetMatrix().GetRight().z =
                            NewMatrix.GetRight().z * 0.1f + OriginalMatrix.GetRight().z * 0.9f;
                        pWeightPhys->GetMatrix().GetForward().x =
                            NewMatrix.GetForward().x * 0.1f + OriginalMatrix.GetForward().x * 0.9f;
                        pWeightPhys->GetMatrix().GetForward().y =
                            NewMatrix.GetForward().y * 0.1f + OriginalMatrix.GetForward().y * 0.9f;
                        pWeightPhys->GetMatrix().GetForward().z =
                            NewMatrix.GetForward().z * 0.1f + OriginalMatrix.GetForward().z * 0.9f;
                        pWeightPhys->GetMatrix().GetUp().x =
                            NewMatrix.GetUp().x * 0.1f + OriginalMatrix.GetUp().x * 0.9f;
                        pWeightPhys->GetMatrix().GetUp().y =
                            NewMatrix.GetUp().y * 0.1f + OriginalMatrix.GetUp().y * 0.9f;
                        pWeightPhys->GetMatrix().GetUp().z =
                            NewMatrix.GetUp().z * 0.1f + OriginalMatrix.GetUp().z * 0.9f;
                    }
                    else
                        pWeightPhys->GetMatrix().ForceUpVector(-Diff);
                }
                if (m_pWinchCarriedObject)
                {
                    m_pWinchHookObject->GetMatrix() = m_pWinchCarriedObject->GetMatrix();
                    m_pWinchHookObject->SetMoveSpeed(m_pWinchCarriedObject->GetMoveSpeed());
                    m_pWinchHookObject->SetPosition(
                        m_pWinchCarriedObject->GetMatrix() *
                        CVector(0.0f, 0.0f, CRopes::FindPickUpHeight(m_pWinchCarriedObject)));
                }
            }

            EndOfRopeCoors = aCoors[31];

            if (m_pWinchCarriedObject)
            {
                if (DoControlsApply() && CTheScripts::bEnableCraneRelease && CPad::GetPad(0)->CraneReleaseJustDown())
                    ReleasePickedUpObject();
                if (m_pWinchCarriedObject && m_pWinchCarriedObject->m_nPhysicalFlags.bRenderScorched)
                    ReleasePickedUpObject();
                if (m_pWinchCarriedObject && m_pWinchCarriedObject->GetIsTypeVehicle())
                {
                    CVehicle *pCarriedVehicle = (CVehicle *)m_pWinchCarriedObject;
                    if (pCarriedVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE && pCarriedVehicle->pDriver)
                        ReleasePickedUpObject();
                }
            }
            else
            {
                if (m_WinchDisabled)
                    m_WinchDisabled--;
                else
                {
                    bool bPickUpCars = false;
                    bool bPickUpRCTiger = false;
                    bool bPickUpPeds = false;
                    bool bPickUpObjects1 = false;
                    bool bPickUpObjects2 = false;
                    bool bPickUpObjects3 = false;
                    bool bPickUpObjects4 = false;
                    bool bPickUpObjects5 = false;
                    bool bPickUpObjects6 = false;
                    bool bPickUpObjects7 = false;

                    switch (RopeType)
                    {
                    case 3:
                        bPickUpCars = true;
                        bPickUpRCTiger = true;
                        bPickUpObjects4 = true;
                        bPickUpObjects5 = true;
                        bPickUpObjects6 = true;
                        bPickUpObjects7 = true;
                        break;
                    case 1:
                        bPickUpCars = true;
                        break;
                    case 2:
                        bPickUpPeds = true;
                        break;
                    case 4:
                        bPickUpCars = true;
                        bPickUpObjects1 = true;
                        break;
                    case 5:
                        break;
                    case 6:
                        bPickUpCars = true;
                        bPickUpObjects3 = true;
                        break;
                    case 7:
                        bPickUpObjects2 = true;
                        break;
                    }

                    if (bPickUpCars)
                    {
                        CVehiclePool &VehPool = CPools::GetVehiclePool();
                        CVehicle *pVehicle;
                        i = VehPool.GetSize();
                        while (i--)
                        {
                            pVehicle = VehPool.GetSlot(i);
                            if (pVehicle &&
                                (pVehicle->GetVehicleType() == VEHICLE_TYPE_CAR ||
                                 pVehicle->GetVehicleType() == VEHICLE_TYPE_MONSTERTRUCK ||
                                 (pVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE && !pVehicle->pDriver) ||
                                 pVehicle->GetModelIndex() == 539 || pVehicle->GetModelIndex() == 473) &&
                                !pVehicle->m_nPhysicalFlags.bRenderScorched &&
                                pVehicle->m_nVehicleFlags.bWinchCanPickMeUp)
                            {
                                if (!bPickUpRCTiger || pVehicle->GetModelIndex() == 564)
                                {
                                    if (pVehicle->WinchType == 0)
                                    {
                                        RoofCoors = pVehicle->GetMatrix() *
                                                    CVector(0.0f, 0.0f, CRopes::FindPickUpHeight(pVehicle));
                                        float Dist = (RoofCoors - EndOfRopeCoors).Magnitude();
                                        if (Dist < 2.5f)
                                        {
                                            m_pWinchCarriedObject = pVehicle;
                                            m_pWinchCarriedObject->RegisterReference(
                                                (CEntity **)&m_pWinchCarriedObject);
                                            m_pWinchCarriedObject->m_nPhysicalFlags.bCarriedByRope = true;
                                            if (pVehicle->GetStatus() == STATUS_SIMPLE)
                                                pVehicle->SetStatus(STATUS_PHYSICS);
                                            m_pWinchHookObject->SetPosition(
                                                m_pWinchCarriedObject->GetMatrix() *
                                                CVector(0.0f, 0.0f, CRopes::FindPickUpHeight(pVehicle)));
                                            m_pWinchHookObject->SetUsesCollision(false);
                                            GapZ = EndOfRopeCoors.z - RoofCoors.z;
                                            if (GapZ > 0.0f)
                                            {
                                                m_fWinchHeight -= GapZ / m_RopeLength;
                                                m_fWinchHeight -= m_SegmentLength / m_RopeLength;
                                                m_fWinchHeight = CMaths::Max(m_fWinchHeight, 0.01f);
                                            }
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }

                    if (bPickUpPeds && !m_pWinchCarriedObject)
                    {
                        CPedPool &PedPool = CPools::GetPedPool();
                        CPed *pPed;
                        i = PedPool.GetSize();
                        while (i--)
                        {
                            pPed = PedPool.GetSlot(i);
                            if (pPed && pPed->GetPedState() != PED_DEAD && !pPed->IsPlayer() &&
                                !pPed->m_nPedFlags.bInVehicle)
                            {
                                CVector PickUpCoors = pPed->GetPosition();
                                float Dist = (PickUpCoors - EndOfRopeCoors).Magnitude();
                                if (Dist < 2.5f)
                                {
                                    m_pWinchCarriedObject = pPed;
                                    m_pWinchCarriedObject->RegisterReference((CEntity **)&m_pWinchCarriedObject);
                                    m_pWinchCarriedObject->m_nPhysicalFlags.bCarriedByRope = true;
                                    m_pWinchHookObject->SetPosition(
                                        m_pWinchCarriedObject->GetMatrix() *
                                        CVector(0.0f, 0.0f, CRopes::FindPickUpHeight(pPed)));
                                    m_pWinchHookObject->SetUsesCollision(false);
                                    // the original's GapZ reads CarriedObjectCoors, which nothing sets on this path
                                    GapZ = EndOfRopeCoors.z - CarriedObjectCoors.z;
                                    if (GapZ > 0.0f)
                                    {
                                        m_fWinchHeight -= GapZ / m_RopeLength;
                                        m_fWinchHeight -= m_SegmentLength / m_RopeLength;
                                        m_fWinchHeight = CMaths::Max(m_fWinchHeight, 0.01f);
                                    }
                                    break;
                                }
                            }
                        }
                    }

                    if ((bPickUpObjects1 || bPickUpObjects2 || bPickUpObjects3 || bPickUpObjects4 || bPickUpObjects5 ||
                         bPickUpObjects6 || bPickUpObjects7) &&
                        !m_pWinchCarriedObject)
                    {
                        CObjectPool &ObjectPool = CPools::GetObjectPool();
                        CObject *pObject;
                        i = ObjectPool.GetSize();
                        while (i--)
                        {
                            pObject = ObjectPool.GetSlot(i);
                            if (pObject && pObject->m_nObjectFlags.bWinchCanPickMeUp)
                            {
                                if ((bPickUpObjects1 && (pObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE1 ||
                                                         pObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE2 ||
                                                         pObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE3 ||
                                                         pObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE4 ||
                                                         pObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE5)) ||
                                    (bPickUpObjects2 && pObject->GetModelIndex() == MI_OBJECTFORBUILDINGSITECRANE1) ||
                                    (bPickUpObjects3 &&
                                     (pObject->GetModelIndex() == MI_QUARY_ROCK1 ||
                                      pObject->GetModelIndex() == MI_QUARY_ROCK2 ||
                                      pObject->GetModelIndex() == MI_QUARY_ROCK3 ||
                                      pObject->GetModelIndex() == MI_DEAD_TIED_COP) &&
                                     !pObject->m_pAttachToEntity) ||
                                    (bPickUpObjects4 && (pObject->GetModelIndex() == MI_WONG_DISH)) ||
                                    (bPickUpObjects5 && (pObject->GetModelIndex() == MI_KMB_ROCK)) ||
                                    (bPickUpObjects6 && (pObject->GetModelIndex() == MI_KMB_PLANK)) ||
                                    (bPickUpObjects7 && (pObject->GetModelIndex() == MI_KMB_BOMB)))
                                {
                                    RoofCoors =
                                        pObject->GetMatrix() * CVector(0.0f, 0.0f, CRopes::FindPickUpHeight(pObject));
                                    Int32 Orientation = 0;
                                    if (pObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE1 ||
                                        pObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE2 ||
                                        pObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE3 ||
                                        pObject->GetModelIndex() == MI_OBJECTFORMAGNOCRANE5)
                                    {
                                        CVector RoofCoors2 = pObject->GetMatrix() *
                                                             CVector(0.0f, 0.0f, -CRopes::FindPickUpHeight(pObject));
                                        if (RoofCoors2.z > RoofCoors.z)
                                        {
                                            RoofCoors = RoofCoors2;
                                            Orientation = 2;
                                        }
                                        RoofCoors2 = pObject->GetMatrix() *
                                                     CVector(CRopes::FindPickUpHeight(pObject), 0.0f, 0.0f);
                                        if (RoofCoors2.z > RoofCoors.z)
                                        {
                                            RoofCoors = RoofCoors2;
                                            Orientation = 3;
                                        }
                                        RoofCoors2 = pObject->GetMatrix() *
                                                     CVector(-CRopes::FindPickUpHeight(pObject), 0.0f, 0.0f);
                                        if (RoofCoors2.z > RoofCoors.z)
                                        {
                                            RoofCoors = RoofCoors2;
                                            Orientation = 1;
                                        }
                                    }
                                    float Dist = (RoofCoors - EndOfRopeCoors).Magnitude();
                                    if (Dist < 2.5f)
                                    {
                                        m_pWinchCarriedObject = pObject;
                                        m_pWinchCarriedObject->RegisterReference((CEntity **)&m_pWinchCarriedObject);
                                        m_pWinchCarriedObject->m_nPhysicalFlags.bCarriedByRope = true;
                                        m_pWinchHookObject->SetPosition(
                                            m_pWinchCarriedObject->GetMatrix() *
                                            CVector(0.0f, 0.0f, CRopes::FindPickUpHeight(pObject)));
                                        m_pWinchHookObject->SetUsesCollision(false);
                                        if (m_pWinchCarriedObject->GetIsStatic())
                                        {
                                            m_pWinchCarriedObject->SetIsStatic(false);
                                            m_pWinchCarriedObject->AddToMovingList();
                                        }
                                        m_pWinchCarriedObject->SetNeverGoStatic(true);
                                        GapZ = EndOfRopeCoors.z - RoofCoors.z;
                                        if (GapZ > 0.0f)
                                        {
                                            m_fWinchHeight -= GapZ / m_RopeLength;
                                            m_fWinchHeight -= m_SegmentLength / m_RopeLength;
                                            m_fWinchHeight = CMaths::Max(m_fWinchHeight, 0.01f);
                                        }
                                        while (Orientation > 0)
                                        {
                                            Orientation--;
                                            CVector Temp = m_pWinchCarriedObject->GetMatrix().GetRight();
                                            m_pWinchCarriedObject->GetMatrix().GetRight() =
                                                m_pWinchCarriedObject->GetMatrix().GetUp();
                                            m_pWinchCarriedObject->GetMatrix().GetUp() = -Temp;
                                        }
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if (!bUpdatedThisFrame && aCoors[0].z < -50.0f)
            Remove();
        bUpdatedThisFrame = false;
    }
}

void CRope::Remove()
{
    RopeType = 0;
    if (m_pWinchCarriedObject)
        ReleasePickedUpObject();
    if (m_pWinchHookObject)
    {
        CWorld::Remove(m_pWinchHookObject);
        delete m_pWinchHookObject;
        m_pWinchHookObject = NULL;
    }
}

void CRope::Render()
{
    Int32 C;

    if (TheCamera.IsSphereVisible(aCoors[16], 20.0f))
    {
        float Dist = (TheCamera.GetPosition() - aCoors[0]).Magnitude2D();
        if (Dist < 120.0f)
        {
            UInt32 Alpha = 128;
            DefinedState();
            for (C = 0; C < 32; C++)
            {
                RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[C], 0, 0, 0, Alpha);
                RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[C], aCoors[C].x, aCoors[C].y, aCoors[C].z);
            }
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
            RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
            RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)NULL);
            if (RwIm3DTransform(TempVertexBuffer.m_3d, 32, NULL, 0))
            {
                RwIm3DRenderIndexedPrimitive(rwPRIMTYPELINELIST, RopeIndices, 62);
                RwIm3DEnd();
            }
            if (RopeType == 6)
            {
                RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[0], 0, 0, 0, Alpha);
                RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[0], aCoors[0].x, aCoors[0].y, aCoors[0].z);
                RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[1], 0, 0, 0, Alpha);
                RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[1], 709.32f, 916.2f, 53.0f);
                if (RwIm3DTransform(TempVertexBuffer.m_3d, 2, NULL, 0))
                {
                    RwIm3DRenderIndexedPrimitive(rwPRIMTYPELINELIST, RopeIndices, 2);
                    RwIm3DEnd();
                }
            }
        }
    }
}

Int32 CRopes::FindRope(u_native ID)
{
    for (Int32 C = 0; C < 8; C++)
    {
        if (aRopes[C].RopeType && aRopes[C].ID == ID)
            return C;
    }
    return -1;
}

void CRope::ReleasePickedUpObject()
{
    if (m_pWinchCarriedObject)
    {
        m_pWinchCarriedObject->SetNeverGoStatic(false);
        m_pWinchCarriedObject->m_nPhysicalFlags.bCarriedByRope = false;
        m_pWinchCarriedObject = NULL;
    }
    m_pWinchHookObject->SetUsesCollision(true);
    m_WinchDisabled = 60;
}

void CRope::PickUpObject(CEntity *pToBePickedUp)
{
    if (m_pWinchCarriedObject == pToBePickedUp)
        return;

    if (m_pWinchCarriedObject)
        ReleasePickedUpObject();

    m_pWinchCarriedObject = (CPhysical *)pToBePickedUp;
    m_pWinchCarriedObject->RegisterReference((CEntity **)&m_pWinchCarriedObject);
    m_pWinchHookObject->SetPosition(m_pWinchCarriedObject->GetMatrix() *
                                    CVector(0.0f, 0.0f, CRopes::FindPickUpHeight(pToBePickedUp)));
    m_pWinchHookObject->SetUsesCollision(false);
    m_pWinchCarriedObject->SetNeverGoStatic(true);

    switch (pToBePickedUp->GetType())
    {
    case ENTITY_TYPE_VEHICLE:
    {
        CVehicle *pVeh = (CVehicle *)pToBePickedUp;
        if (pVeh->GetStatus() == STATUS_SIMPLE)
            pVeh->SetStatus(STATUS_PHYSICS);
        break;
    }
    case ENTITY_TYPE_OBJECT:
        if (m_pWinchCarriedObject->GetIsStatic())
        {
            m_pWinchCarriedObject->SetIsStatic(false);
            m_pWinchCarriedObject->AddToMovingList();
            m_pWinchCarriedObject->m_nNoOfStaticFrames = 0;
        }
        break;
    }
}

int CRopes::CreateRopeForSwatPed(const CVector &Coors)
{
    static UInt32 RopeNum = 0;
    int iRopeID = RopeNum + 100;

    if (RegisterRope(iRopeID, 8, Coors, true, 0, false, NULL, 4000) < 0)
        return -1;
    RopeNum = (UInt8)(RopeNum + 1);
    return iRopeID;
}
