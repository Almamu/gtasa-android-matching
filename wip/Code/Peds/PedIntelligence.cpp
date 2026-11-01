// WIP (chunk #159): every function of the unit is drafted (with the inline event classes' members), in the
// original's function order. Left: the data order (statics are defined up front, not where the original did) and:
// - CPedStuckChecker::TestPedStuck: the fZ1/fZ2 selects and the nPlaceOnGround chain's placement (see its comment);
//   fZ2, fZ1 are declared in the DWARF's order. The selects test the GetIsLineOfSightClear result with cmp r0, #1 in
//   the original (a value LLVM didn't know to be 0/1), ours with cmp r0, #0. The DWARF also has SetOrientation (in
//   Core/Placeable.h) as CVector vec = GetTranslate(); SetRotate(); m_pMat->Translate(vec) (CMatrix::Translate
//   inlined, a local vec), ours uses +=; untested, the header is shared by 25 inlined copies.
// - CPedAcquaintanceScanner::FindClosestAcquaintance: the acquaintance-type loop and the first loop's exit test.
// - CCollisionEventScanner::ScanForCollisionEvents: the player's fHitSpeed if/else chain only (idiff 0.965): the first
//   SimplifyCFG after inlining sinks the three DotProducts' z term (load, fmul, fadd; two phis). Swapping one
//   DotProduct's arguments (A or C) blocks the sinking (2888 bytes, the original's size) but puts the fmul operands
//   the other way round (0.95); the DWARF's nForceStep (uint16, const 0, line 3338) is now unused here.
// - CEventScanner::ScanForEventsNow: the tail call's encoding only (layout); it passes undef arguments once
//   ScanForVehiclePotentialCollisionEvents (which ignores them) is defined in the unit.
// - CNearbyFireScanner::ScanForNearbyFires (same size): the original tests (pNearestFire && IsGoToTask) after the
//   float tests; ours before. Statement shapes tried: separate if/&& orders, a bool local; all canonicalise alike.
// - CInterestingEvents::Add (same size): `ands r0, #1` vs `lsls` on the m_bIsActive test, and the replace test is
//   computed as !(prio < existing && !expired) in the original (ands/beq) vs (prio >= existing || expired) in ours.
// - CVehicleScanner::ScanForVehiclesInRange: a return block's position only (CEntityScanner::ScanForEntitiesInRange
//   matches with x declared before its loop, `int x; for (x = ...)`, as the DWARF's line for x says).
// - FindRespectedFriendInInformRange (196 bytes against 188, idiff 0.977): written from the line table's columns
//   (nested if(pNextPed) / if(nRespected & ...), i++ on its own line, if(f2 < (d * d)) { ...; break; } with the break
//   at 4159:6); left: ours tests !bFoundFriendInRange at the loop top, the original doesn't, although its orr keeps
//   the flag loop-carried. The columns of line 4145 fit while(i<N && i<m_iMaxNumFriendsToInform) (8-17), but without
//   !bFoundFriendInRange the code shrinks to 176; i = N instead of the break gets 188 bytes at 0.88.
//   Why the flag survives in ours: clang's cleanup slot for the break out of vDiff's scope keeps the flag a phi, and
//   `!flag && i < N` becomes one `and i1` in the header (Early CSE dump), which JumpThreading can't thread; the original
//   isn't rotated either (the header's i<=15 test runs at entry). Also tried: the flag in the middle (166 bytes) or
//   last (166/206), `return true` in the loop (166), flag set without break / with continue (186-206), i = N with
//   each flag position (166-188). The DWARF's `= const 0` for the flag is no evidence: ours has it too.
//   IsScanPermitted matches except its tail call to this function (offset).
// - FlushImmediately: the non-object hold-task path shares the objCreatedBy = -1 block in the original.
// - ProcessAfterPreRender: stack slot of newOffsetPos and the RwV3d copy into fxMat.pos.
// - ProcessStaticCounter: the frame counter's wrap check jumps straight to the shared store in the original.
// - CAttractorScanner::AddEffect: the weather test (the original tests the rain twice); ScanForAttractorsInPtrList:
//   `ands` (original) vs `tst` (ours) on the GetIsStatic test only (other users of the inline have tst); the logic now
//   follows the original (only objects are tested for bHasExploded/GetIsStatic, both at line 751).
// - CPedAcquaintanceScanner::ScanAcquaintanceTypes: branch layout.
// - ScanForNearbyFires: nesting the float/pNearestFire tests in an inner if (the 2.0f constant is on line 2415, ten
//   lines after the if at 2405) gives the same code as the && chain.
// - ProcessStaticCounter: writing the `> tolerance` test as `else if` after the wrap check keeps the wrap's store
//   apart (no select) but stores the incremented value before the branch (ratio unchanged); defining the tolerances
//   after the function (a load instead of a frontend constant) changes nothing: the select forms after InstCombine.
// - The four-argument LoadDecisionMaker: our CDecisionMaker constructor is inlined, the original calls it.
// - CDecisionMakerTypes::AddEventResponse: the tail call's encoding only (layout).
// - CDecisionMakerTypes' constructor is a weak copy (the kept one is script.o's) and differs; it isn't this unit's.
#include "PedIntelligence.h"
#include "Ped.h"
#include "PedAttractor.h"
#include "copped.h"
#include "PedGroup.h"
#include "PedTaskRecord.h"
#include "PedType.h"
#include <float.h>
#include <stdio.h>
#include <strings.h>
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/AnimBlendHierarchy.h"
#include "../Animation/AnimManager.h"
#include "../Animation/RpAnimBlend.h"
#include "../Core/General.h"
#include "../Core/LoadMonitor.h"
#include "../Core/Camera.h"
#include "../Control/cheat.h"
#include "../Control/gamelogic.h"
#include "../Core/Timer.h"
#include "../Renderer/2DEffect.h"
#include "../Renderer/weather.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Core/PtrList.h"
#include "../Core/Sector.h"
#include "../Core/World.h"
#include "../Effects/fxSystem.h"
#include "../RwStuff/handy.h"
#include "../Ragdoll/IKChain.h"
#include "../../RWMBR/SDK/plugin/hanim/rphanim.h"
#include "../Core/Pools.h"
#include "../Core/Fire.h"
#include "../Core/fileMgr.h"
#include "../Core/ModelIndices.h"
#include "PedGeometryAnalyser.h"
#include "../Collision/ColSphere.h"
#include "../Core/player.h"
#include "../Objects/Object.h"
#include "../Event/Events.h"
#include "../Task/Task.h"
#include "../Task/TaskAttack.h"
#include "../Task/TaskBasic.h"
#include "../Task/PlayerRelationships.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskGoTo.h"
#include "../Task/TaskPlayer.h"
#include "../Task/TaskSecondary.h"
#include "../Task/TaskTypes.h"
#include "../Event/EventTypes.h"
#include "../Vehicles/Bike.h"
#include "../Clothes/clothes.h"

const int CEntityScanner::ms_iScanPeriod = 16;
const int CAttractorScanner::ms_iScanPeriod = 1500;
const int CAttractorScanner::ms_iScanLatency = 3000;
const float CPedPotentialCollisionScanner::ms_fPedAvoidDistance = 2.5f;
const float CVehiclePotentialCollisionScanner::ms_fVehiclePotentialRunOverDistance = 4.0f;
const float CVehiclePotentialCollisionScanner::ms_fVehicleThreatMultiplier = 2.0f;
const float CVehiclePotentialCollisionScanner::ms_fMinAvoidSpeed = 0.05f;
const float CVehiclePotentialCollisionScanner::ms_fMinAvoidScaredSpeed = 0.3f;
const float CVehiclePotentialCollisionScanner::ms_fSlowDiveDist = -0.5f;
const float CVehiclePotentialCollisionScanner::ms_fFastDiveDist = 0.1f;
const float CVehiclePotentialCollisionScanner::ms_fVehicleAvoidDistance = 5.0f;
const float CVehiclePotentialCollisionScanner::ms_fMinIntersectionLength = 0.5f;
const int CVehiclePotentialCollisionScanner::ms_iPeriod = 500;
const float CBuildingPotentialCollisionScanner::ms_fLookAheadDistanceWalking = 4.0f;
const float CBuildingPotentialCollisionScanner::ms_fLookAheadDistanceRunning = 8.0f;
const float CBuildingPotentialCollisionScanner::ms_fNormalZThreshold = 0.707f;
const int CBuildingPotentialCollisionScanner::ms_iPeriod = 500;
const float CObjectPotentialCollisionScanner::ms_fObjectAvoidDistance = 7.5f;
const float CObjectPotentialCollisionScanner::ms_fMinIntersectionLength = 0.5f;
const int CObjectPotentialCollisionScanner::ms_iPeriod = 500;
int CPedAcquaintanceScanner::ms_iAcquaintanceScanPeriod = 500;
int CPedAcquaintanceScanner::ms_iAcquaintanceLatencyPeriodDefinite = 3000;
int CPedAcquaintanceScanner::ms_iAcquaintanceLatencyPeriodMaybe = 200;
char *CDecisionMakerTypesFileLoader::ms_ped_DM_Names[5] = {"m_empty.ped", "m_norm.ped", "m_tough.ped", "m_weak.ped",
                                                           "m_steal.ped"};
char *CDecisionMakerTypesFileLoader::ms_grp_DM_Names[1] = {"MISSION.grp"};
float CPedAcquaintanceScanner::ms_fThresholdDotProduct;
const int32 CSexyPedScanner::ms_iScanPeriod = 500;
const int32 CSexyPedScanner::ms_iSexyPedLatencyPeriod = 3000;
const int32 CSexyPedScanner::ms_fSexyPedRange = 100;
const int CNearbyFireScanner::ms_iLatencyPeriod = 100;
const float CNearbyFireScanner::ms_fNearbyFireRange = 20.0f;
const float CNearbyFireScanner::ms_fPotentialWalkIntoFireRange = 4.0f;
const float CCollisionEventScanner::ms_fMinVelToDamagePedSqr = 0.05f * 0.05f;
const float CCollisionEventScanner::ms_fTrailerMinVelToDamagePedSqr = 0.05f * 0.05f;
const float CPedIntelligence::ms_fSenseRange = 15.0f;
const float CPedIntelligence::ms_fSenseRangeOfMissionPeds = 30.0f;
const float CPedIntelligence::ms_fSenseRangeOfGangPeds = 40.0f;
const float CPedIntelligence::ms_fFollowNodeThresholdDistance = 30.0f;
int CPedIntelligence::ms_iDesiredMoveState = 6;
const int CPedIntelligence::ms_iStaticCounterStuckCount = 30;
const uint32 CPedIntelligence::ms_iNumCollisionFramesTolerance = 4;
const float CPedIntelligence::ms_iStaticCountColPosToleranceSqr = 0.0625f;
const uint32 CInterestingEvents::ms_iScanFrequency = 500;

float LIGHT_AI_LEVEL_MAX = 0.3f;
float LIGHT_AI_SCALE_RANGE = 30.0f;
float LIGHT_AI_SCALE_RANGE2 = 50.0f;
float LIGHT_AI_SCALE_MIN = 0.5f;
float LIGHT_AI_SCALE_MIN_SEEN = 2.0f;
float LIGHT_AI_SCALE_THRESHOLD_DIST = 1.0f;
float STEALTH_KILL_RANGE = 2.5f;

CPedStuckChecker::CPedStuckChecker()
{
    m_nStuckCounter = 0;
    m_nStuck = 0;
}

// NONMATCHING: the fZ1/fZ2 selects (the original if-converts a diamond, cmp r0, #1 / ite eq; ours speculates the
// load), the placement of the nPlaceOnGround = 1/2 chain (the original lays it out at the end of the function) and
// its SetPosition stores. Line 217 (a CEntity flag-byte read the original merged into the GetIsStuck test at line 92)
// and line 87's nSolution (unused, no location) aren't recovered beyond the declaration.
bool CPedStuckChecker::TestPedStuck(CPed *pPed, CEventGroup *pEventGroup)
{
    if (!pPed->GetUsesCollision() || pPed->m_pAttachToEntity || pPed->GetPedState() == PED_DIE ||
        pPed->GetPedState() == PED_DEAD)
    {
        m_nStuckCounter = 0;
        m_nStuck = 0;
        return false;
    }

    int32 nSolution;

    if (pPed->GetIsStanding() || pPed->m_nPedFlags.bWasStanding ||
        !((pPed->GetDamageEntity() && pPed->GetDamageImpulseMagnitude() > 0.0f) ||
          (pPed->IsPlayer() == true && pPed->GetIsStuck())) ||
        pPed->GetPedIntelligence()->GetTaskSwim() || pPed->GetPedIntelligence()->GetTaskJetPack() ||
        pPed->GetPedIntelligence()->GetTaskClimb())
    {
        m_nStuckCounter = 0;
        m_nStuck = 0;
        return false;
    }

    {
        CColPoint cCol1, cCol2;
        float fZ2, fZ1;
        CVector vecMoveDelta;
        CVector vecCheckDelta;
        CEntity *pEntity = NULL;

        if (m_nStuckCounter == 0 || m_nStuckCounter > 10000)
        {
            m_nStuckCounter = 1;
            m_nStuck = 0;
            m_vecPreviousPos = pPed->GetPosition();
            vecMoveDelta = CVector(0.0f, 0.0f, 0.0f);
        }
        else
        {
            vecMoveDelta = pPed->GetPosition() - m_vecPreviousPos;
            m_nStuckCounter++;
        }

        if ((m_nStuckCounter > 50.0f / (MAX(CTimer::GetTimeStep(), 0.01f) * 4.0f) &&
             vecMoveDelta.MagnitudeSqr() < m_nStuckCounter * 0.01f) ||
            (pPed->m_nNoOfCollisionRecords > 1 &&
             m_nStuckCounter > 50.0f / (MAX(CTimer::GetTimeStep(), 0.01f) * 2.0f) &&
             CMaths::Abs(vecMoveDelta.z) < m_nStuckCounter * 0.004f))
        {
            if ((CTimer::m_FrameCounter + pPed->RandomSeed + 3) & 7)
                m_nStuck = 1;
            else
            {
                vecCheckDelta = pPed->GetPosition();
                vecCheckDelta.z += 1.0f;
                if (CWorld::ProcessVerticalLine(vecCheckDelta, pPed->GetPosition().z - 1.0f, cCol1, pEntity, true, true,
                                                false, true, false, false, NULL) == true)
                {
                    if ((pPed->m_nPedFlags.bHeadStuckInCollision &&
                         cCol1.m_vecPosition.z + 1.0f >= pPed->GetPosition().z) ||
                        (pPed->GetDamageImpulseMagnitude() > 0.0f && pPed->GetDamageEntity() &&
                         pPed->GetDamageEntity()->GetIsTypePed() && pPed->m_vecDamageNormal.z > 0.3f))
                    {
                    }
                    else
                    {
                        vecCheckDelta.z = cCol1.m_vecPosition.z + 1.0f;
                        pPed->SetPosition(vecCheckDelta);

                        if (pPed->m_nPedFlags.bHeadStuckInCollision)
                            pPed->m_nPedFlags.bHeadStuckInCollision = false;
                    }

                    pPed->SetIsStanding(true);
                    m_nStuckCounter = 0;
                    m_nStuck = 0;
                }
            }
        }
        else if (pPed->m_nNoOfCollisionRecords == 1 && pPed->m_aCollisionRecordPtrs[0] &&
                 pPed->m_aCollisionRecordPtrs[0]->GetIsTypeBuilding() &&
                 m_nStuckCounter > 50.0f / (MAX(CTimer::GetTimeStep(), 0.01f) * 2.0f) &&
                 CMaths::Abs(vecMoveDelta.z) < m_nStuckCounter * 0.004f)
        {
            vecCheckDelta.x = -vecMoveDelta.y;
            vecCheckDelta.y = vecMoveDelta.x;
            vecCheckDelta.z = 1.0f;
            vecCheckDelta.Normalise();

            if (CWorld::ProcessVerticalLine(pPed->GetPosition() + vecCheckDelta, -20.0f, cCol1, pEntity, true, false,
                                            false, false, false, false, NULL) &&
                CWorld::GetIsLineOfSightClear(pPed->GetPosition(), pPed->GetPosition() + vecCheckDelta, true, true,
                                              false, true, false, false, false) == true)
                fZ1 = cCol1.m_vecPosition.z;
            else
                fZ1 = 5001.0f;

            if (CWorld::ProcessVerticalLine(pPed->GetPosition() - vecCheckDelta, -20.0f, cCol2, pEntity, true, false,
                                            false, false, false, false, NULL) &&
                CWorld::GetIsLineOfSightClear(pPed->GetPosition(), pPed->GetPosition() - vecCheckDelta, true, true,
                                              false, true, false, false, false) == true)
                fZ2 = cCol2.m_vecPosition.z;
            else
                fZ2 = 5002.0f;

            {
                int16 nPlaceOnGround = 0;
                if (fZ1 > 5000.0f && fZ2 > 5000.0f)
                    nPlaceOnGround = -1;
                else if (fZ1 < 5000.0f && fZ1 > pPed->GetPosition().z - 1.0f && (fZ2 < 5001.0f || fZ1 < fZ2))
                    nPlaceOnGround = 1;
                else if (fZ2 < 5001.0f && fZ2 > pPed->GetPosition().z - 1.0f)
                    nPlaceOnGround = 2;

                if (nPlaceOnGround > 0 && !pPed->m_nPedFlags.bHeadStuckInCollision &&
                    !(pPed->GetDamageImpulseMagnitude() > 0.0f && pPed->GetDamageEntity() &&
                      pPed->GetDamageEntity()->GetIsTypePed() && pPed->m_vecDamageNormal.z > 0.3f))
                {
                    if (nPlaceOnGround == 2)
                        pPed->SetPosition(cCol2.m_vecPosition);
                    else
                        pPed->SetPosition(cCol1.m_vecPosition);

                    pPed->GetPosition().z += 1.0f;
                }

                if (fZ1 < fZ2)
                    vecCheckDelta = -1.0f * vecCheckDelta;

                vecCheckDelta.z = 1.0f;
                pPed->ApplyMoveForce(4.0f * vecCheckDelta);

                if (nPlaceOnGround >= 0)
                {
                    pPed->SetPosition(pPed->GetPosition() + 0.25f * vecCheckDelta);
                    pPed->m_fCurrentHeading =
                        CGeneral::GetRadianAngleBetweenPoints(vecCheckDelta.x, vecCheckDelta.y, 0.0f, 0.0f);
                    pPed->m_fDesiredHeading = pPed->m_fCurrentHeading =
                        CGeneral::LimitRadianAngle(pPed->m_fCurrentHeading);
                    pPed->SetOrientation(0.0f, 0.0f, pPed->m_fCurrentHeading);
                }

                m_nStuck = 2;
            }
        }
    }

    if (m_nStuck == 0)
        return false;

    bool bUnderWater = false;
    if (pEventGroup->GetEventOfType(CEventTypes::EVENT_IN_WATER) &&
        ((CEventInWater *)pEventGroup->GetEventOfType(CEventTypes::EVENT_IN_WATER))->GetBuoyancyFraction() > 1.0f)
        bUnderWater = true;

    if (bUnderWater)
    {
        pPed->SetIsStanding(false);
        return false;
    }

    {
        CEventStuckInAir event(pPed);
        pEventGroup->Add(event, false);
    }

    return true;
}

CEntityScanner::CEntityScanner()
{
    for (int i = 0; i < 16; i++)
    {
        m_entities[i] = NULL;
    }
    m_pClosestEntity = NULL;
    m_timer.SetPeriod(ms_iScanPeriod);
}

CEntityScanner::~CEntityScanner()
{
    Clear();
}

void CEntityScanner::Clear()
{
    for (int i = 0; i < 16; i++)
    {
        if (m_entities[i])
        {
            m_entities[i]->CleanUpOldReference(&m_entities[i]);
            m_entities[i] = NULL;
        }
    }

    if (m_pClosestEntity)
    {
        m_pClosestEntity->CleanUpOldReference(&m_pClosestEntity);
        m_pClosestEntity = NULL;
    }
}

void CEntityScanner::ScanForEntitiesInRange(const int iScanType, const CPed &ped)
{
    if (m_timer.Tick())
    {
        Clear();

        bool bIsPlayer = FindPlayerPed(-1) == &ped;

        const float fRadius = ped.GetPedIntelligence()->GetSenseRange();
        const CVector &vCentre = ped.GetPosition();

        int iNoOfEntities = 0;
        float fMinDistSqr = FLT_MAX;
        float fDistanceSqr[16];
        for (int i = 0; i < 16; i++)
        {
            fDistanceSqr[i] = FLT_MAX;
        }

        const int iLeft = MAX((int32)CMaths::Floor((vCentre.x - fRadius) / 50.0f + 60.0f), 0);
        const int iBottom = MAX((int32)CMaths::Floor((vCentre.y - fRadius) / 50.0f + 60.0f), 0);
        const int iRight = MIN((int32)CMaths::Floor((vCentre.x + fRadius) / 50.0f + 60.0f), 119);
        const int iTop = MIN((int32)CMaths::Floor((vCentre.y + fRadius) / 50.0f + 60.0f), 119);

        CWorld::AdvanceCurrentScanCode();
        ((CPed &)ped).SetScanCode(CWorld::GetCurrentScanCode());

        int y;
        for (y = iBottom; y <= iTop; y++)
        {
            int x;
            for (x = iLeft; x <= iRight; x++)
            {
                CRepeatSector &sector = CWorld::GetRepeatSector(x, y);

                CPtrList *pEntityPtrList = NULL;
                switch (iScanType)
                {
                case 0:
                    pEntityPtrList = &sector.GetOverlapVehiclePtrList();
                    break;
                case 1:
                    pEntityPtrList = &sector.GetOverlapPedPtrList();
                    break;
                case 2:
                    pEntityPtrList = &sector.GetOverlapObjectPtrList();
                    break;
                }

                CPtrNode *pNode = pEntityPtrList->GetHeadPtr();
                while (pNode)
                {
                    CEntity *pEntity = (CEntity *)pNode->GetPtr();
                    pNode = pNode->GetNextPtr();

                    if (pEntity->GetScanCode() != CWorld::GetCurrentScanCode())
                    {
                        pEntity->SetScanCode(CWorld::GetCurrentScanCode());

                        if (iScanType == 1 && !bIsPlayer)
                        {
                            if (((CPed *)pEntity)->GetPedState() == PED_DEAD)
                                continue;
                        }

                        float fDistSqr = (pEntity->GetPosition() - vCentre).MagnitudeSqr();
                        if (fDistSqr < fRadius * fRadius)
                        {
                            for (int nTestDist = 0; nTestDist < 16; nTestDist++)
                            {
                                if (m_entities[nTestDist] == NULL)
                                {
                                    m_entities[nTestDist] = pEntity;
                                    fDistanceSqr[nTestDist] = fDistSqr;
                                    iNoOfEntities++;
                                    break;
                                }
                                else if (fDistSqr < fDistanceSqr[nTestDist])
                                {
                                    for (int nShuffle = CMaths::Min(iNoOfEntities, 15); nShuffle > nTestDist;
                                         nShuffle--)
                                    {
                                        m_entities[nShuffle] = m_entities[nShuffle - 1];
                                        fDistanceSqr[nShuffle] = fDistanceSqr[nShuffle - 1];
                                    }

                                    m_entities[nTestDist] = pEntity;
                                    fDistanceSqr[nTestDist] = fDistSqr;

                                    if (iNoOfEntities < 16)
                                        iNoOfEntities++;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }

        for (int nReference = 0; nReference < iNoOfEntities; nReference++)
        {
            if (m_entities[nReference])
                m_entities[nReference]->RegisterReference(&m_entities[nReference]);
        }

        if (m_entities[0])
        {
            m_pClosestEntity = m_entities[0];
            m_pClosestEntity->RegisterReference(&m_pClosestEntity);
        }
    }
}

void CVehicleScanner::ScanForVehiclesInRange(const CPed &ped)
{
    if (ped.IsAlive() == true)
    {
        if (ped.m_pMyVehicle && ped.m_nPedFlags.bInVehicle)
        {
            if (ped.GetCharCreatedBy() == MISSION_CHAR)
            {
                CEntityScanner::ScanForEntitiesInRange(0, ped);

                if (m_pClosestEntity)
                    m_pClosestEntity->CleanUpOldReference(&m_pClosestEntity);
                m_pClosestEntity = ped.m_pMyVehicle;
                if (m_pClosestEntity)
                    m_pClosestEntity->RegisterReference(&m_pClosestEntity);
            }
        }
        else
        {
            CEntityScanner::ScanForEntitiesInRange(0, ped);
        }
    }
}

CVehicle *CVehicleScanner::GetClosestVehicleInRange() const
{
    return (CVehicle *)GetClosestEntity();
}

void CPedScanner::ScanForPedsInRange(const CPed &ped)
{
    if (ped.IsAlive() == true)
    {
        CEntityScanner::ScanForEntitiesInRange(1, ped);
    }
}

CPed *CPedScanner::GetClosestPedInRange() const
{
    return (CPed *)GetClosestEntity();
}

void CObjectScanner::ScanForObjectsInRange(const CPed &ped)
{
    if (ped.m_pMyVehicle && ped.m_nPedFlags.bInVehicle)
        return;

    if (ped.IsAlive() == true)
    {
        CEntityScanner::ScanForEntitiesInRange(2, ped);
    }
}

CObject *CObjectScanner::GetClosestObjectInRange() const
{
    return (CObject *)GetClosestEntity();
}

CAttractorScanner::CAttractorScanner()
    : m_bActivated(true),
      m_pPreviousEffect(NULL),
      m_pPreviousEntity(NULL)
{
    Clear();
}

CAttractorScanner::~CAttractorScanner()
{
}

void CAttractorScanner::Clear()
{
    for (int i = 0; i < 10; i++)
    {
        m_entities[i] = NULL;
        m_effects[i] = NULL;
        m_minDistanceSquared[i] = (i == QT_SHELTER || i == QT_SCRIPTED) ? CPedAttractorManager::ms_fSearchDistance *
                                                                              CPedAttractorManager::ms_fSearchDistance
                                                                        : 5.0f * 5.0f;
    }
}

void CAttractorScanner::ScanForAttractorsInRange(const CPed &ped)
{
    if (!m_bActivated)
        return;

    if (ped.m_nPedFlags.bInVehicle)
        return;

    CTask *pTask = ped.GetPedIntelligence()->GetTaskActive();
    if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_EFFECT)
    {
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iScanLatency);
        return;
    }

    if (!m_timer.IsSet())
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iScanPeriod);

    if (m_timer.IsOutOfTime())
    {
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iScanPeriod);

        Clear();

        const int32 nLeft = MAX(
            (int32)CMaths::Floor((ped.GetPosition().x - CPedAttractorManager::ms_fSearchDistance) / 50.0f + 60.0f), 0);
        const int32 nBottom = MAX(
            (int32)CMaths::Floor((ped.GetPosition().y - CPedAttractorManager::ms_fSearchDistance) / 50.0f + 60.0f), 0);
        const int32 nRight =
            MIN((int32)CMaths::Floor((ped.GetPosition().x + CPedAttractorManager::ms_fSearchDistance) / 50.0f + 60.0f),
                119);
        const int32 nTop =
            MIN((int32)CMaths::Floor((ped.GetPosition().y + CPedAttractorManager::ms_fSearchDistance) / 50.0f + 60.0f),
                119);

        for (int32 y = nBottom; y <= nTop; y++)
        {
            for (int32 x = nLeft; x <= nRight; x++)
            {
                CSector &sector = CWorld::GetSector(x, y);
                ScanForAttractorsInPtrList(sector.GetOverlapBuildingPtrList(), ped);
                CRepeatSector &repeatSector = CWorld::GetRepeatSector(x, y);
                ScanForAttractorsInPtrList(repeatSector.GetOverlapObjectPtrList(), ped);
            }
        }

        for (int i = 0; i < 64; i++)
        {
            if (CScripted2dEffects::ms_activated[i])
            {
                if (CScripted2dEffects::ms_userLists[i].IsUserModel(ped.GetModelIndex()) ||
                    CScripted2dEffects::ms_userLists[i].IsUserType(ped.GetPedType()))
                {
                    AddEffect(&CScripted2dEffects::ms_effects[i], NULL, ped);
                }
            }
        }

        C2dEffect *pNearestEffect = NULL;
        CEntity *pNearestEntity = NULL;
        GetNearestAttractorInRange(pNearestEffect, pNearestEntity);
        if (pNearestEffect && (pNearestEffect != m_pPreviousEffect || m_pPreviousEntity != pNearestEntity))
        {
            if (pNearestEffect->attr.q.m_type == QT_SCRIPTED)
            {
                if (GetNearestPedNotUsingAttractor(*pNearestEffect) == &ped)
                {
                    CEventScriptedAttractor event(pNearestEffect, pNearestEntity);
                    if (ped.GetPedIntelligence()->AddEvent(event, false))
                    {
                        m_pPreviousEffect = pNearestEffect;
                        m_pPreviousEntity = pNearestEntity;
                    }
                }
            }
            else
            {
                CEventAttractor event(pNearestEffect, pNearestEntity, false);
                if (ped.GetPedIntelligence()->AddEvent(event, false))
                {
                    m_pPreviousEffect = pNearestEffect;
                    m_pPreviousEntity = pNearestEntity;
                }
            }
        }
    }
}

void CAttractorScanner::ScanForAttractorsInPtrList(CPtrList &ptrList, const CPed &ped)
{
    CPtrNode *pNode = ptrList.GetHeadPtr();
    bool bEnable = false;

    while (pNode)
    {
        CEntity *pEntity = (CEntity *)pNode->GetPtr();
        pNode = pNode->GetNextPtr();

        if (pEntity->GetIsTypeObject())
        {
            bEnable = ((CObject *)pEntity)->m_nObjectFlags.bEnableDisabledAttractors;
            if (((CObject *)pEntity)->m_nObjectFlags.bHasExploded || !pEntity->GetIsStatic())
                continue;
        }

        CBaseModelInfo *pBaseModel = CModelInfo::GetModelInfo(pEntity->GetModelIndex());
        for (int k = 0; k < pBaseModel->GetNum2dEffects(); k++)
        {
            C2dEffect *pEffect = pBaseModel->Get2dEffect(k);
            if (pEffect->m_type == ET_PEDQUEUE)
            {
                if (!(pEffect->attr.q.m_flags & 1) || bEnable)
                    AddEffect(pEffect, pEntity, ped);
            }
        }
    }
}

void CAttractorScanner::AddEffect(C2dEffect *pEffect, CEntity *pEntity, const CPed &ped)
{
    const int iEffectType = pEffect->attr.q.m_type;

    if ((iEffectType == QT_SHELTER && CWeather::IsRaining()) || (iEffectType != QT_SHELTER && !CWeather::IsRaining()))
    {
        CVector vEffectPos;
        if (pEntity)
            pEntity->TransformIntoWorldSpace(vEffectPos, pEffect->m_posn);
        else
            vEffectPos = pEffect->m_posn;

        CVector vDiff;
        vDiff.FromSubtract(ped.GetPosition(), vEffectPos);
        const float fDistanceSquared = vDiff.MagnitudeSqr();

        if (fDistanceSquared < m_minDistanceSquared[iEffectType])
        {
            float fRadius;
            if (pEffect->attr.q.m_type == QT_SCRIPTED)
            {
                fRadius = CScripted2dEffects::ms_radii[CScripted2dEffects::GetIndex(pEffect)];
                if (fRadius >= 0.0f && fDistanceSquared >= fRadius * fRadius)
                    return;
            }

            if (GetPedAttractorManager()->HasEmptySlot(pEffect, pEntity) == true)
            {
                CMatrix mat;
                if (pEntity)
                    mat = pEntity->GetMatrix();
                else
                    mat.SetScale(1.0f);

                const bool bIsApproachable = CPedAttractorManager::IsApproachable(pEffect, mat, 0, (CPed *)&ped);
                if (bIsApproachable == true)
                {
                    m_entities[iEffectType] = pEntity;
                    m_effects[iEffectType] = pEffect;
                    m_minDistanceSquared[iEffectType] = fDistanceSquared;
                }
            }
        }
    }
}

void CAttractorScanner::GetNearestAttractorInRange(C2dEffect *&pEffect, CEntity *&pEntity) const
{
    pEffect = NULL;
    pEntity = NULL;

    if (m_entities[QT_SHELTER])
    {
        pEffect = m_effects[QT_SHELTER];
        pEntity = m_entities[QT_SHELTER];
    }
    else
    {
        float fMaxDistSqr = FLT_MAX;
        for (int i = 0; i < 10; i++)
        {
            if (m_minDistanceSquared[i] < fMaxDistSqr && m_effects[i])
            {
                fMaxDistSqr = m_minDistanceSquared[i];
                pEffect = m_effects[i];
                pEntity = m_entities[i];
            }
        }
    }
}

CPed *CAttractorScanner::GetNearestPedNotUsingAttractor(const C2dEffect &effect)
{
    CPed *pNearestPed = NULL;
    float fNearestDist2 = FLT_MAX;
    CPedPool &pool = CPools::GetPedPool();
    int32 i = pool.GetSize();

    while (i--)
    {
        CPed *pPed = pool.GetSlot(i);
        if (pPed)
        {
            CTask *pTask = pPed->GetPedIntelligence()->GetTaskActive();
            if (!pTask || pTask->GetTaskType() != CTaskTypes::TASK_COMPLEX_USE_EFFECT)
            {
                CVector vDiff;
                vDiff.FromSubtract(effect.m_posn, pPed->GetPosition());
                const float fDist2 = vDiff.MagnitudeSqr();
                if (fDist2 < fNearestDist2)
                {
                    const int iEffectIndex = CScripted2dEffects::GetIndex(&effect);
                    if (CScripted2dEffects::ms_userLists[iEffectIndex].IsUserModel(pPed->GetModelIndex()) ||
                        CScripted2dEffects::ms_userLists[iEffectIndex].IsUserType(pPed->GetPedType()))
                    {
                        CMatrix identity;
                        identity.SetScale(1.0f);
                        if (CPedAttractorManager::IsApproachable((C2dEffect *)&effect, identity, 0, pPed))
                        {
                            pNearestPed = pPed;
                            fNearestDist2 = fDist2;
                        }
                    }
                }
            }
        }
    }

    return pNearestPed;
}

bool CAttractorScanner::GetClosestAttractorOfType(const CVector &pos, const float radius, const Int32 ModelIndexToFind,
                                                  const int32 queueType, const char *pTriggeredScriptName,
                                                  const bool bMustBeFree, const C2dEffect *pEffectToNeglect,
                                                  C2dEffect *&pClosestEffect, CEntity *&pClosestEntity)
{
    CVector vecEffectPosInWorldCoords;

    pClosestEffect = NULL;
    pClosestEntity = NULL;

    bool bFoundAMatch = false;
    float closestDistSq = 100000000.0f;

    int16 numNearEntities = -1;
    CEntity *pNearEntities[1024];
    CWorld::FindObjectsInRange(pos, radius, false, &numNearEntities, 1024, pNearEntities, true, false, false, true,
                               false);

    for (int32 i = 0; i < numNearEntities; i++)
    {
        const uint32 modelIndex = pNearEntities[i]->GetModelIndex();
        if (ModelIndexToFind == -1 || modelIndex == ModelIndexToFind)
        {
            CBaseModelInfo *pBaseModel = CModelInfo::GetModelInfo(modelIndex);
            for (int32 j = 0; j < pBaseModel->GetNum2dEffects(); j++)
            {
                C2dEffect *pEffect = pBaseModel->Get2dEffect(j);

                if (pEffectToNeglect && pEffect == pEffectToNeglect)
                    continue;

                if (pEffect->m_type != ET_PEDQUEUE)
                    continue;

                if (pEffect->attr.q.m_type != queueType)
                    continue;

                if (pTriggeredScriptName && strcasecmp(pTriggeredScriptName, pEffect->attr.q.m_scriptName) != 0)
                    continue;

                if (bMustBeFree == true && GetPedAttractorManager()->HasEmptySlot(pEffect, pNearEntities[i]) != true)
                    continue;

                pNearEntities[i]->TransformIntoWorldSpace(vecEffectPosInWorldCoords, pEffect->m_posn);
                float dist = (pos - vecEffectPosInWorldCoords).MagnitudeSqr();
                if (dist < closestDistSq)
                {
                    closestDistSq = dist;
                    pClosestEffect = pEffect;
                    pClosestEntity = pNearEntities[i];
                    bFoundAMatch = true;
                }
            }
        }
    }

    return bFoundAMatch;
}

void CPedPotentialCollisionScanner::ScanForPedPotentialCollisionEvents(const CPed &ped, CPed *pClosestPed) const
{
    if (!pClosestPed)
        return;

    if (!ped.m_nFlags.bUsesCollision)
        return;

    CTask *pTaskActiveSimplest = ped.GetPedIntelligence()->GetTaskActiveSimplest();
    if (!pTaskActiveSimplest)
        return;

    if (!CTask::IsGoToTask(pTaskActiveSimplest))
        return;

    const int iMoveState = ped.GetPedIntelligence()->GetMoveStateFromGoToTask();
    if (iMoveState == PEDMOVE_STILL)
        return;

    CTaskSimpleGoTo *pTaskGoTo = (CTaskSimpleGoTo *)pTaskActiveSimplest;
    const CVector &vTarget = pTaskGoTo->GetTarget();

    int i;
    const int N = 16;
    CEntity **ppEntities = ped.GetPedIntelligence()->GetNearbyPeds();
    CPed *pClosestBlockingPed = NULL;
    float fClosestPedDist2 = ms_fPedAvoidDistance * ms_fPedAvoidDistance;

    for (i = 0; i < N; i++)
    {
        CPed *pClosePed = (CPed *)ppEntities[i];
        if (pClosePed && pClosePed->IsAlive() == true && pClosePed->m_nFlags.bUsesCollision)
        {
            CVector vDiff;
            vDiff.FromSubtract(pClosePed->GetPosition(), ped.GetPosition());
            if (DotProduct(vDiff, ped.GetMatrix().GetForward()) > 0.0f)
            {
                CColSphere sphere;
                sphere.Set(0.7f, pClosePed->GetPosition(), 0, 0, 0xff);
                CVector v1;
                CVector v2;
                if (sphere.IntersectEdge(ped.GetPosition(), vTarget, v1, v2) == true)
                {
                    const float f2 = vDiff.MagnitudeSqr();
                    if (f2 < fClosestPedDist2)
                    {
                        fClosestPedDist2 = f2;
                        pClosestBlockingPed = pClosePed;
                    }
                }
            }
        }
    }

    static const float fSmallVelAmountSqr = 0.01f;
    static const float fTooCloseToQuitDistSqr = 1.0f;

    if (pClosestBlockingPed)
    {
        CTask *pOtherPedTaskActiveSimplest = pClosestBlockingPed->GetPedIntelligence()->GetTaskActiveSimplest();
        if (pOtherPedTaskActiveSimplest && CTask::IsGoToTask(pOtherPedTaskActiveSimplest))
        {
            const float fDot = DotProduct(ped.GetMatrix().GetForward(), pClosestBlockingPed->GetMatrix().GetForward());
            if (fDot >= 0.923f)
            {
                const CVector vPedVel = CVector(ped.GetMoveSpeed().x, ped.GetMoveSpeed().y, 0.0f) * 50.0f;
                const CVector vOtherPedVel =
                    CVector(pClosestBlockingPed->GetMoveSpeed().x, pClosestBlockingPed->GetMoveSpeed().y, 0.0f) * 50.0f;
                const float fPedVel = vPedVel.MagnitudeSqr();
                const float fOtherPedVel = vOtherPedVel.MagnitudeSqr() + 0.25f;
                if (fClosestPedDist2 > fTooCloseToQuitDistSqr && !CMaths::Eq(fOtherPedVel, 0.0f, fSmallVelAmountSqr) &&
                    fOtherPedVel > fPedVel)
                    return;
            }
        }

        CEventPotentialWalkIntoPed event(pClosestBlockingPed, vTarget,
                                         ped.GetPedIntelligence()->GetMoveStateFromGoToTask());
        ped.GetPedIntelligence()->AddEvent(event, false);
    }
}

void CVehiclePotentialCollisionScanner::ScanForVehiclePotentialCollisionEvents(const CPed &ped,
                                                                               CEntity **ppNearbyVehicles,
                                                                               const int iMaxNumVehicles)
{
    if (!m_timer.IsSet())
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iPeriod);

    if (m_timer.IsOutOfTime())
    {
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iPeriod);

        CTask *pTaskActiveSimplest = ped.GetPedIntelligence()->GetTaskActiveSimplest();
        if (pTaskActiveSimplest && CTask::IsGoToTask(pTaskActiveSimplest))
        {
            CVehicle *pVehicle = ped.GetPedIntelligence()->GetClosestVehicleInRange();
            if (pVehicle)
            {
                CVector vDiff;
                vDiff.FromSubtract(ped.GetPosition(), pVehicle->GetPosition());

                CColModel &cm = pVehicle->GetColModel();
                CMatrix &mat = pVehicle->GetMatrix();
                CVector wldmin;
                wldmin.FromMultiply(mat, cm.GetBoundBoxMin());
                CVector wldmax;
                wldmax.FromMultiply(mat, cm.GetBoundBoxMax());

                const CVector up_vec = mat.GetUp();
                const float up_planedist = DotProduct(up_vec, wldmax);
                const CVector down_vec = up_vec * -1.0f;
                const float down_planedist = DotProduct(down_vec, wldmin);

                const bool isZThreat = DotProduct(up_vec, ped.GetPosition()) - up_planedist < 0.5f &&
                                       DotProduct(down_vec, ped.GetPosition()) - down_planedist < 0.5f;

                const float fVehicleAvoidDistance = pVehicle->GetVehicleType() == VEHICLE_TYPE_TRAIN
                                                        ? 2.0f * ms_fVehicleAvoidDistance
                                                        : ms_fVehicleAvoidDistance;

                if (isZThreat && (ped.m_nPedFlags.bHasJustLeftCar ||
                                  vDiff.MagnitudeSqr() < fVehicleAvoidDistance * fVehicleAvoidDistance))
                {
                    const CVector &vTarget = ((CTaskSimpleGoTo *)pTaskActiveSimplest)->GetTarget();
                    float fIntersectionLength = 0.0f;
                    if (!CPedGeometryAnalyser::GetIsLineOfSightClear(ped, vTarget, *pVehicle, fIntersectionLength) &&
                        fIntersectionLength > ms_fMinIntersectionLength)
                    {
                        CEventPotentialWalkIntoVehicle event(pVehicle,
                                                             ped.GetPedIntelligence()->GetMoveStateFromGoToTask());
                        ped.GetPedIntelligence()->AddEvent(event, false);
                    }
                }
            }
        }
    }
}

void CBuildingPotentialCollisionScanner::ScanForBuildingPotentialCollisionEvents(const CPed &ped)
{
}

void CObjectPotentialCollisionScanner::ScanForObjectPotentialCollisionEvents(const CPed &ped)
{
    if (!m_timer.IsSet())
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iPeriod);

    if (m_timer.IsOutOfTime())
    {
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iPeriod);

        const int iMoveState = ped.GetPedIntelligence()->GetMoveStateFromGoToTask();

        if (!ped.IsPlayer() && iMoveState != PEDMOVE_STILL)
        {
            CTask *pTaskActiveSimplest = ped.GetPedIntelligence()->GetTaskActiveSimplest();
            if (pTaskActiveSimplest && CTask::IsGoToTask(pTaskActiveSimplest))
            {
                CObjectScanner objectScanner;
                objectScanner.ScanForObjectsInRange(ped);

                CObject *pObject = objectScanner.GetClosestObjectInRange();
                CEntity &entity = *pObject;

                if (pObject && !pObject->m_nObjectFlags.bIsPickUp && !pObject->m_nObjectFlags.bHasBeenShattered &&
                    entity.GetUsesCollision())
                {
                    CVector vDiff;
                    vDiff.FromSubtract(ped.GetPosition(), pObject->GetPosition());
                    if (vDiff.MagnitudeSqr() < ms_fObjectAvoidDistance * ms_fObjectAvoidDistance)
                    {
                        const CVector &vTarget = ((CTaskSimpleGoTo *)pTaskActiveSimplest)->GetTarget();

                        const float vObjCentreZ = pObject->GetBoundCentre().z;
                        const float fPedMinZ = ped.GetPosition().z - 1.0f;
                        const float fPedMaxZ = ped.GetPosition().z + 1.0f;
                        const float fObjMinZ = vObjCentreZ - pObject->GetBoundRadius();
                        const float fObjMaxZ = vObjCentreZ + pObject->GetBoundRadius();

                        if (fPedMinZ <= fObjMaxZ && fPedMaxZ >= fObjMinZ)
                        {
                            float fIntersectionLength = 0.0f;
                            if (!CPedGeometryAnalyser::GetIsLineOfSightClear(ped, vTarget, entity,
                                                                             fIntersectionLength) &&
                                fIntersectionLength > ms_fMinIntersectionLength)
                            {
                                if (!CPedGeometryAnalyser::GetIsLineOfSightClear(
                                        ped.GetPosition() - CVector(0.0f, 0.0f, 0.75f), vTarget, entity))
                                {
                                    CEventPotentialWalkIntoObject event(pObject, iMoveState);
                                    ped.GetPedIntelligence()->AddEvent(event, false);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

void CPedAcquaintanceScanner::ScanForPedAcquaintanceEvents(CPed &ped, CEntity **ppNearbyPeds, const int iMaxNumPeds)
{
    if (!m_timer.IsSet())
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iAcquaintanceScanPeriod);

    if (m_timer.IsOutOfTime())
    {
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iAcquaintanceScanPeriod);

        if (IsScanPermitted(ped) == true)
        {
            CPed *pAcquaintancePed = NULL;
            int iAcquaintancePedScanType = -1;
            FindClosestAcquaintance(ped, -1, ppNearbyPeds, iMaxNumPeds, pAcquaintancePed, iAcquaintancePedScanType);
        }
    }
}

// NONMATCHING: the acquaintance-type loop (the original ORs the bit test into bIsOtherPedAcquaintance and tests it
// in the latch after the type test; ours exits straight out of the loop), the first loop's exit test (blt; ours is
// rewritten to bne) and register allocation. The original's IsAlive test is a cbnz with the latch duplicated.
void CPedAcquaintanceScanner::FindClosestAcquaintance(CPed &ped, const int iAcquaintanceScanTypeExclusive,
                                                      CEntity **ppNearbyPeds, const int iMaxNumPeds,
                                                      CPed *&pAcquaintancePed, int &iAcquaintancePedScanType)
{
    CPed *pedsToScan[16];
    int numPedsToScan = 0;

    pAcquaintancePed = NULL;

    int i;
    for (i = 0; i < iMaxNumPeds; i++)
    {
        CEntity *pEntity = ppNearbyPeds[i];
        if (pEntity)
        {
            CPed *pOtherPed = (CPed *)pEntity;
            if (pOtherPed->IsAlive())
            {
                CVector vDiff = pOtherPed->GetPosition() - ped.GetPosition();
                vDiff.Normalise();
                const float fDot = DotProduct(vDiff, ped.GetMatrix().GetForward());
                if (fDot > ms_fThresholdDotProduct || ped.m_nPedFlags.bInVehicle || pOtherPed->m_nPedFlags.bInVehicle)
                {
                    bool bIsOtherPedAcquaintance = false;
                    if (iAcquaintanceScanTypeExclusive == -1 && pOtherPed->GetPedType() == PEDTYPE_COP)
                        bIsOtherPedAcquaintance = true;

                    int iAcquaintanceScanType;
                    for (iAcquaintanceScanType = ACQUAINTANCE_TYPE_PED_HATE;
                         iAcquaintanceScanType >= 0 && bIsOtherPedAcquaintance == false; iAcquaintanceScanType--)
                    {
                        if (iAcquaintanceScanTypeExclusive == -1 ||
                            iAcquaintanceScanTypeExclusive == iAcquaintanceScanType)
                        {
                            const int32 nAcquaintanceBitField =
                                ped.m_acquaintances.GetAcquaintances(iAcquaintanceScanType);
                            if (CPedType::GetPedFlag(pOtherPed->GetPedType()) & nAcquaintanceBitField)
                                bIsOtherPedAcquaintance = true;
                        }
                    }

                    if (bIsOtherPedAcquaintance ||
                        (CGameLogic::LaRiotsActiveHere() == true && CanJoinLARiot(ped, *pOtherPed) == true))
                    {
                        bool bHasEventResponseTask = false;
                        if (pOtherPed->GetPedType() == PEDTYPE_COP)
                            bHasEventResponseTask = true;
                        else
                        {
                            // The original fills only four of the five entries and passes five, so HasResponse
                            // also reads the uninitialised fifth one.
                            int acquaintanceEvents[5];
                            acquaintanceEvents[0] = CEventTypes::EVENT_ACQUAINTANCE_PED_HATE;
                            acquaintanceEvents[1] = CEventTypes::EVENT_ACQUAINTANCE_PED_DISLIKE;
                            acquaintanceEvents[2] = CEventTypes::EVENT_ACQUAINTANCE_PED_RESPECT;
                            acquaintanceEvents[3] = CEventTypes::EVENT_ACQUAINTANCE_PED_IGNORE;
                            bHasEventResponseTask =
                                (CGameLogic::LaRiotsActiveHere() == true && CanJoinLARiot(ped, *pOtherPed) == true) ||
                                CDecisionMakerTypes::GetDecisionMakerTypes()->HasResponse(ped, acquaintanceEvents, 5);
                        }

                        if (bHasEventResponseTask)
                            pedsToScan[numPedsToScan++] = pOtherPed;
                    }
                }
            }
        }
    }

    int iAddedType = -1;
    for (i = 0; i < numPedsToScan; i++)
    {
        if (iAddedType != ACQUAINTANCE_TYPE_PED_HATE)
        {
            CPed *pOtherPed = pedsToScan[i];
            if (CPedGeometryAnalyser::CanPedTargetPed(
                    ped, *pOtherPed, !(ped.m_nPedFlags.bInVehicle || pOtherPed->m_nPedFlags.bInVehicle)) == true)
            {
                iAddedType = ScanAcquaintanceTypes(ped, iAcquaintanceScanTypeExclusive, iAddedType, pOtherPed,
                                                   pAcquaintancePed, iAcquaintancePedScanType);
            }
        }
    }
}

int CPedAcquaintanceScanner::ScanAcquaintanceTypes(const CPed &ped, const int iAcquaintanceScanTypeExclusive,
                                                   const int iAddedType, CPed *pOtherPed, CPed *&pAcquaintancePed,
                                                   int &iAcquaintancePedScanType)
{
    const float fLightLevel = ped.GetPedIntelligence()->CanSeeEntityWithLights(pOtherPed, false);

    int iAcquaintanceScanType;
    for (iAcquaintanceScanType = ACQUAINTANCE_TYPE_PED_HATE;
         iAcquaintanceScanType >= 0 && iAcquaintanceScanType != iAddedType; iAcquaintanceScanType--)
    {
        if (iAcquaintanceScanTypeExclusive == -1 || iAcquaintanceScanTypeExclusive == iAcquaintanceScanType)
        {
            bool bIsAcquaintance = false;
            if (iAcquaintanceScanTypeExclusive == -1 && iAcquaintanceScanType == ACQUAINTANCE_TYPE_PED_IGNORE &&
                pOtherPed->GetPedType() == PEDTYPE_COP)
            {
                bIsAcquaintance = true;
            }
            else
            {
                const int32 nAcquaintanceBitField = ped.m_acquaintances.GetAcquaintances(iAcquaintanceScanType);
                if (CPedType::GetPedFlag(pOtherPed->GetPedType()) & nAcquaintanceBitField)
                    bIsAcquaintance = true;
                else if (CGameLogic::LaRiotsActiveHere() == true && CanJoinLARiot(ped, *pOtherPed) == true)
                    bIsAcquaintance = true;
            }

            if (bIsAcquaintance &&
                (fLightLevel > 0.0f || (fLightLevel != 0.0f && iAcquaintanceScanType == ACQUAINTANCE_TYPE_PED_HATE)))
            {
                pAcquaintancePed = pOtherPed;
                iAcquaintancePedScanType = iAcquaintanceScanType;

                if (iAcquaintanceScanTypeExclusive != -1)
                    return iAcquaintanceScanType;

                if (pAcquaintancePed)
                {
                    const bool bAdded = AddAcquaintanceEvent(ped, iAcquaintancePedScanType, pAcquaintancePed);
                    m_timer.Set(CTimer::GetTimeInMilliseconds(),
                                (iAcquaintancePedScanType == ACQUAINTANCE_TYPE_PED_HATE && fLightLevel < 0.0f)
                                    ? ms_iAcquaintanceLatencyPeriodMaybe
                                    : ms_iAcquaintanceLatencyPeriodDefinite);
                    if (bAdded)
                        return iAcquaintancePedScanType;
                }
            }
        }
    }

    return -1;
}

bool CPedAcquaintanceScanner::AddAcquaintanceEvent(const CPed &ped, const int iAcquaintanceType, CPed *pAcquaintancePed)
{
    bool bAdded = false;
    switch (iAcquaintanceType)
    {
    case ACQUAINTANCE_TYPE_PED_RESPECT:
    {
        CEventAcquaintancePedRespect event(pAcquaintancePed);
        bAdded = ped.GetPedIntelligence()->AddEvent(event, false) != NULL;
        break;
    }
    case ACQUAINTANCE_TYPE_PED_LIKE:
    {
        CEventAcquaintancePedLike event(pAcquaintancePed);
        bAdded = ped.GetPedIntelligence()->AddEvent(event, false) != NULL;
        break;
    }
    case ACQUAINTANCE_TYPE_PED_IGNORE:
        if (pAcquaintancePed->GetPedType() == PEDTYPE_COP)
        {
            CEventSeenCop event(pAcquaintancePed);
            bAdded = ped.GetPedIntelligence()->AddEvent(event, false) != NULL;
        }
        break;
    case ACQUAINTANCE_TYPE_PED_DISLIKE:
    {
        CEventAcquaintancePedDislike event(pAcquaintancePed);
        bAdded = ped.GetPedIntelligence()->AddEvent(event, false) != NULL;
        break;
    }
    case ACQUAINTANCE_TYPE_PED_HATE:
    {
        float fLightLevel = ped.GetPedIntelligence()->CanSeeEntityWithLights(pAcquaintancePed, false);
        if (fLightLevel > 0.0f)
        {
            if (CCheat::IsCheatActive(CCheat::EVERYBODYATTACKSPLAYER_CHEAT) ||
                (CGameLogic::LaRiotsActiveHere() == true && CanJoinLARiot(ped, *pAcquaintancePed) == true))
            {
                CEventAcquaintancePedHate event(pAcquaintancePed);
                CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(&ped);
                if (pPedGroup)
                {
                    event.SetResponseTaskType(CTaskTypes::TASK_GROUP_KILL_THREATS_BASIC);
                    bAdded = pPedGroup->GetGroupIntelligence()->AddEvent(event);
                }
                else
                {
                    event.SetResponseTaskType(CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT);
                    bAdded = ped.GetPedIntelligence()->AddEvent(event, false) != NULL;
                }
            }
            else
            {
                CEventAcquaintancePedHate event(pAcquaintancePed);
                bAdded = ped.GetPedIntelligence()->AddEvent(event, false) != NULL;
            }
        }
        else if (fLightLevel < 0.0f)
        {
            CEventAcquaintancePedHateBadlyLit event(pAcquaintancePed, -1, CVector(0.0f, 0.0f, 0.0f));
            bAdded = ped.GetPedIntelligence()->AddEvent(event, false) != NULL;
        }
        break;
    }
    }
    return bAdded;
}

bool CPedAcquaintanceScanner::IsScanPermitted(const CPed &ped) const
{
    // DWARF: bIsPermitted has no value before the mission block (declared, assigned there), and each flag test is
    // `a && b` setting it to true (the original materialises both as 0/1 before the orr).
    bool bIsPermitted;

    if (!ped.IsAlive())
        return false;

    if (ped.GetCharCreatedBy() == MISSION_CHAR)
    {
        if (!m_bActivatedEverywhere)
        {
            bIsPermitted = false;

            if (ped.m_nPedFlags.bInVehicle && m_bActivatedInVehicle)
                bIsPermitted = true;

            if (CPedScriptedTaskRecord::GetStatus(&ped) && m_bActivatedDuringScriptCommands)
                bIsPermitted = true;

            if (!bIsPermitted)
                return false;
        }
    }

    CEvent *pEvent = ped.GetPedIntelligence()->GetCurrentEvent();
    if (pEvent && pEvent->GetEventType() == CEventTypes::EVENT_ACQUAINTANCE_PED_HATE)
    {
        CEventAcquaintancePedHate *pEventHate = (CEventAcquaintancePedHate *)pEvent;
        if (ped.GetPedIntelligence()->GetMaxNumRespectedFriendsToInform() == 0)
            return false;

        if (pEventHate->ComputeResponseTaskOfType((CPed *)&ped, CTaskTypes::TASK_SIMPLE_INFORM_RESPECTED_FRIENDS) !=
            true)
            return false;

        return ped.GetPedIntelligence()->FindRespectedFriendInInformRange();
    }

    return true;
}

bool CPedAcquaintanceScanner::CanJoinLARiot(const CPed &ped, const CPed &otherPed)
{
    const int pedType = ped.GetPedType();
    if (pedType == PEDTYPE_COP || pedType == PEDTYPE_MEDIC || pedType == PEDTYPE_FIRE || ped.IsPlayer() ||
        ped.GetCharCreatedBy() == MISSION_CHAR)
        return false;

    if (otherPed.IsPlayer() == true)
        return !ped.GetPedIntelligence()->Respects(otherPed);

    CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(&otherPed);
    if (pPedGroup && pPedGroup->GetGroupMembership()->GetLeader() &&
        pPedGroup->GetGroupMembership()->GetLeader()->IsPlayer() == true)
        return !ped.GetPedIntelligence()->Respects(*pPedGroup->GetGroupMembership()->GetLeader());

    {
        const bool bIsGangType = CPedType::IsGangType(pedType);
        const bool bIsOtherGangType = CPedType::IsGangType(otherPed.GetPedType());
        const bool bAreBothGangTypes = bIsGangType && bIsOtherGangType;
        return !bAreBothGangTypes || pedType != otherPed.GetPedType();
    }
}

void CPedAcquaintanceScanner::SetTimer(int32 msTime)
{
    m_timer.Set(CTimer::GetTimeInMilliseconds(), msTime);
}

bool CSexyPedScanner::IsScanPermitted(const CPed &ped) const
{
    if (ped.GetCharCreatedBy() == MISSION_CHAR)
        return true;

    if (ped.m_nPedFlags.bInVehicle)
        return false;

    return true;
}

void CSexyPedScanner::ScanForSexyPedEvents(const CPed &ped, CEntity **ppNearbyPeds, const int iMaxNumPeds)
{
    if (!m_timer.IsSet())
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iScanPeriod);

    if (!m_timer.IsOutOfTime())
        return;

    m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iScanPeriod);

    if (!IsScanPermitted(ped))
        return;

    CPed *closestSexyPed = NULL;
    float closestDistSq = 1.0e10f;

    const CVector vPedPos = ped.GetPosition();

    for (int i = 0; i < iMaxNumPeds; i++)
    {
        CEntity *pEntity = ppNearbyPeds[i];
        if (pEntity)
        {
            CPed *pOtherPed = (CPed *)pEntity;

            if (pOtherPed->GetPedType() == PEDTYPE_CIVFEMALE)
            {
                if (pOtherPed->m_pPedStats->m_nSexiness > ped.m_pPedStats->m_nSexiness)
                {
                    if (!pOtherPed->m_nPedFlags.bInVehicle)
                    {
                        const CVector vOtherPedPos = pOtherPed->GetPosition();
                        CVector vDiff;
                        vDiff.FromSubtract(vOtherPedPos, vPedPos);
                        const float distSq = vDiff.MagnitudeSqr();

                        if (distSq < ms_fSexyPedRange * ms_fSexyPedRange)
                        {
                            if (ped.GetPlayerData())
                                g_InterestingEvents.Add(CInterestingEvents::ESexyPed, pOtherPed);

                            if (distSq < closestDistSq)
                            {
                                if (DotProduct(vDiff, ped.GetMatrix().GetForward()) > 0.0f)
                                {
                                    if (CWorld::GetIsLineOfSightClear(vPedPos, vOtherPedPos, true, false, false, true,
                                                                      false, false, false))
                                    {
                                        closestSexyPed = pOtherPed;
                                        closestDistSq = distSq;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if (closestSexyPed)
    {
        CEventSexyPed event(closestSexyPed);
        ped.GetPedIntelligence()->AddEvent(event, false);
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iSexyPedLatencyPeriod);
    }
}

void CVehicleThreatScanner::ScanForVehicleThreatEvents(const CPed &ped, const CVehicleThreats &vehicleThreats,
                                                       CEntity **ppNearbyVehicles, const int iMaxNumVehicles,
                                                       CEventGroup *pEventGroup) const
{
}

void CNearbyFireScanner::ScanForNearbyFires(const CPed &ped)
{
    if (!m_timer.IsSet())
        m_timer.Set(CTimer::GetTimeInMilliseconds(), 0);

    if (m_timer.IsOutOfTime())
    {
        m_timer.Set(CTimer::GetTimeInMilliseconds(), ms_iLatencyPeriod);

        const int iMoveState = ped.GetPedIntelligence()->GetMoveStateFromGoToTask();

        CTask *pTask = ped.GetPedIntelligence()->GetTaskActive();

        CFire *pNearestFire = gFireManager.FindNearestFire(ped.GetPosition(), false, false);
        CVector vDiff;
        float f2;

        if (pNearestFire)
        {
            vDiff.FromSubtract(pNearestFire->m_vLocation, ped.GetPosition());
            f2 = vDiff.MagnitudeSqr();
            if (f2 < ms_fNearbyFireRange * ms_fNearbyFireRange && CMaths::Abs(vDiff.z) < 2.0f)
            {
                CEventFireNearby event(pNearestFire->m_vLocation);
                ped.GetPedIntelligence()->AddEvent(event, false);
            }
        }

        if (pTask && pTask->GetTaskType() != CTaskTypes::TASK_COMPLEX_WALK_ROUND_FIRE)
        {
            pTask = ped.GetPedIntelligence()->GetTaskActiveSimplest();
            if (pTask && CTask::IsGoToTask(pTask) && CMaths::Abs(vDiff.z) < 2.0f &&
                f2 < ms_fPotentialWalkIntoFireRange * ms_fPotentialWalkIntoFireRange && pNearestFire)
            {
                CEventPotentialWalkIntoFire event(pNearestFire->m_vLocation, pNearestFire->m_Strength, iMoveState);
                ped.GetPedIntelligence()->AddEvent(event, false);
            }
        }
    }
}

CDecision::CDecision()
{
    SetDefault();
}

void CDecision::SetDefault()
{
    for (int i = 0; i < 6; i++)
    {
        m_tasks[i] = (CTaskTypes::eTaskType)-1;

        int j;
        for (j = 0; j < 4; j++)
            m_probs[i][j] = 0;

        for (j = 0; j < 2; j++)
            m_bools[i][j] = false;
    }
}

void CDecision::Set(int *pTasks, float (*probs)[4], int (*bools)[2], float (*facialProbs)[6])
{
    for (int i = 0; i < 6; i++)
    {
        m_tasks[i] = (CTaskTypes::eTaskType)pTasks[i];

        uint32 fSum = 0;
        int j;
        for (j = 0; j < 4; j++)
            fSum += (uint32)probs[i][j];
        fSum = fSum / 255 + 1;

        for (j = 0; j < 4; j++)
            m_probs[i][j] = (uint8)(probs[i][j] / fSum);

        for (j = 0; j < 2; j++)
            m_bools[i][j] = bools[i][j];
    }
}

void CDecision::Add(const int iTaskType, float *pProbs, int *pBools)
{
    int iEmptySlot = -1;
    int i;
    for (i = 0; i < 6; i++)
    {
        bool bIsEmpty = true;

        if (m_tasks[i] != -1)
            bIsEmpty = false;

        if (bIsEmpty)
        {
            for (int j = 0; j < 4; j++)
            {
                if (m_probs[i][j] != 0)
                {
                    bIsEmpty = false;
                    break;
                }
            }
        }

        if (bIsEmpty)
        {
            for (int j = 0; j < 2; j++)
            {
                if (m_bools[i][j])
                {
                    bIsEmpty = false;
                    break;
                }
            }
        }

        if (bIsEmpty)
        {
            iEmptySlot = i;
            break;
        }
    }

    if (iEmptySlot != -1)
    {
        m_tasks[iEmptySlot] = (CTaskTypes::eTaskType)iTaskType;
        for (int j = 0; j < 4; j++)
            m_probs[iEmptySlot][j] = (uint8)pProbs[j];
        for (int j = 0; j < 2; j++)
            m_bools[iEmptySlot][j] = pBools[j];
    }
}

void CDecision::From(const CDecision &src)
{
    for (int i = 0; i < 6; i++)
    {
        m_tasks[i] = src.m_tasks[i];

        int j;
        for (j = 0; j < 4; j++)
            m_probs[i][j] = src.m_probs[i][j];

        for (j = 0; j < 2; j++)
            m_bools[i][j] = src.m_bools[i][j];
    }
}

void CDecision::MakeDecision(const int iEventSourceType, const bool bInVehicle, const int iTaskTypeToReject1,
                             const int iTaskTypeToReject2, const int iTaskTypeToReject3, const int iTaskTypeToSeek,
                             int16 &iTask, int16 &iFacialTask) const
{
    CDecisionSimple decision;

    int tasks[6];
    uint8 probs[6];
    uint8 indices[6];
    int i;
    for (i = 0; i < 6; i++)
    {
        tasks[i] = CTaskTypes::TASK_NONE;
        probs[i] = 0;
    }

    int iApplicable = 0;
    const int iCarIndex = bInVehicle ? 1 : 0;
    for (i = 0; i < 6; i++)
    {
        const uint8 iProb = m_probs[i][iEventSourceType];
        if (iProb && m_tasks[i] != -1 && m_tasks[i] != iTaskTypeToReject1 && m_tasks[i] != iTaskTypeToReject2 &&
            m_tasks[i] != iTaskTypeToReject3)
        {
            if (m_bools[i][iCarIndex])
            {
                tasks[iApplicable] = m_tasks[i];
                probs[iApplicable] = iProb;
                indices[iApplicable] = i;
                iApplicable++;
            }
        }
    }

    iTask = CTaskTypes::TASK_NONE;
    int index;
    if (iApplicable > 0)
    {
        decision.Set(tasks, probs, 6);
        decision.MakeDecision(iTaskTypeToSeek, iTask, index);
    }

    iFacialTask = -1;
}

bool CDecision::HasResponse() const
{
    bool bHasResponse = false;
    for (int i = 0; i < 6; i++)
    {
        if (m_tasks[i] != CTaskTypes::TASK_NONE)
        {
            bHasResponse = true;
            break;
        }
    }
    return bHasResponse;
}

void CDecisionSimple::SetDefault()
{
    int tasks[6];
    uint8 probs[6];
    for (int i = 0; i < 6; i++)
    {
        tasks[i] = CTaskTypes::TASK_NONE;
        probs[i] = 0;
    }
    probs[0] = 1;
    Set(tasks, probs, 6);
}

void CDecisionSimple::Set(int *pTasks, uint8 *pProbs, const int iSize)
{
    m_iSize = iSize;

    float fSum = 0.0f;
    int i;
    for (i = 0; i < m_iSize; i++)
    {
        m_tasks[i] = (CTaskTypes::eTaskType)pTasks[i];
        fSum += pProbs[i];
        m_probs[i] = fSum;
    }

    for (i = 0; i < m_iSize; i++)
        m_probs[i] *= 1.0f / fSum;
}

void CDecisionSimple::MakeDecision(const int iTaskTypeToSeek, int16 &iTaskType, int &index) const
{
    iTaskType = CTaskTypes::TASK_NONE;
    index = -1;

    if (iTaskTypeToSeek != -1)
    {
        for (int i = 0; i < m_iSize; i++)
        {
            if (m_tasks[i] == iTaskTypeToSeek)
            {
                iTaskType = iTaskTypeToSeek;
                index = i;
                break;
            }
        }
    }

    if (iTaskType == CTaskTypes::TASK_NONE)
    {
        const float fRandom = CGeneral::GetRandomNumberInRange(0.0f, 1.0f);
        for (int i = 0; i < m_iSize; i++)
        {
            if (fRandom <= m_probs[i])
            {
                iTaskType = m_tasks[i];
                index = i;
                break;
            }
        }
    }
}

void CDecisionMakerTypes::LoadEventIndices()
{
    LoadEventIndices(m_eventIndices, "PedEvent.txt");
}

void CDecisionMakerTypes::MakeDecision(const CPed &ped, const int iEventType, const int iEventSourceType,
                                       const bool bInVehicle, const int iTaskToAvoid1, const int iTaskToAvoid2,
                                       const int iTaskToAvoid3, const int iTaskToSeek,
                                       const bool bUseInGroupDecisionMaker, int16 &iTaskType,
                                       int16 &iFacialTaskType) const
{
    int iDecisionMakerType = bUseInGroupDecisionMaker ? ped.GetPedIntelligence()->m_iDecisionMakerTypeInGroup
                                                      : ped.GetPedIntelligence()->GetPedDecisionMakerType();

    const int index = m_eventIndices[iEventType];

    iTaskType = CTaskTypes::TASK_NONE;
    iFacialTaskType = -1;

    if (iDecisionMakerType == -2)
    {
        const CDecisionMaker &decisionMaker = m_defaultPlayerPedDecisionMaker;
        decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                   iTaskToSeek, iTaskType, iFacialTaskType);
    }
    else if (iDecisionMakerType == -1)
    {
        if (ped.GetCharCreatedBy() == MISSION_CHAR)
        {
            const CDecisionMaker &decisionMaker = m_defaultMissionPedDecisionMaker;
            decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                       iTaskToSeek, iTaskType, iFacialTaskType);
        }
        else
        {
            const CDecisionMaker &decisionMaker = m_defaultRandomPedDecisionMaker;
            decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                       iTaskToSeek, iTaskType, iFacialTaskType);
        }
    }
    else
    {
        m_decisionMakers[iDecisionMakerType].MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1,
                                                          iTaskToAvoid2, iTaskToAvoid3, iTaskToSeek, iTaskType,
                                                          iFacialTaskType);
    }
}

int CDecisionMakerTypes::MakeDecision(const CPedGroup &pedGroup, const int iEventType, const int iEventSourceType,
                                      const bool bInVehicle, const int iTaskToAvoid1, const int iTaskToAvoid2,
                                      const int iTaskToAvoid3, const int iTaskToSeek) const
{
    const int iDecisionMakerType = pedGroup.m_intelligence.GetGroupDecisionMakerType();
    const int index = m_eventIndices[iEventType];

    int16 iTask = CTaskTypes::TASK_NONE;
    int16 iFacialTask = -1;

    if (iDecisionMakerType == -1)
    {
        if (pedGroup.GetGroupCreatedBy() == 1)
        {
            const CDecisionMaker &decisionMaker = m_defaultMissionPedGroupDecisionMaker;
            decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                       iTaskToSeek, iTask, iFacialTask);
        }
        else
        {
            const CDecisionMaker &decisionMaker = m_defaultRandomPedGroupDecisionMaker;
            decisionMaker.MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1, iTaskToAvoid2, iTaskToAvoid3,
                                       iTaskToSeek, iTask, iFacialTask);
        }
    }
    else
    {
        m_decisionMakers[iDecisionMakerType].MakeDecision(index, iEventSourceType, bInVehicle, iTaskToAvoid1,
                                                          iTaskToAvoid2, iTaskToAvoid3, iTaskToSeek, iTask,
                                                          iFacialTask);
    }

    return iTask;
}

bool CDecisionMakerTypes::HasResponse(const CPed &ped, const int *pEventTypes, const int iNoOfEventTypes) const
{
    const int iDecisionMakerType = ped.GetPedIntelligence()->GetPedDecisionMakerType();

    bool bHasResponse = false;
    int i = 0;
    while (i < iNoOfEventTypes && !bHasResponse)
    {
        const int iEventType = pEventTypes[i];
        const int index = m_eventIndices[iEventType];
        i++;

        if (iDecisionMakerType == -2)
        {
            const CDecisionMaker &decisionMaker = m_defaultPlayerPedDecisionMaker;
            bHasResponse = decisionMaker.HasResponse(index);
        }
        else if (iDecisionMakerType == -1)
        {
            if (ped.GetCharCreatedBy() == MISSION_CHAR)
            {
                const CDecisionMaker &decisionMaker = m_defaultMissionPedDecisionMaker;
                bHasResponse = decisionMaker.HasResponse(index);
            }
            else
            {
                const CDecisionMaker &decisionMaker = m_defaultRandomPedDecisionMaker;
                bHasResponse = decisionMaker.HasResponse(index);
            }
        }
        else
        {
            bHasResponse = m_decisionMakers[iDecisionMakerType].HasResponse(index);
        }
    }
    return bHasResponse;
}

int CDecisionMakerTypes::AddDecisionMaker(const CDecisionMaker &decisionMaker, const uint8 iType,
                                          const Bool8 bDecisionMakerForMission, int indexToReplace)
{
    int iDecisionMakerID = -1;
    int i;
    int StartIndex;
    int EndIndex;
    if (bDecisionMakerForMission)
    {
        StartIndex = 15;
        EndIndex = 20;
    }
    else
    {
        StartIndex = 0;
        EndIndex = 15;
    }

    for (i = StartIndex; i < EndIndex; i++)
    {
        if ((m_bIsActive[i] == false && indexToReplace == -1) || (indexToReplace > 0 && indexToReplace == i))
        {
            iDecisionMakerID = i;
            m_bIsActive[iDecisionMakerID] = true;
            m_types[iDecisionMakerID] = iType;
            m_decisionMakers[iDecisionMakerID] = decisionMaker;
            m_iNoOfDecisionMakers++;
            break;
        }
    }

    return iDecisionMakerID;
}

void CDecisionMakerTypes::RemoveDecisionMaker(const int iDecisionMakerIndex)
{
    if (m_bIsActive[iDecisionMakerIndex])
    {
        if (m_types[iDecisionMakerIndex] == 0)
        {
            CPedPool &pool = CPools::GetPedPool();
            CPed *pPed;
            int32 i = pool.GetSize();
            while (i--)
            {
                pPed = pool.GetSlot(i);
                if (pPed && pPed->GetPedIntelligence()->GetPedDecisionMakerType() == iDecisionMakerIndex)
                {
                    pPed->GetPedIntelligence()->SetPedDecisionMakerType(pPed->m_pPedStats->m_iDefaultDecisionMaker);
                }
            }
        }
        else
        {
            for (int i = 0; i < 8; i++)
            {
                if (CPedGroups::ms_activeGroups[i])
                {
                    CPedGroup &group = CPedGroups::ms_groups[i];
                    const int iGroupDecisionMakerIndex = group.m_intelligence.GetGroupDecisionMakerType();
                    if (iGroupDecisionMakerIndex == iDecisionMakerIndex)
                        group.m_intelligence.SetGroupDecisionMakerType(-1);
                }
            }
        }

        m_bIsActive[iDecisionMakerIndex] = false;
        m_types[iDecisionMakerIndex] = 0;
        m_iNoOfDecisionMakers--;
    }
}

int CDecisionMakerTypes::CopyDecisionMaker(const int index, const int iType, const Bool8 bDecisionMakerForMission)
{
    if (index == -1)
    {
        if (iType == 0)
        {
            const CDecisionMaker &dm = m_defaultMissionPedDecisionMaker;
            return AddDecisionMaker(dm, iType, bDecisionMakerForMission, -1);
        }
        else
        {
            const CDecisionMaker &dm = m_defaultMissionPedGroupDecisionMaker;
            return AddDecisionMaker(dm, iType, bDecisionMakerForMission, -1);
        }
    }
    else
    {
        const CDecisionMaker &dm = m_decisionMakers[index];
        return AddDecisionMaker(dm, iType, bDecisionMakerForMission, -1);
    }
}

void CDecisionMakerTypes::FlushDecisionMakerEventResponse(const int iDecisionMakerIndex, const int iEventType)
{
    m_decisionMakers[iDecisionMakerIndex].FlushDecision(m_eventIndices[iEventType]);
}

void CDecisionMakerTypes::AddEventResponse(const int iDecisionMakerIndex, const int iEventType, const int iTaskType,
                                           float *pProbs, int *pBools)
{
    m_decisionMakers[iDecisionMakerIndex].AddEventResponse(m_eventIndices[iEventType], iTaskType, pProbs, pBools);
}

void CDecisionMakerTypesFileLoader::GetPedDMName(const int index, char *pName)
{
    sprintf(pName, ms_ped_DM_Names[index]);
}

void CDecisionMakerTypesFileLoader::GetGrpDMName(const int index, char *pName)
{
    sprintf(pName, ms_grp_DM_Names[index]);
}

void CDecisionMakerTypesFileLoader::ReStart()
{
    for (int8 i = 10; i < 20; i++)
    {
        UnloadDecisionMaker(i);
    }
}

int CDecisionMakerTypesFileLoader::LoadDecisionMaker(const char *pFileName, const uint8 iType,
                                                     const Bool8 bDecisionMakerForMission, int indexToReplace)
{
    CDecisionMaker d;
    LoadDecisionMaker(pFileName, d);
    return CDecisionMakerTypes::GetDecisionMakerTypes()->AddDecisionMaker(d, iType, bDecisionMakerForMission,
                                                                          indexToReplace);
}

bool CDecisionMakerTypesFileLoader::LoadDecisionMaker(const char *pFileName, CDecisionMaker &decisionMaker)
{
    char line[512];

    CFileMgr::SetDir("data\\decision\\allowed\\");
    const u_native fileID = CFileMgr::OpenFile(pFileName, "r");
    CFileMgr::SetDir("");

    if (fileID)
    {
        // The file's probability columns per event source, and its facial columns
        const int iFriend = 2;
        const int iThreat = 3;
        const int iPlayer = 1;
        const int iOther = 0;

        const int iPanic = 0;
        const int iSurprise = 1;
        const int iCuriosity = 2;
        const int iAnger = 3;
        const int iHappy = 4;
        const int iSad = 5;

        // skip the header line
        CFileMgr::ReadLine(fileID, line, 512);
        while (CFileMgr::ReadLine(fileID, line, 512))
        {
            int iEventType;
            int iNumChoices;
            int tasks[6];
            float probs[6][4];
            int bools[6][2];
            float facialProbs[6][6];

            sscanf(
                line,
                "%d, %d, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, "
                "%f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, %f, "
                "%f, %f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, %f, %f, %f, %f, %f, %d, %f, %f, %f, %f, %d, %d, %f, "
                "%f, %f, %f, %f, %f \n",
                &iEventType, &iNumChoices, &tasks[0], &probs[0][iFriend], &probs[0][iThreat], &probs[0][iPlayer],
                &probs[0][iOther], &bools[0][1], &bools[0][0], &facialProbs[0][iPanic], &facialProbs[0][iSurprise],
                &facialProbs[0][iCuriosity], &facialProbs[0][iAnger], &facialProbs[0][iHappy], &facialProbs[0][iSad],
                &tasks[1], &probs[1][iFriend], &probs[1][iThreat], &probs[1][iPlayer], &probs[1][iOther], &bools[1][1],
                &bools[1][0], &facialProbs[1][iPanic], &facialProbs[1][iSurprise], &facialProbs[1][iCuriosity],
                &facialProbs[1][iAnger], &facialProbs[1][iHappy], &facialProbs[1][iSad], &tasks[2], &probs[2][iFriend],
                &probs[2][iThreat], &probs[2][iPlayer], &probs[2][iOther], &bools[2][1], &bools[2][0],
                &facialProbs[2][iPanic], &facialProbs[2][iSurprise], &facialProbs[2][iCuriosity],
                &facialProbs[2][iAnger], &facialProbs[2][iHappy], &facialProbs[2][iSad], &tasks[3], &probs[3][iFriend],
                &probs[3][iThreat], &probs[3][iPlayer], &probs[3][iOther], &bools[3][1], &bools[3][0],
                &facialProbs[3][iPanic], &facialProbs[3][iSurprise], &facialProbs[3][iCuriosity],
                &facialProbs[3][iAnger], &facialProbs[3][iHappy], &facialProbs[3][iSad], &tasks[4], &probs[4][iFriend],
                &probs[4][iThreat], &probs[4][iPlayer], &probs[4][iOther], &bools[4][1], &bools[4][0],
                &facialProbs[4][iPanic], &facialProbs[4][iSurprise], &facialProbs[4][iCuriosity],
                &facialProbs[4][iAnger], &facialProbs[4][iHappy], &facialProbs[4][iSad], &tasks[5], &probs[5][iFriend],
                &probs[5][iThreat], &probs[5][iPlayer], &probs[5][iOther], &bools[5][1], &bools[5][0],
                &facialProbs[5][iPanic], &facialProbs[5][iSurprise], &facialProbs[5][iCuriosity],
                &facialProbs[5][iAnger], &facialProbs[5][iHappy], &facialProbs[5][iSad]);

            CDecision decision;
            decision.Set(tasks, probs, bools, facialProbs);

            decisionMaker.AddDecision(CDecisionMakerTypes::GetDecisionMakerTypes()->GetEventIndex(iEventType),
                                      decision);
        }

        CFileMgr::CloseFile(fileID);
        return true;
    }

    return false;
}

void CDecisionMakerTypesFileLoader::UnloadDecisionMaker(const int iDecisionMakerIndex)
{
    CDecisionMakerTypes::GetDecisionMakerTypes()->RemoveDecisionMaker(iDecisionMakerIndex);
}

inline CMentalState::CMentalState()
    : m_iAngerAtPlayer(0),
      m_bInCarLastTime(false)
{
    m_angerTimer.Set(CTimer::GetTimeInMilliseconds(), 0);
}

void CMentalState::Process(const CPed &ped)
{
    m_iHealth = (uint16)ped.m_nHealth;

    if (ped.m_nPedFlags.bInVehicle && ped.m_pMyVehicle)
        m_iCarHealth = (uint16)ped.m_pMyVehicle->m_nHealth;

    if (!ped.m_nPedFlags.bInVehicle)
    {
        if (m_iLastHealth >= 50)
        {
            if (m_iHealth < 10)
            {
                CEventHealthReallyLow event;
                ped.GetPedIntelligence()->AddEvent(event, false);
            }
            else if (m_iHealth < 50)
            {
                CEventHealthLow event;
                ped.GetPedIntelligence()->AddEvent(event, false);
            }
        }
        else if (m_iLastHealth >= 10 && m_iHealth < 10)
        {
            CEventHealthReallyLow event;
            ped.GetPedIntelligence()->AddEvent(event, false);
        }
    }
    else
    {
        if (m_iLastCarHealth >= 600)
        {
            if (m_iCarHealth < 300)
            {
                CEventHealthReallyLow event;
                ped.GetPedIntelligence()->AddEvent(event, false);
            }
            else if (m_iCarHealth < 600)
            {
                CEventHealthLow event;
                ped.GetPedIntelligence()->AddEvent(event, false);
            }
        }
        else if (m_iLastCarHealth >= 300 && m_iCarHealth < 300)
        {
            CEventHealthReallyLow event;
            ped.GetPedIntelligence()->AddEvent(event, false);
        }
    }

    if (m_iLastAngerAtPlayer <= 3)
    {
        if (m_iAngerAtPlayer >= 7)
        {
            CEventHighAngerAtPlayer event;
            ped.GetPedIntelligence()->AddEvent(event, false);
        }
        else if (m_iAngerAtPlayer >= 4)
        {
            CEventLowAngerAtPlayer event;
            ped.GetPedIntelligence()->AddEvent(event, false);
        }
    }
    else if (m_iLastAngerAtPlayer <= 6)
    {
        if (m_iAngerAtPlayer >= 7)
        {
            CEventHighAngerAtPlayer event;
            ped.GetPedIntelligence()->AddEvent(event, false);
        }
    }

    m_iLastHealth = m_iHealth;
    m_iLastCarHealth = m_iCarHealth;
    m_iLastAngerAtPlayer = m_iAngerAtPlayer;
}

// NONMATCHING: only the player's fHitSpeed if/else chain differs (ratio 0.965 in idiff): clang sinks the three
// DotProducts' common z term (load, fmul, fadd) into the 0.1f compare block, the original keeps three separate
// blocks (and folds the -1.0f * GetRight() negation into vsub). Comparing in each branch instead (three
// KillPedWithCar calls, tail-merged) gets 0.996 but contradicts the line table (one compare at 3360, the clamp
// at 3306 sunk to a single call).
void CCollisionEventScanner::ScanForCollisionEvents(CPed &ped, CEventGroup *pEventGroup)
{
    if (ped.GetDamageEntity() && ped.GetDamageImpulseMagnitude() != 0.0f)
    {
        const int iMoveState = ped.GetPedIntelligence()->GetMoveStateFromGoToTask();
        switch (ped.GetDamageEntity()->GetType())
        {
        case ENTITY_TYPE_VEHICLE:
            if (!m_bAlreadyHitByCar)
            {
                CVehicle *pVehicle = (CVehicle *)ped.GetDamageEntity();
                float fVehicleSpeedSqr = pVehicle->m_vecMoveSpeed.MagnitudeSqr();
                float fMinVel = ms_fMinVelToDamagePedSqr;
                if (pVehicle->GetVehicleType() == VEHICLE_TYPE_TRAILER)
                    fMinVel = ms_fTrailerMinVelToDamagePedSqr;

                if (pVehicle->GetVehicleType() == VEHICLE_TYPE_TRAIN && pVehicle->m_nPhysicalFlags.bInfiniteMass &&
                    ped.GetIsStuck() && ped.GetIsStanding() && !ped.m_pGroundPhysical && fVehicleSpeedSqr > 0.0001f)
                {
                    ped.KillPedWithCar(pVehicle, 15.0f, false);
                }

                if (fVehicleSpeedSqr > fMinVel)
                {
                    float fImpMag = ped.GetDamageImpulseMagnitude();
                    if (ped.GetIsStanding())
                    {
                        float fPedVelAlongCol = DotProduct(CVector2D(ped.m_vecDamageNormal), ped.m_vecCurrentVelocity);
                        if (fPedVelAlongCol < 0.0f)
                            fImpMag = CMaths::Max(fImpMag + fPedVelAlongCol * ped.m_fMass, 0.0f);
                    }

                    if (ped.IsPlayer())
                    {
                        if (fImpMag > 20.0f)
                            fImpMag = 20.0f;

                        float fVehicleHeading = pVehicle->GetHeading();
                        CVector bBoxVMin = pVehicle->GetColModel().GetBoundBoxMin();
                        CVector bBoxVMax = pVehicle->GetColModel().GetBoundBoxMax();
                        CVector bBoxCentre = (bBoxVMin + bBoxVMax) / 2.0f;
                        bBoxCentre = pVehicle->GetMatrix() * bBoxCentre;
                        bBoxCentre = bBoxCentre - ped.GetPosition();

                        float theta = CMaths::ATan2(-bBoxCentre.x, bBoxCentre.y);
                        float theta2 = CGeneral::LimitRadianAngle(fVehicleHeading - theta);
                        float cornerAngle = CMaths::ATan2(bBoxVMax.x - bBoxVMin.x, bBoxVMax.y - bBoxVMin.y);

                        CVector vecHitOffset = ped.GetPosition() - pVehicle->GetPosition();
                        vecHitOffset.Normalise();
                        float fHitSpeed;
                        if (CMaths::Abs(theta2) < cornerAngle || CMaths::Abs(theta2) > PI - cornerAngle)
                            fHitSpeed = DotProduct(vecHitOffset, pVehicle->m_vecMoveSpeed);
                        else if (theta2 > 0.0f)
                            fHitSpeed = DotProduct(-1.0f * pVehicle->GetMatrix().GetRight(), pVehicle->m_vecMoveSpeed);
                        else
                            fHitSpeed = DotProduct(pVehicle->GetMatrix().GetRight(), pVehicle->m_vecMoveSpeed);

                        if (fHitSpeed > 0.1f)
                            ped.KillPedWithCar(pVehicle, fImpMag, false);
                    }
                    else if (!ped.m_pAttachToEntity || ped.m_pAttachToEntity->GetType() != ENTITY_TYPE_VEHICLE)
                    {
                        ped.KillPedWithCar(pVehicle, ped.GetDamageImpulseMagnitude(), false);
                    }
                    else
                    {
                        const int iPedHitDir = CPedGeometryAnalyser::ComputePedHitSide(ped, *pVehicle);
                        CPedDamageResponseCalculator damageResponseCalculator(
                            pVehicle, ped.GetDamageImpulseMagnitude(), WEAPONTYPE_RAMMEDBYCAR, PED_SPHERE_CHEST, false);
                        CEventDamage event(pVehicle, CTimer::GetTimeInMilliseconds(), WEAPONTYPE_RAMMEDBYCAR,
                                           PED_SPHERE_CHEST, iPedHitDir, false, ped.m_nPedFlags.bInVehicle);
                        if (event.AffectsPed(&ped))
                            damageResponseCalculator.ComputeDamageResponse(&ped, event.GetDamageResponseData(), true);
                    }
                }
                else if (!ped.m_pAttachToEntity || ped.m_pAttachToEntity->GetType() != ENTITY_TYPE_VEHICLE)
                {
                    if (!ped.IsPlayer())
                    {
                        CEventVehicleCollision event(ped.m_nDamagedPieceType, ped.GetDamageImpulseMagnitude(),
                                                     (CVehicle *)ped.GetDamageEntity(), ped.m_vecDamageNormal,
                                                     ped.m_vecDamagePos,
                                                     ped.GetPedIntelligence()->GetMoveStateFromGoToTask());
                        pEventGroup->Add(event, false);
                    }
                }
                else
                {
                    const int iPedHitDir = CPedGeometryAnalyser::ComputePedHitSide(ped, *pVehicle);
                    CPedDamageResponseCalculator damageResponseCalculator(
                        pVehicle, ped.GetDamageImpulseMagnitude(), WEAPONTYPE_RAMMEDBYCAR, PED_SPHERE_CHEST, false);
                    CEventDamage event(pVehicle, CTimer::GetTimeInMilliseconds(), WEAPONTYPE_RAMMEDBYCAR,
                                       PED_SPHERE_CHEST, iPedHitDir, false, ped.m_nPedFlags.bInVehicle);
                    if (event.AffectsPed(&ped))
                        damageResponseCalculator.ComputeDamageResponse(&ped, event.GetDamageResponseData(), true);
                }
            }
            break;
        case ENTITY_TYPE_PED:
        {
            CPed *pOtherPed = (CPed *)ped.GetDamageEntity();
            const int iOtherPedMoveState = pOtherPed->GetPedIntelligence()->GetMoveStateFromGoToTask();
            if (ped.IsPlayer())
            {
                CEventPlayerCollisionWithPed event(ped.m_nDamagedPieceType, ped.GetDamageImpulseMagnitude(),
                                                   (CPed *)ped.GetDamageEntity(), ped.m_vecDamageNormal,
                                                   ped.m_vecDamagePos, iMoveState, iOtherPedMoveState);
                pEventGroup->Add(event, false);
                pOtherPed->Say(28, 0, 1.0f, false, false, false);
            }
            else if (pOtherPed->IsPlayer())
            {
                CEventPedCollisionWithPlayer event(ped.m_nDamagedPieceType, ped.GetDamageImpulseMagnitude(),
                                                   (CPed *)ped.GetDamageEntity(), ped.m_vecDamageNormal,
                                                   ped.m_vecDamagePos, iMoveState, iOtherPedMoveState);
                pEventGroup->Add(event, false);
                ped.GetPedIntelligence()->IncrementAngerAtPlayer(1);
                ped.Say(28, 0, 1.0f, false, false, false);
                const int32 nAcquaintanceBitField = ped.m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_HATE);
                if (CPedType::GetPedFlag(pOtherPed->GetPedType()) & nAcquaintanceBitField)
                {
                    CEventAcquaintancePedHate eventHate(pOtherPed);
                    pEventGroup->Add(eventHate, false);
                }
            }
            else
            {
                CEventPedCollisionWithPed event(ped.m_nDamagedPieceType, ped.GetDamageImpulseMagnitude(),
                                                (CPed *)ped.GetDamageEntity(), ped.m_vecDamageNormal,
                                                ped.m_vecDamagePos, iMoveState, iOtherPedMoveState);
                pEventGroup->Add(event, false);
            }

            if (!pOtherPed->GetDamageEntity())
            {
                CVector vOtherNorm = ped.m_vecDamageNormal;
                vOtherNorm *= -1.0f;
                if (pOtherPed->IsPlayer())
                {
                    CEventPlayerCollisionWithPed event(ped.m_nDamagedPieceType, ped.GetDamageImpulseMagnitude(), &ped,
                                                       vOtherNorm, ped.m_vecDamagePos, iMoveState, iOtherPedMoveState);
                    pOtherPed->GetPedIntelligence()->AddEvent(event, false);
                }
                else if (ped.IsPlayer())
                {
                    CEventPedCollisionWithPlayer event(ped.m_nDamagedPieceType, ped.GetDamageImpulseMagnitude(), &ped,
                                                       vOtherNorm, ped.m_vecDamagePos, iMoveState, iOtherPedMoveState);
                    pOtherPed->GetPedIntelligence()->AddEvent(event, false);
                    pOtherPed->GetPedIntelligence()->IncrementAngerAtPlayer(1);
                    const int32 nAcquaintanceBitField =
                        pOtherPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_HATE);
                    if (CPedType::GetPedFlag(ped.GetPedType()) & nAcquaintanceBitField)
                    {
                        CEventAcquaintancePedHate eventHate(&ped);
                        pOtherPed->GetPedIntelligence()->AddEvent(eventHate, false);
                    }
                }
                else
                {
                    CEventPedCollisionWithPed event(ped.m_nDamagedPieceType, ped.GetDamageImpulseMagnitude(), &ped,
                                                    vOtherNorm, ped.m_vecDamagePos, iMoveState, iOtherPedMoveState);
                    pOtherPed->GetPedIntelligence()->AddEvent(event, false);
                }
            }
            break;
        }
        case ENTITY_TYPE_OBJECT:
        {
            CObject *pDamageObj = (CObject *)ped.GetDamageEntity();
            float fTempDamageImpuse = ped.GetDamageImpulseMagnitude();
            if (ped.GetIsStanding() && !pDamageObj->GetIsStatic())
            {
                float fPedVelAlongCol = DotProduct(CVector2D(ped.m_vecDamageNormal), ped.m_vecCurrentVelocity);
                if (fPedVelAlongCol < 0.0f)
                    fTempDamageImpuse = CMaths::Max(fTempDamageImpuse + fPedVelAlongCol * ped.m_fMass, 0.0f);
            }

            static const float PED_OBJECT_COLLISION_DAMAGE_THRESHOLD = 1.0f;
            static const float PLAYER_OBJECT_COLLISION_DAMAGE_THRESHOLD = 2.0f;
            float fCollisionDamageThreshold = PED_OBJECT_COLLISION_DAMAGE_THRESHOLD;
            if (ped.GetPlayerData())
                fCollisionDamageThreshold = PLAYER_OBJECT_COLLISION_DAMAGE_THRESHOLD;

            if (fTempDamageImpuse > fCollisionDamageThreshold && !pDamageObj->GetIsStatic() && ped.GetIsStanding() &&
                pDamageObj != ped.m_pEntityStandingOn &&
                !(pDamageObj->m_pAttachToEntity && pDamageObj == pDamageObj->m_pAttachToEntity))
            {
                static const float OBJECT_COLLISION_DAMAGE_MULTIPLIER = 10.0f;
                fTempDamageImpuse *= OBJECT_COLLISION_DAMAGE_MULTIPLIER / fCollisionDamageThreshold;

                int32 dir = ped.GetLocalDirection(-CVector2D::ConvertTo2D(ped.m_vecDamageNormal));
                CWeapon::GenerateDamageEvent(&ped, ped.GetDamageEntity(), WEAPONTYPE_FALL, (int32)fTempDamageImpuse,
                                             PED_SPHERE_CHEST, dir);
                ped.m_pNOCollisionVehicle = ped.GetDamageEntity();
            }
            else
            {
                CEventObjectCollision event(ped.m_nDamagedPieceType, ped.GetDamageImpulseMagnitude(), pDamageObj,
                                            ped.m_vecDamageNormal, ped.m_vecDamagePos, iMoveState);
                pEventGroup->Add(event, false);
            }
            break;
        }
        case ENTITY_TYPE_BUILDING:
        {
            CEventBuildingCollision event(ped.m_nDamagedPieceType, ped.GetDamageImpulseMagnitude(),
                                          (CBuilding *)ped.GetDamageEntity(), ped.m_vecDamageNormal, ped.m_vecDamagePos,
                                          iMoveState);
            pEventGroup->Add(event, false);
            break;
        }
        }

        if (ped.GetPlayerData() &&
            (ped.GetDamageEntity()->GetIsTypeObject() || ped.GetDamageEntity()->GetIsTypeBuilding()) &&
            ped.GetPlayerData()->m_pClothes->GetIsWearingBalaclava())
        {
            static const float PLAYER_BUMP_SOUND_THRESHOLD_MED = 3.0f;
            static const float PLAYER_BUMP_SOUND_THRESHOLD_LOW = 1.0f;
            static const float PLAYER_DOOR_SOUND_THRESHOLD = 0.04f;
            static uint32 nLastBumpSoundEvent = 0;
            static uint32 nLastDoorSoundEvent = 0;

            float vol = 0.0f;
            if (ped.GetDamageEntity()->GetIsPhysical() &&
                ((CPhysical *)ped.GetDamageEntity())->m_nPhysicalFlags.bDoorPhysics)
            {
                if (CMaths::Abs(((CPhysical *)ped.GetDamageEntity())->m_vecTurnSpeed.z) > PLAYER_DOOR_SOUND_THRESHOLD &&
                    CTimer::GetTimeInMilliseconds() > nLastDoorSoundEvent + 2000)
                {
                    nLastDoorSoundEvent = CTimer::GetTimeInMilliseconds();
                    vol = 40.0f;
                }
            }
            else if (ped.GetDamageImpulseMagnitude() > PLAYER_BUMP_SOUND_THRESHOLD_LOW &&
                     CTimer::GetTimeInMilliseconds() > nLastBumpSoundEvent + 1000)
            {
                if (ped.GetDamageImpulseMagnitude() > PLAYER_BUMP_SOUND_THRESHOLD_MED)
                    vol = 40.0f;
                else
                    vol = 30.0f;
                nLastBumpSoundEvent = CTimer::GetTimeInMilliseconds();
            }

            if (vol > 0.0f)
            {
                CEventSoundQuiet eventNoise(&ped, vol, -1, CVector(0.0f, 0.0f, 0.0f));
                GetEventGlobalGroup()->Add(eventNoise, false);
            }
        }
    }
    m_bAlreadyHitByCar = false;
}
CEventScanner::CEventScanner()
    : m_acquaintanceScanner(true, false, false)
{
    m_startTime = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(0, 3000);
}

CEventScanner::~CEventScanner()
{
}

void CEventScanner::ScanForEventsNow(const CPed &ped, const int iScanType)
{
    CPedIntelligence *pPedIntelligence = ped.GetPedIntelligence();

    if (iScanType == 0)
    {
        m_vehicleCollisionScanner.ResetTimer();
        m_vehicleCollisionScanner.ScanForVehiclePotentialCollisionEvents(ped, pPedIntelligence->GetNearbyVehicles(),
                                                                         16);
    }
}

void CEventScanner::ScanForEvents(CPed &ped)
{
    if (CTimer::GetTimeInMilliseconds() > (uint32)m_startTime)
    {
        CPedIntelligence &pedIntelligence = *ped.GetPedIntelligence();

        m_vehicleCollisionScanner.ScanForVehiclePotentialCollisionEvents(ped, pedIntelligence.GetNearbyVehicles(), 16);

        {
            CPedPotentialCollisionScanner scanner;
            scanner.ScanForPedPotentialCollisionEvents(ped, pedIntelligence.GetClosestPedInRange());
        }

        m_objectCollisionScanner.ScanForObjectPotentialCollisionEvents(ped);

        m_acquaintanceScanner.ScanForPedAcquaintanceEvents(ped, pedIntelligence.GetNearbyPeds(), 16);

        m_attractorScanner.ScanForAttractorsInRange(ped);

        m_fireScanner.ScanForNearbyFires(ped);

        {
            CMentalState &mentalState = pedIntelligence.GetMentalState();
            mentalState.Process(ped);
        }

        if (!ped.GetIsStanding() && (ped.m_nPedFlags.bIsInTheAir || CPedGeometryAnalyser::IsInAir(ped)))
        {
            CEventInAir event;
            pedIntelligence.AddEvent(event, false);
        }
        else if (ped.m_nPedFlags.bIsInTheAir &&
                 (!pedIntelligence.GetCurrentEvent() ||
                  pedIntelligence.GetCurrentEvent()->GetEventType() != CEventTypes::EVENT_IN_AIR))
        {
            ped.m_nPedFlags.bIsInTheAir = false;
        }

        if (ped.m_pFire)
        {
            CEventOnFire event;
            CTask *pCurrentTask;
            if (!ped.IsPlayer() && (pCurrentTask = pedIntelligence.GetTaskActiveSimplest()) != NULL &&
                !pCurrentTask->MakeAbortable(&ped, ABORT_PRIORITY_URGENT, &event))
            {
                CWeapon::GenerateDamageEvent(&ped, ped.m_pFire->m_pEntityStartedFire, WEAPONTYPE_FLAMETHROWER, 5,
                                             PED_SPHERE_CHEST, 0);
            }
            else
            {
                pedIntelligence.AddEvent(event, false);
            }
        }

        m_sexyPedScanner.ScanForSexyPedEvents(ped, pedIntelligence.GetNearbyPeds(), 16);

        {
            CPed *pTargetPed;
            CTask *pTaskActive = ped.GetPedIntelligence()->FindTaskByType(CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT);
            if (pTaskActive)
            {
                pTargetPed = ((CTaskComplexKillPedOnFoot *)pTaskActive)->GetTargetPed();
                if (pTargetPed && pTargetPed->m_pEntityStandingOn && ped.m_pEntityStandingOn &&
                    pTargetPed->m_pEntityStandingOn->GetAreaCode() != ped.m_pEntityStandingOn->GetAreaCode())
                {
                    CEventAreaCodes event(pTargetPed);
                    ped.GetPedIntelligence()->AddEvent(event, false);
                }
            }
        }

        if (ped.m_pEntityStandingOn)
        {
            const int iModelIndex = ped.m_pEntityStandingOn->GetModelIndex();
            if (iModelIndex == MI_ESCALATORSTEP || iModelIndex == MI_ESCALATORSTEP8)
            {
                CEventEscalator event;
                ped.GetPedIntelligence()->AddEvent(event, false);
            }
        }

        if (ped.m_nPedFlags.bInVehicle && ped.m_pMyVehicle &&
            ped.m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BOAT && !ped.IsPlayer() &&
            FindPlayerPed(-1)->m_pEntityStandingOn == ped.m_pMyVehicle)
        {
            CEventPedEnteredMyVehicle event(FindPlayerPed(-1), ped.m_pMyVehicle, 10);
            event.SetResponseTaskType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR_AND_FLEE);
            ped.GetPedIntelligence()->AddEvent(event, false);
        }

        if (ped.m_nHealth <= 0.0f && ped.IsAlive() == true)
        {
            if (CTimer::GetTimeInMilliseconds() > m_sDeadPedWalkingTimer)
            {
                CEventDamage testEventDam(NULL, 0, WEAPONTYPE_UNIDENTIFIED, PED_SPHERE_CHEST, 0, false, false);
                if (!ped.GetPedIntelligence()->HasEventOfType(&testEventDam))
                {
                    CWeapon::GenerateDamageEvent(&ped, NULL, WEAPONTYPE_FALL, 10, PED_SPHERE_CHEST, 0);
                    m_sDeadPedWalkingTimer = CTimer::GetTimeInMilliseconds() + 2000;
                }
            }
        }
    }
}

void CEventScanner::Clear()
{
    m_attractorScanner.Clear();
}

CPedIntelligence::CPedIntelligence(CPed *pPed)
    : m_pPed(pPed),
      m_taskManager(pPed),
      m_eventHandler(pPed),
      m_eventGroup(pPed),
      m_iDecisionMakerType(-1),
      m_iDecisionMakerTypeInGroup(-1),
      m_fHearingRange(ms_fSenseRange),
      m_fSeeingRange(ms_fSenseRange),
      m_iMaxNumFriendsToInform(3),
      m_fMaxInformFriendDistance(ms_fSenseRange),
      m_fFollowNodeThresholdDistance(30.0f),
      m_iNextEventResponseSequence(-1),
      m_iHighestPriorityEventType(0),
      m_iHighestPriorityEventPriority(0),
      m_iStaticCounter(0),
      m_iNumFramesWithoutCollision(0)
{
    if (pPed->GetPedType() >= PEDTYPE_GANG1 && pPed->GetPedType() <= PEDTYPE_GANG10)
    {
        m_fHearingRange = 40.0f;
        m_fSeeingRange = 40.0f;
    }

    for (int i = 0; i < 3; i++)
        m_pInterestingEntities[i] = NULL;
}

CPedIntelligence::~CPedIntelligence()
{
    GetPlayerRelationshipRecorder()->ClearRelationshipWithPlayer(m_pPed);
}

void CPedIntelligence::SetPedDecisionMakerType(const int iType)
{
    if (m_iDecisionMakerType == 0)
    {
        m_iDecisionMakerTypeInGroup = iType;
    }
    else
    {
        if (iType == 0)
            m_iDecisionMakerTypeInGroup = m_iDecisionMakerType;
        m_iDecisionMakerType = iType;
    }

    if (m_iDecisionMakerType == 7)
        SetInformRespectedFriends(5.0f, 15);
}

void CPedIntelligence::SetPedDecisionMakerTypeInGroup(const int iType)
{
    m_iDecisionMakerTypeInGroup = iType;
}

void CPedIntelligence::RestorePedDecisionMakerType()
{
    if (m_iDecisionMakerType == 0)
        m_iDecisionMakerType = m_iDecisionMakerTypeInGroup;
}

void CPedIntelligence::SetHearingRange(const float fRange)
{
    m_fHearingRange = fRange;
}

void CPedIntelligence::SetSeeingRange(const float fRange)
{
    m_fSeeingRange = fRange;
}

bool CPedIntelligence::IsInHearingRange(const CVector &vTarget) const
{
    const CVector vDiff = vTarget - m_pPed->GetPosition();
    return vDiff.MagnitudeSqr() < m_fHearingRange * m_fHearingRange;
}

bool CPedIntelligence::IsInSeeingRange(const CVector &vTarget) const
{
    const CVector vDiff = vTarget - m_pPed->GetPosition();
    if (vDiff.MagnitudeSqr() < m_fSeeingRange * m_fSeeingRange)
        return DotProduct(vDiff, m_pPed->GetMatrix().GetForward()) > 0.0f;
    return false;
}

bool CPedIntelligence::IsInSeeingRange(CEntity *entity) const
{
    CVector vTarget = entity->GetPosition();
    CVector vDiff;
    vDiff.FromSubtract(vTarget, m_pPed->GetPosition());
    const float r2 = entity->GetBoundRadius();
    if (vDiff.MagnitudeSqr() - r2 * r2 > m_fSeeingRange * m_fSeeingRange)
        return false;

    vTarget += m_pPed->GetMatrix().GetForward() * r2;
    vDiff.FromSubtract(vTarget, m_pPed->GetPosition());
    return DotProduct(vDiff, m_pPed->GetMatrix().GetForward()) > 0.0f;
}

bool CPedIntelligence::FindRespectedFriendInInformRange()
{
    bool bFoundFriendInRange = false;
    const int32 nRespected = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_RESPECT);
    int i = 0;
    const int N = 16;
    CEntity **ppNearbyPeds = GetNearbyPeds();
    while (!bFoundFriendInRange && i < N && i < m_iMaxNumFriendsToInform)
    {
        CPed *pNextPed = (CPed *)ppNearbyPeds[i];
        i++;
        if (pNextPed)
        {
            if (nRespected & CPedType::GetPedFlag(pNextPed->GetPedType()))
            {
                CVector vDiff;
                vDiff.FromSubtract(m_pPed->GetPosition(), pNextPed->GetPosition());
                const float f2 = vDiff.MagnitudeSqr();
                if (f2 < (m_fMaxInformFriendDistance * m_fMaxInformFriendDistance))
                {
                    bFoundFriendInRange = true;
                    break;
                }
            }
        }
    }
    return bFoundFriendInRange;
}

float CPedIntelligence::CanSeeEntityWithLights(const CEntity *pTargetEnt, bool bHasSeenEnt) const
{
    if (!pTargetEnt->GetIsTypePed() || !((CPed *)pTargetEnt)->IsPlayer())
        return LIGHT_AI_LEVEL_MAX;

    float fLightLevel = ((CPhysical *)pTargetEnt)->GetLightingTotal();
    if (fLightLevel > LIGHT_AI_LEVEL_MAX)
        return LIGHT_AI_LEVEL_MAX;

    float fDist = (pTargetEnt->GetPosition() - m_pPed->GetPosition()).Magnitude() - 0.7f;

    fLightLevel = fLightLevel * fLightLevel - LIGHT_AI_LEVEL_MAX * LIGHT_AI_LEVEL_MAX * (fDist / LIGHT_AI_SCALE_RANGE);
    if (fLightLevel > 0.0f)
        return fLightLevel;

    fLightLevel = fLightLevel * fLightLevel - LIGHT_AI_LEVEL_MAX * LIGHT_AI_LEVEL_MAX * (fDist / LIGHT_AI_SCALE_RANGE2);
    if (fLightLevel > 0.0f)
        return -fLightLevel;

    return 0.0f;
}

bool CPedIntelligence::IsRespondingToEvent(const int iEventType) const
{
    return m_eventHandler.IsRespondingToEvent(iEventType);
}

void CPedIntelligence::AddTaskPhysResponse(CTask *pTask, const bool bForce)
{
    m_taskManager.SetTask(pTask, TASK_PRIMARY_PHYSICAL_RESPONSE, bForce);
}

void CPedIntelligence::AddTaskEventResponseTemp(CTask *pTask, const bool bForce)
{
    m_taskManager.SetTask(pTask, TASK_PRIMARY_EVENT_RESPONSE_TEMP, bForce);
}

void CPedIntelligence::AddTaskEventResponseNonTemp(CTask *pTask, const bool bForce)
{
    m_taskManager.SetTask(pTask, TASK_PRIMARY_EVENT_RESPONSE_NONTEMP, bForce);
}

void CPedIntelligence::AddTaskPrimaryMaybeInGroup(CTask *pTask, const bool bAcceptWhenDead)
{
    CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(m_pPed);
    if (!m_pPed->IsPlayer() && pPedGroup)
    {
        pPedGroup->GetGroupIntelligence()->SetScriptCommandTask(m_pPed, *pTask);
        delete pTask;
    }
    else
    {
        CEventScriptCommand event(TASK_PRIMARY_PRIMARY, pTask, bAcceptWhenDead);
        AddEvent(event, false);
    }
}

CTask *CPedIntelligence::FindTaskByType(const int iType) const
{
    CTask *pTask = FindTaskDefaultByType(iType);
    if (!pTask)
        pTask = FindTaskPrimaryByType(iType);
    if (!pTask)
        pTask = FindTaskEventResponseByType(iType);
    return pTask;
}

CTaskSimpleFight *CPedIntelligence::GetTaskFighting() const
{
    CTaskSimpleFight *pTask = NULL;
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK)->GetTaskType() == CTaskTypes::TASK_SIMPLE_FIGHT)
        pTask = (CTaskSimpleFight *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK);
    return pTask;
}

CTaskSimpleUseGun *CPedIntelligence::GetTaskUseGun() const
{
    CTaskSimpleUseGun *pTask = NULL;
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK)->GetTaskType() == CTaskTypes::TASK_SIMPLE_USE_GUN)
        pTask = (CTaskSimpleUseGun *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK);
    return pTask;
}

CTaskSimpleThrowProjectile *CPedIntelligence::GetTaskThrow() const
{
    CTaskSimpleThrowProjectile *pTask = NULL;
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK)->GetTaskType() == CTaskTypes::TASK_SIMPLE_THROW)
        pTask = (CTaskSimpleThrowProjectile *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_ATTACK);
    return pTask;
}

CTaskSimpleHoldEntity *CPedIntelligence::GetTaskHold(const bool bOnlyReturnSecondaryTask) const
{
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_PARTIAL_ANIM) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_PARTIAL_ANIM)->GetTaskType() ==
            CTaskTypes::TASK_SIMPLE_HOLD_ENTITY)
        return (CTaskSimpleHoldEntity *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_PARTIAL_ANIM);
    if (!bOnlyReturnSecondaryTask)
    {
        CTask *pTask = m_taskManager.GetSimplestActiveTask();
        if (pTask && (pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_PICKUP_ENTITY ||
                      pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_PUTDOWN_ENTITY))
            return (CTaskSimpleHoldEntity *)pTask;
    }
    return NULL;
}

CTaskSimpleSwim *CPedIntelligence::GetTaskSwim() const
{
    CTask *pTask = m_taskManager.GetSimplestActiveTask();
    if (!pTask || pTask->GetTaskType() != CTaskTypes::TASK_SIMPLE_SWIM)
        pTask = NULL;
    return (CTaskSimpleSwim *)pTask;
}

CTaskSimpleDuck *CPedIntelligence::GetTaskDuck(bool bSecondaryVersionOnly) const
{
    if (m_taskManager.GetTaskSecondary(TASK_SECONDARY_DUCK) &&
        m_taskManager.GetTaskSecondary(TASK_SECONDARY_DUCK)->GetTaskType() == CTaskTypes::TASK_SIMPLE_DUCK)
        return (CTaskSimpleDuck *)m_taskManager.GetTaskSecondary(TASK_SECONDARY_DUCK);
    if (!bSecondaryVersionOnly)
    {
        CTask *pTask = m_taskManager.GetSimplestActiveTask();
        if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_DUCK)
            return (CTaskSimpleDuck *)pTask;
    }
    return NULL;
}

CTaskSimpleJetPack *CPedIntelligence::GetTaskJetPack() const
{
    if (m_pPed->IsPlayer() == true)
    {
        CTask *pTask = m_taskManager.GetSimplestActiveTask();
        if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_JETPACK)
            return (CTaskSimpleJetPack *)pTask;
    }
    return NULL;
}

CTaskSimpleInAir *CPedIntelligence::GetTaskInAir() const
{
    CTask *pTask = m_taskManager.GetSimplestActiveTask();
    if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_IN_AIR)
        return (CTaskSimpleInAir *)pTask;
    return NULL;
}

CTaskSimpleClimb *CPedIntelligence::GetTaskClimb() const
{
    CTask *pTask = m_taskManager.GetSimplestActiveTask();
    if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_CLIMB)
        return (CTaskSimpleClimb *)pTask;
    return NULL;
}

bool CPedIntelligence::GetUsingParachute() const
{
    if (m_pPed->GetWeapon()->GetWeaponType() == WEAPONTYPE_PARACHUTE && !m_pPed->GetIsStanding() &&
        !m_pPed->m_nPhysicalFlags.bIsInWater)
    {
        for (CAnimBlendAssociation *pAnim =
                 RpAnimBlendClumpGetFirstAssociation((RpClump *)m_pPed->m_pRwObject, ASSOC_PARTIAL);
             pAnim; pAnim = RpAnimBlendGetNextAssociation(pAnim))
        {
            if (!strcasecmp(CAnimManager::GetAnimationBlock(pAnim->GetAnimHierarchy()->GetAnimBlock())->m_name,
                            "parachute"))
                return true;
        }
    }
    return false;
}

void CPedIntelligence::SetTaskDuckSecondary(const uint16 nTime)
{
    if (GetTaskDuck(true) && GetTaskDuck(true)->GetControlType() == DUCK_SCRIPT_CONTROLLED)
        return;

    AddTaskSecondaryDuck(new CTaskSimpleDuck(DUCK_TASK_CONTROLLED, nTime, -1));
    if (GetTaskUseGun())
        GetTaskUseGun()->ClearAnim(m_pPed);
    ((CTaskSimple *)GetTaskSecondaryDuck())->ProcessPed(m_pPed);
}

void CPedIntelligence::ClearTaskDuckSecondary()
{
    if (GetTaskSecondaryDuck())
    {
        GetTaskSecondaryDuck()->MakeAbortable(m_pPed, ABORT_PRIORITY_LEISURE, NULL);

        if (m_pPed->GetPlayerData())
            m_pPed->GetPlayerData()->m_moveBlendRatio = 0.0f;
        else
            m_pPed->SetMoveState(PEDMOVE_STILL);

        if (GetTaskUseGun())
            GetTaskUseGun()->ClearAnim(m_pPed);
    }
}

void CPedIntelligence::ClearTasks(const bool bClearMainTask, const bool bClearSecondaryTask)
{
    if (bClearMainTask == true)
    {
        if (m_pPed->m_nPedFlags.bInVehicle && m_pPed->m_pMyVehicle)
        {
            if (!m_eventGroup.HasScriptCommandOfTaskType(CTaskTypes::TASK_SIMPLE_CAR_DRIVE))
            {
                if (GetTaskDefault()->GetTaskType() == CTaskTypes::TASK_SIMPLE_CAR_DRIVE)
                {
                    CEventScriptCommand event(TASK_PRIMARY_PRIMARY,
                                              new CTaskSimpleCarDriveTimed(m_pPed->m_pMyVehicle, 0), false);
                    AddEvent(event, false);
                }
                else
                {
                    CEventScriptCommand event(TASK_PRIMARY_PRIMARY,
                                              new CTaskSimpleCarDrive(m_pPed->m_pMyVehicle, NULL, false), false);
                    AddEvent(event, false);
                }
            }
        }
        else if (!m_eventGroup.HasScriptCommandOfTaskType(CTaskTypes::TASK_SIMPLE_STAND_STILL))
        {
            CEventScriptCommand event(TASK_PRIMARY_PRIMARY, new CTaskSimpleStandStill(0, false, false, 8.0f), false);
            AddEvent(event, false);
        }

        m_eventHandler.HandleEvents();
        m_taskManager.ManageTasks();
        CPedScriptedTaskRecord::Process();
    }

    if (bClearSecondaryTask == true)
    {
        for (int i = 0; i < TASK_SECONDARY_MAX; i++)
        {
            if (i == TASK_SECONDARY_FACIAL_COMPLEX)
                continue;

            CTask *pTask = m_taskManager.GetTaskSecondary(i);
            if (pTask)
            {
                if (pTask->MakeAbortable(m_pPed, ABORT_PRIORITY_URGENT, NULL) == true)
                    m_taskManager.SetTaskSecondary(NULL, i);
                else
                    pTask->MakeAbortable(m_pPed, ABORT_PRIORITY_LEISURE, NULL);
            }
        }
    }
}

void CPedIntelligence::FlushImmediately(const bool bRestartDefaultTasks)
{
    CTask *pTask = GetTaskPrimary();
    CTask *pTaskGroup = NULL;
    if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_BE_IN_GROUP)
        pTaskGroup = pTask->Clone();

    CTask *pTaskHold = GetTaskHold(true);
    int32 objCreatedBy = -1;
    bool bVisible = false;
    if (pTaskHold && pTaskHold->GetTaskType() == CTaskTypes::TASK_SIMPLE_HOLD_ENTITY)
    {
        CTaskSimpleHoldEntity *pHoldEntityTask = (CTaskSimpleHoldEntity *)pTaskHold;
        if (pHoldEntityTask->GetEntityBeingHeld())
        {
            if (pHoldEntityTask->GetEntityBeingHeld()->GetIsTypeObject())
            {
                objCreatedBy = ((CObject *)pHoldEntityTask->GetEntityBeingHeld())->ObjectCreatedBy;
                bVisible = pHoldEntityTask->GetEntityBeingHeld()->m_nFlags.bIsVisible;
                pTaskHold = pTaskHold->Clone();
            }
            else
            {
                pTaskHold = pTaskHold->Clone();
            }
        }
        else
            pTaskHold = NULL;
    }
    else
        pTaskHold = NULL;

    CTask *pTaskFacial = GetTaskSecondaryFacialComplex();
    if (pTaskFacial && pTaskFacial->GetTaskType() == CTaskTypes::TASK_COMPLEX_FACIAL)
        pTaskFacial = pTaskFacial->Clone();
    else
        pTaskFacial = NULL;

    m_eventGroup.Flush(true);
    m_eventHandler.FlushImmediately();
    m_taskManager.FlushImmediately();

    CPedScriptedTaskRecord::Process();

    if (pTaskGroup)
    {
        CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(m_pPed);
        if (pPedGroup && !m_pPed->IsPlayer())
        {
            pPedGroup->GetGroupIntelligence()->ComputeDefaultTasks(m_pPed);
            AddTaskPrimary(pTaskGroup, false);
        }
        else
        {
            delete pTaskGroup;
        }
    }

    if (pTaskHold)
    {
        if (objCreatedBy != -1)
        {
            ((CObject *)((CTaskSimpleHoldEntity *)pTaskHold)->GetEntityBeingHeld())->ObjectCreatedBy = objCreatedBy;
            ((CTaskSimpleHoldEntity *)pTaskHold)->GetEntityBeingHeld()->m_nFlags.bIsVisible = bVisible;
        }
        AddTaskSecondaryPartialAnim(pTaskHold);
        ((CTaskSimple *)pTaskHold)->ProcessPed(m_pPed);
    }

    if (pTaskFacial)
        AddTaskSecondaryFacialComplex(pTaskFacial);

    if (bRestartDefaultTasks == true)
    {
        if (m_pPed->IsPlayer() == true)
            AddTaskDefault(new CTaskSimplePlayerOnFoot(), false);
        else if (m_pPed->GetCharCreatedBy() == MISSION_CHAR)
            AddTaskDefault(new CTaskSimpleStandStill(0, true, false, 8.0f), false);
        else
            AddTaskDefault(CTaskComplexWander::GetWanderTaskByPedType(*m_pPed), false);
    }
}

C2dEffect *CPedIntelligence::GetEffectInUse() const
{
    return m_eventScanner.m_attractorScanner.GetEffectInUse();
}

void CPedIntelligence::SetEffectInUse(C2dEffect *pEffect)
{
    m_eventScanner.m_attractorScanner.SetEffectInUse(pEffect);
}

void CPedIntelligence::ProcessFirst()
{
    g_LoadMonitor.StartTimer(ePedAI);

    ProcessStaticCounter();

    if (!m_stuckChecker.TestPedStuck(m_pPed, &m_eventGroup))
        m_collisionEventScanner.ScanForCollisionEvents(*m_pPed, &m_eventGroup);

    if (m_pPed->GetDamageImpulseMagnitude() > 0.0f && m_pPed->GetDamageEntity() &&
        !m_pPed->GetDamageEntity()->GetIsTypePed() &&
        DotProduct(m_pPed->m_vecDamageNormal, m_pPed->GetMatrix().GetForward()) < -0.5f)
    {
        m_pPed->m_nPedFlags.bPedHitWallLastFrame = true;
    }

    if (m_pPed->m_nPedFlags.bInVehicle && m_pPed->m_pMyVehicle &&
        m_pPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        ((CBike *)m_pPed->m_pMyVehicle)->m_nFixLeftHand = false;
        ((CBike *)m_pPed->m_pMyVehicle)->m_nFixRightHand = false;
    }

    m_pPed->m_nPedFlags.bMoveAnimSpeedHasBeenSetByTask = false;

    g_LoadMonitor.EndTimer(ePedAI);
}

void CPedIntelligence::Process()
{
    g_LoadMonitor.StartTimer(ePedAI);

    m_vehicleScanner.ScanForVehiclesInRange(*m_pPed);
    m_pedScanner.ScanForPedsInRange(*m_pPed);

    m_eventScanner.ScanForEvents(*m_pPed);

    m_eventHandler.HandleEvents();

    m_taskManager.ManageTasks();

    GetPlayerRelationshipRecorder()->RecordRelationshipWithPlayer(m_pPed);

    LookAtInterestingEntities();

    g_LoadMonitor.EndTimer(ePedAI);
}

void CPedIntelligence::ProcessAfterProcCol()
{
    g_LoadMonitor.StartTimer(ePedAI);

    bool bDidPositioning = false;
    CTask *pSimplestTask = m_taskManager.GetSimplestActiveTask();
    if (pSimplestTask && pSimplestTask->IsSimpleTask() == true)
    {
        bDidPositioning = ((CTaskSimple *)pSimplestTask)->SetPedPosition(m_pPed);
        if (!bDidPositioning)
        {
            pSimplestTask = m_taskManager.GetSimplestTask(TASK_PRIMARY_DEFAULT);
            if (pSimplestTask && pSimplestTask->IsSimpleTask() == true)
                bDidPositioning = ((CTaskSimple *)pSimplestTask)->SetPedPosition(m_pPed);
        }

        if (bDidPositioning == true)
        {
            m_pPed->UpdateRwMatrix();
            m_pPed->UpdateRwFrame();
        }
    }

    m_pPed->m_nPedFlags.bCalledPreRender = false;

    g_LoadMonitor.EndTimer(ePedAI);
}

void CPedIntelligence::ProcessAfterPreRender()
{
    g_LoadMonitor.StartTimer(ePedAI);

    if (GetTaskSecondaryPartialAnim() && GetTaskSecondaryPartialAnim()->IsSimpleTask() == true)
    {
        if (((CTaskSimple *)GetTaskSecondaryPartialAnim())->SetPedPosition(m_pPed) == true)
        {
            if (GetTaskSecondaryAttack())
            {
                if (GetTaskSecondaryAttack()->GetTaskType() == CTaskTypes::TASK_SIMPLE_HOLD_ENTITY)
                    ((CTaskSimple *)GetTaskSecondaryAttack())->SetPedPosition(m_pPed);
            }
        }
    }

    if (GetTaskUseGun())
        GetTaskUseGun()->SetPedPosition(m_pPed);

    CWeapon *pWeapon = m_pPed->GetWeapon();
    if (pWeapon->GetWeaponType() == WEAPONTYPE_MOLOTOV)
    {
        if (pWeapon->m_pWeaponFxSys)
        {
            RpHAnimHierarchy *pHierarchy = GetAnimHierarchyFromSkinClump((RpClump *)m_pPed->m_pRwObject);
            int32 boneId = RpHAnimIDGetIndex(pHierarchy, 24);
            RwMatrix *pPedHandMat = &RpHAnimHierarchyGetMatrixArray(pHierarchy)[boneId];

            RwV3d offsetPos = {0.05f, 0.05f, 0.14f};
            RwV3d newOffsetPos;
            RwV3dTransformPoint(&newOffsetPos, &offsetPos, pPedHandMat);

            RwMatrix fxMat = *m_pPed->GetRwMatrix();
            fxMat.pos = newOffsetPos;

            RwMatrixUpdate(&fxMat);
            pWeapon->m_pWeaponFxSys->SetMatrix(&fxMat);
        }
    }

    if (m_pPed->m_nPedFlags.bInVehicle && m_pPed->m_pMyVehicle &&
        m_pPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        ((CBike *)m_pPed->m_pMyVehicle)->FixHandsToBars(m_pPed);
    }

    g_LoadMonitor.EndTimer(ePedAI);
}

void CPedIntelligence::ProcessEventHandler()
{
    m_eventHandler.HandleEvents();
}

bool CPedIntelligence::IsFriendlyWith(const CPed &otherPed) const
{
    const int nBitFieldRespect = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_RESPECT);
    const int nBitFieldLike = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_LIKE);
    const int32 pedflag = CPedType::GetPedFlag(otherPed.GetPedType());
    return ((m_pPed->GetPedType() == otherPed.GetPedType()) || (nBitFieldRespect & pedflag) ||
            (nBitFieldLike & pedflag));
}

bool CPedIntelligence::IsThreatenedBy(const CPed &otherPed) const
{
    const int nBitFieldDislike = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_DISLIKE);
    const int nBitFieldHate = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_HATE);
    const int32 pedflag = CPedType::GetPedFlag(otherPed.GetPedType());
    return ((nBitFieldDislike | nBitFieldHate) & pedflag) != 0;
}

bool CPedIntelligence::Respects(const CPed &otherPed) const
{
    const uint32 iRespect = m_pPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_RESPECT);
    const uint32 iPedFlag = CPedType::GetPedFlag(otherPed.GetPedType());
    return (iRespect & iPedFlag) != 0;
}

CVehicle *CPedIntelligence::IsInACarOrEnteringOne()
{
    CTask *pTask = FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
    if (!pTask)
        pTask = FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
    if (pTask)
        return ((CTaskComplexEnterCar *)pTask)->GetTargetVehicle();

    pTask = FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_CAR_DRIVE);
    if (pTask)
        return ((CTaskSimpleCarDrive *)pTask)->m_pTargetVehicle;

    return NULL;
}

bool CPedIntelligence::AreFriends(const CPed &ped1, const CPed &ped2)
{
    return ped1.GetPedIntelligence()->IsFriendlyWith(ped2) || ped2.GetPedIntelligence()->IsFriendlyWith(ped1);
}

void CPedIntelligence::ProcessStaticCounter()
{
    CTask *pTaskSimplest = GetTaskActiveSimplest();
    if (pTaskSimplest && CTask::IsGoToTask(pTaskSimplest))
    {
        CTaskSimpleGoToPoint *pTaskSimpleGoToPoint = (CTaskSimpleGoToPoint *)pTaskSimplest;
        const int ePedMoveState = m_pPed->GetPedIntelligence()->GetMoveStateFromGoToTask();
        if (ePedMoveState == PEDMOVE_WALK || ePedMoveState == PEDMOVE_RUN || ePedMoveState == PEDMOVE_SPRINT)
        {
            if (m_pPed->GetDamageEntity())
            {
                if (m_iNumFramesWithoutCollision > ms_iNumCollisionFramesTolerance)
                    m_vPedPositionAtFirstCollision = m_pPed->GetPosition();
                m_iNumFramesWithoutCollision = 0;
            }
            else
            {
                m_iNumFramesWithoutCollision++;
                if (m_iNumFramesWithoutCollision == 0xffffffff)
                    m_iNumFramesWithoutCollision = ms_iNumCollisionFramesTolerance;

                if (m_iNumFramesWithoutCollision > ms_iNumCollisionFramesTolerance)
                {
                    m_iStaticCounter = 0;
                    return;
                }
            }

            {
                CVector vDiff = m_pPed->GetPosition() - m_vPedPositionAtFirstCollision;
                float fMagSqr = vDiff.MagnitudeSqr();
                if (fMagSqr < ms_iStaticCountColPosToleranceSqr)
                {
                    m_iStaticCounter++;
                }
                else
                {
                    m_iStaticCounter = 0;
                    m_vPedPositionAtFirstCollision = m_pPed->GetPosition();
                }
            }
            return;
        }
    }

    m_iNumFramesWithoutCollision++;
    if (m_iNumFramesWithoutCollision == 0xffffffff)
        m_iNumFramesWithoutCollision = ms_iNumCollisionFramesTolerance;
    m_iStaticCounter = 0;
}

bool CPedIntelligence::IsPedGoingSomewhereOnFoot() const
{
    CTask *pTask = GetTaskActiveSimplest();
    if (!pTask)
        return false;
    return CTask::IsGoToTask(pTask) != 0;
}

int CPedIntelligence::GetMoveStateFromGoToTask() const
{
    CTask *pTask = GetTaskActiveSimplest();
    if (pTask && CTask::IsGoToTask(pTask))
        return ((CTaskSimpleGoTo *)pTask)->GetMoveState();
    return PEDMOVE_STILL;
}

void CPedIntelligence::FlushIntelligence()
{
    m_taskManager.Flush();
    m_eventHandler.ResetResponse();
    m_eventHandler.ResetHistory();
    m_eventGroup.Flush(false);
    m_vehicleScanner.Clear();
    m_pedScanner.Clear();
    m_eventScanner.Clear();
}

bool CPedIntelligence::TestForStealthKill(CPed *pTargetPed, bool bAboutToDoKill)
{
    if (pTargetPed->m_nPedFlags.bInVehicle)
        return false;

    CVector vecHeadPos(0.0f, 0.0f, 0.0f);
    pTargetPed->GetBonePosition(vecHeadPos, 5, false);
    if (pTargetPed->m_nPedFlags.bIsDucking || pTargetPed->m_nHealth < 1.0f ||
        vecHeadPos.z < pTargetPed->GetPosition().z)
        return false;

    if (bAboutToDoKill)
        return true;

    if (pTargetPed->GetMoveState() > PEDMOVE_JOG)
        return false;

    CVector vecDelta = pTargetPed->GetPosition() - m_pPed->GetPosition();
    if (vecDelta.MagnitudeSqr() > STEALTH_KILL_RANGE * STEALTH_KILL_RANGE)
        return false;

    if (DotProduct(vecDelta, pTargetPed->GetMatrix().GetForward()) <= 0.0f)
        return false;

    const CTask *pTaskActive = pTargetPed->GetPedIntelligence()->GetTaskActive();
    if (pTaskActive && pTaskActive->GetTaskType() == CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT &&
        ((CTaskComplexKillPedOnFoot *)pTaskActive)->GetTargetPed() == m_pPed)
        return false;

    if (pTargetPed->GetPedIntelligence()->GetCurrentEvent() &&
        pTargetPed->GetPedIntelligence()->GetCurrentEvent()->GetSourceEntity() == m_pPed)
    {
        int32 nAcquaintanceBitField = pTargetPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_HATE);
        if (CPedType::GetPedFlag(m_pPed->GetPedType()) & nAcquaintanceBitField)
            return false;

        nAcquaintanceBitField = pTargetPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_DISLIKE);
        if (CPedType::GetPedFlag(m_pPed->GetPedType()) & nAcquaintanceBitField)
            return false;
    }

    CPedGroup *pPedGroup = CPedGroups::GetPedsGroup(pTargetPed);
    if (pPedGroup && pPedGroup->GetGroupIntelligence()->GetCurrentEvent() &&
        pPedGroup->GetGroupIntelligence()->GetCurrentEvent()->GetSourceEntity() == m_pPed)
    {
        int32 nAcquaintanceBitField = pTargetPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_HATE);
        if (CPedType::GetPedFlag(m_pPed->GetPedType()) & nAcquaintanceBitField)
            return false;

        nAcquaintanceBitField = pTargetPed->m_acquaintances.GetAcquaintances(ACQUAINTANCE_TYPE_PED_DISLIKE);
        if (CPedType::GetPedFlag(m_pPed->GetPedType()) & nAcquaintanceBitField)
            return false;
    }

    return true;
}

void CPedIntelligence::RecordEventForScript(const int iEventType, const int iEventPriority)
{
    if (iEventType != 32)
    {
        if (iEventType == 0 || iEventPriority > m_iHighestPriorityEventPriority)
        {
            m_iHighestPriorityEventType = iEventType;
            m_iHighestPriorityEventPriority = iEventPriority;
        }
    }
}

bool8 CPedIntelligence::HasInterestingEntites()
{
    for (int i = 0; i < 3; i++)
    {
        if (m_pInterestingEntities[i])
            return true;
    }
    return false;
}

bool8 CPedIntelligence::IsInterestingEntity(CEntity *pEntity)
{
    for (int i = 0; i < 3; i++)
    {
        if (m_pInterestingEntities[i] == pEntity)
            return true;
    }
    return false;
}

void CPedIntelligence::LookAtInterestingEntities()
{
    if (!m_pPed->m_nPedFlags.bDontAcceptIKLookAts && HasInterestingEntites() && !g_ikChainMan.IsLooking(m_pPed) &&
        m_pPed->GetIsOnScreen() == true)
    {
        if (CGeneral::GetRandomNumberInRange(0, 100) == 50)
        {
            int16 numNearEntities = -1;
            CEntity *pNearEntities[1024];

            int32 numValidEntities = 0;
            CEntity *validEntities[3];

            CWorld::FindObjectsInRange(m_pPed->GetPosition(), 15.0f, false, &numNearEntities, 1024, pNearEntities,
                                       false, true, true, true, false);

            for (int32 i = 0; i < numNearEntities; i++)
            {
                if (IsInterestingEntity(pNearEntities[i]))
                {
                    validEntities[numValidEntities] = pNearEntities[i];
                    numValidEntities++;
                }
            }

            if (numValidEntities)
            {
                int32 id = CGeneral::GetRandomNumberInRange(0, numValidEntities);
                int32 time = CGeneral::GetRandomNumberInRange(3000, 5000);
                CVector offsetPos(0.0f, 0.0f, 0.0f);
                g_ikChainMan.LookAt("InterestingEntities", m_pPed, validEntities[id], time, -1, &offsetPos, false,
                                    0.25f, 500, 3, false);
            }
        }
    }
}

void CPedIntelligence::AddInterestingEntity(CEntity *pEntity)
{
    for (int32 i = 2; i > 0; i--)
    {
        if (m_pInterestingEntities[i])
            m_pInterestingEntities[i]->CleanUpOldReference(&m_pInterestingEntities[i]);
        m_pInterestingEntities[i] = m_pInterestingEntities[i - 1];
        if (m_pInterestingEntities[i])
            m_pInterestingEntities[i]->RegisterReference(&m_pInterestingEntities[i]);
    }

    if (m_pInterestingEntities[0])
        m_pInterestingEntities[0]->CleanUpOldReference(&m_pInterestingEntities[0]);
    m_pInterestingEntities[0] = pEntity;
    if (pEntity)
        pEntity->RegisterReference(&m_pInterestingEntities[0]);
}

bool8 CPedIntelligence::RemoveInterestingEntity(CEntity *pEntity)
{
    int32 shift_loop;
    for (int32 i = 0; i < 3; i++)
    {
        if (m_pInterestingEntities[i] == pEntity)
        {
            for (shift_loop = i; shift_loop < 2; shift_loop++)
            {
                if (m_pInterestingEntities[shift_loop])
                    m_pInterestingEntities[shift_loop]->CleanUpOldReference(&m_pInterestingEntities[shift_loop]);
                m_pInterestingEntities[shift_loop] = m_pInterestingEntities[shift_loop + 1];
                if (m_pInterestingEntities[shift_loop])
                    m_pInterestingEntities[shift_loop]->RegisterReference(&m_pInterestingEntities[shift_loop]);
            }
            if (m_pInterestingEntities[2])
                m_pInterestingEntities[2]->CleanUpOldReference(&m_pInterestingEntities[2]);
            m_pInterestingEntities[2] = NULL;
            return true;
        }
    }
    return false;
}

void CPedIntelligence::RemoveAllInterestingEntities()
{
    for (int32 i = 0; i < 3; i++)
    {
        if (m_pInterestingEntities[i])
            m_pInterestingEntities[i]->CleanUpOldReference(&m_pInterestingEntities[i]);
        m_pInterestingEntities[i] = NULL;
    }
}

bool CPedIntelligence::IsPedGoingForCarDoor()
{
    CTask *pTaskActiveSimplest = GetTaskActiveSimplest();
    if (!pTaskActiveSimplest)
        return false;

    if (pTaskActiveSimplest->GetTaskType() == CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL)
        return true;

    CTask *pParent = pTaskActiveSimplest->GetParent();
    if (!pParent)
        return false;

    if (pParent->GetTaskType() == CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL)
        return true;

    {
        CTask *pGrandParent = pParent->GetParent();
        if (pGrandParent && pGrandParent->GetTaskType() == CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL)
            return true;
    }
    return false;
}

void CPedIntelligence::SortAndStaggerAllPedsEventScannerTimers()
{
    CPedPool &pool = CPools::GetPedPool();
    int poolSize = pool.GetSize();
    CPed *pPed;
    CTaskTimer *timer;
    CTickCounter *ticker;
    int32 r;

    for (int p = 0; p < poolSize; p++)
    {
        pPed = pool.GetSlot(p);
        if (pPed)
        {
            CPedIntelligence *pInt = pPed->GetPedIntelligence();

            r = CGeneral::GetRandomNumberInRange(0, CEntityScanner::ms_iScanPeriod);
            ticker = &pInt->m_vehicleScanner.m_timer;
            ticker->SetCount(r);

            r = CGeneral::GetRandomNumberInRange(0, CEntityScanner::ms_iScanPeriod);
            ticker = &pInt->m_pedScanner.m_timer;
            ticker->SetCount(r);

            r = CGeneral::GetRandomNumberInRange(0, CVehiclePotentialCollisionScanner::ms_iPeriod);
            timer = &pInt->m_eventScanner.m_vehicleCollisionScanner.m_timer;
            timer->Set(CTimer::GetTimeInMilliseconds(), r);

            r = CGeneral::GetRandomNumberInRange(0, CObjectPotentialCollisionScanner::ms_iPeriod);
            timer = &pInt->m_eventScanner.m_objectCollisionScanner.m_timer;
            timer->Set(CTimer::GetTimeInMilliseconds(), r);

            r = CGeneral::GetRandomNumberInRange(0, CAttractorScanner::ms_iScanPeriod);
            timer = &pInt->m_eventScanner.m_attractorScanner.m_timer;
            timer->Set(CTimer::GetTimeInMilliseconds(), r);

            r = CGeneral::GetRandomNumberInRange(0, CPedAcquaintanceScanner::ms_iAcquaintanceScanPeriod);
            timer = &pInt->m_eventScanner.m_acquaintanceScanner.m_timer;
            timer->Set(CTimer::GetTimeInMilliseconds(), r);

            r = CGeneral::GetRandomNumberInRange(0, CSexyPedScanner::ms_iScanPeriod);
            timer = &pInt->m_eventScanner.m_sexyPedScanner.m_timer;
            timer->Set(CTimer::GetTimeInMilliseconds(), r);

            r = CGeneral::GetRandomNumberInRange(0, CNearbyFireScanner::ms_iLatencyPeriod);
            timer = &pInt->m_eventScanner.m_fireScanner.m_timer;
            timer->Set(CTimer::GetTimeInMilliseconds(), r);
        }
    }
}

CInterestingEvents g_InterestingEvents;

CInterestingEvents::CInterestingEvents()
{
    m_bIsActive = false;
    m_bIgnoreEventsBehindPlayer = true;
    m_bWaitForEventDurationToComplete = true;
    m_bUseTimeDelayBeforeAddingSimilarEvent = true;
    m_iLookingAtEvent = -1;
    m_iLastScanTime = 0;
    m_fEventRadius = 30.0f;
    m_iCurrentFrameCounter = CTimer::m_FrameCounter - 1;

    for (int e = 0; e < 8; e++)
    {
        m_Events[e].m_eType = ENone;
        m_Events[e].m_iStartTime = 0;
        m_Events[e].m_pEntity = NULL;
    }

    for (int i = 0; i < ENumCategories; i++)
    {
        m_NextTimeToAcceptEvents[i] = 0;

        m_EventDurations[i] = 2000;
        m_EventPriorities[i] = 5;
    }

    // priorities
    m_EventPriorities[EPedGotKilled] = 10;
    m_EventPriorities[EExplosion] = 10;
    m_EventPriorities[ESwatTeamAbseiling] = 9;
    m_EventPriorities[ECopKillingCriminal] = 9;
    m_EventPriorities[EGangFight] = 9;
    m_EventPriorities[EGangAttackingPed] = 9;
    m_EventPriorities[EGunshotFired] = 9;
    m_EventPriorities[EHelicopterOverhead] = 8;
    m_EventPriorities[ECarJacking] = 7;
    m_EventPriorities[EFistFight] = 6;
    m_EventPriorities[ERoadRage] = 7;
    m_EventPriorities[ECarCrash] = 8;
    m_EventPriorities[EPedKnockedOffBike] = 9;
    m_EventPriorities[EPedRunOver] = 9;
    m_EventPriorities[EMadDriver] = 5;
    m_EventPriorities[EPanickedPed] = 6;
    m_EventPriorities[EEmergencyServicesArrived] = 6;
    m_EventPriorities[EPedRevived] = 6;
    m_EventPriorities[EPlaneFlyby] = 5;
    m_EventPriorities[ESexyPed] = 4;
    m_EventPriorities[ESexyCar] = 4;
    m_EventPriorities[EGangMemberNearby] = 2;
    m_EventPriorities[ECriminalNearby] = 2;
    m_EventPriorities[ECopNearby] = 2;
    m_EventPriorities[EProzzyNearby] = 2;
    m_EventPriorities[EPedUsingAttractor] = 1;
    m_EventPriorities[EPedSunbathing] = 1;
    m_EventPriorities[EPedsChatting] = 1;

    // durations
    m_EventDurations[EPedGotKilled] = 4000;
    m_EventDurations[EExplosion] = 4000;
    m_EventDurations[ESwatTeamAbseiling] = 8000;
    m_EventDurations[ECopKillingCriminal] = 6000;
    m_EventDurations[EGangFight] = 6000;
    m_EventDurations[EGangAttackingPed] = 6000;
    m_EventDurations[EGunshotFired] = 5000;
    m_EventDurations[EHelicopterOverhead] = 8000;
    m_EventDurations[ECarJacking] = 6000;
    m_EventDurations[EFistFight] = 5000;
    m_EventDurations[ERoadRage] = 6000;
    m_EventDurations[ECarCrash] = 6000;
    m_EventDurations[EPedKnockedOffBike] = 6000;
    m_EventDurations[EPedRunOver] = 6000;
    m_EventDurations[EMadDriver] = 6000;
    m_EventDurations[EPanickedPed] = 5000;
    m_EventDurations[EEmergencyServicesArrived] = 8000;
    m_EventDurations[EPedRevived] = 6000;
    m_EventDurations[EPlaneFlyby] = 6000;
    m_EventDurations[ESexyPed] = 3000;
    m_EventDurations[ESexyCar] = 3000;
    m_EventDurations[EGangMemberNearby] = 3000;
    m_EventDurations[ECriminalNearby] = 3000;
    m_EventDurations[ECopNearby] = 3000;
    m_EventDurations[EProzzyNearby] = 3000;
    m_EventDurations[EPedUsingAttractor] = 5000;
    m_EventDurations[EPedSunbathing] = 5000;
    m_EventDurations[EPedsChatting] = 5000;
}

CInterestingEvents::~CInterestingEvents()
{
    for (int e = 0; e < 8; e++)
    {
        TInterestingEvent &pEvent = m_Events[e];
        if (pEvent.m_pEntity)
        {
            pEvent.m_pEntity->CleanUpOldReference(&pEvent.m_pEntity);
            pEvent.m_pEntity = NULL;
        }
    }
}

void CInterestingEvents::ScanForNearbyEntities()
{
    if (!g_InterestingEvents.IsActive())
        return;

    if (CTimer::GetTimeInMilliseconds() - m_iLastScanTime < ms_iScanFrequency)
        return;

    m_iLastScanTime = CTimer::GetTimeInMilliseconds();

    CPlayerPed *pPlayerPed = FindPlayerPed(-1);

    if (m_iCurrentFrameCounter != CTimer::m_FrameCounter)
    {
        m_iCurrentFrameCounter = CTimer::m_FrameCounter;
        CVector vCameraOrigin = TheCamera.Cams[TheCamera.ActiveCam].Source;
        m_ViewVec = pPlayerPed->GetPosition() - vCameraOrigin;
        m_ViewVec.z = 0.0f;
        if (m_ViewVec.NormaliseAndMag() == 0.0f)
            m_ViewVec = pPlayerPed->GetMatrix().GetForward();

        const float fRadiusSqr = m_fEventRadius * m_fEventRadius;
        m_ScanOrigin = pPlayerPed->GetPosition() + m_ViewVec * m_fEventRadius;
    }

    const int iLeft = MAX((int32)CMaths::Floor((m_ScanOrigin.x - m_fEventRadius) / 50.0f + 60.0f), 0);
    const int iBottom = MAX((int32)CMaths::Floor((m_ScanOrigin.y - m_fEventRadius) / 50.0f + 60.0f), 0);
    const int iRight = MIN((int32)CMaths::Floor((m_ScanOrigin.x + m_fEventRadius) / 50.0f + 60.0f), 119);
    const int iTop = MIN((int32)CMaths::Floor((m_ScanOrigin.y + m_fEventRadius) / 50.0f + 60.0f), 119);

    CWorld::AdvanceCurrentScanCode();
    pPlayerPed->SetScanCode(CWorld::GetCurrentScanCode());

    int y;
    for (y = iBottom; y <= iTop; y++)
    {
        for (int x = iLeft; x <= iRight; x++)
        {
            CRepeatSector &sector = CWorld::GetRepeatSector(x, y);

            CPtrList *pPedPtrList = &sector.GetOverlapPedPtrList();
            CPtrList *pVehiclePtrList = &sector.GetOverlapVehiclePtrList();
            CPtrNode *pNode = pPedPtrList->GetHeadPtr();

            while (pNode)
            {
                CPed *pPed = (CPed *)pNode->GetPtr();
                pNode = pNode->GetNextPtr();

                if (pPed->GetScanCode() != CWorld::GetCurrentScanCode())
                {
                    pPed->SetScanCode(CWorld::GetCurrentScanCode());

                    if (pPed->GetPedState() == PED_DEAD)
                        continue;

                    CEntity *pInterstingEntity = pPed;
                    if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle)
                        pInterstingEntity = pPed->m_pMyVehicle;

                    int iPedType = pPed->m_nPedType;
                    switch (iPedType)
                    {
                    case PEDTYPE_CRIMINAL:
                        g_InterestingEvents.Add(ECriminalNearby, pInterstingEntity);
                        break;
                    case PEDTYPE_COP:
                        g_InterestingEvents.Add(ECopNearby, pInterstingEntity);
                        break;
                    case PEDTYPE_PROSTITUTE:
                        g_InterestingEvents.Add(EProzzyNearby, pInterstingEntity);
                        break;
                    default:
                        if (iPedType >= PEDTYPE_GANG1 && iPedType <= PEDTYPE_GANG10)
                        {
                            g_InterestingEvents.Add(EGangMemberNearby, pInterstingEntity);
                        }
                        break;
                    }
                }
            }

            pNode = pVehiclePtrList->GetHeadPtr();
            while (pNode)
            {
                CVehicle *pVehicle = (CVehicle *)pNode->GetPtr();
                pNode = pNode->GetNextPtr();

                if (pVehicle->GetScanCode() != CWorld::GetCurrentScanCode())
                {
                    pVehicle->SetScanCode(CWorld::GetCurrentScanCode());

                    if (pVehicle->m_nPhysicalFlags.bRenderScorched)
                        continue;

                    bool bMadDriver = false;
                    if (pVehicle->pDriver)
                    {
                        if (pVehicle->AutoPilot.DrivingMode != 0 && pVehicle->AutoPilot.DrivingMode != 6)
                            bMadDriver = true;
                    }

                    if (bMadDriver)
                        g_InterestingEvents.Add(EMadDriver, pVehicle);
                }
            }
        }
    }
}

void CInterestingEvents::Add(CInterestingEvents::EType eType, CEntity *pEntity)
{
    if (!pEntity || !m_bIsActive)
        return;

    CVector vCameraOrigin = TheCamera.Cams[TheCamera.ActiveCam].Source;

    if (m_iCurrentFrameCounter != CTimer::m_FrameCounter)
    {
        m_iCurrentFrameCounter = CTimer::m_FrameCounter;
        CPlayerPed *pPlayerPed = FindPlayerPed(-1);
        m_ViewVec = pPlayerPed->GetPosition() - vCameraOrigin;
        m_ViewVec.z = 0.0f;
        if (m_ViewVec.NormaliseAndMag() == 0.0f)
        {
            m_ViewVec = pPlayerPed->GetMatrix().GetForward();
        }
        m_ScanOrigin = m_ViewVec * m_fEventRadius + pPlayerPed->GetPosition();
    }

    const float fRadiusSqr = m_fEventRadius * m_fEventRadius;

    CVector vDiff = m_ScanOrigin - pEntity->GetPosition();
    float fRadialDistSqr = vDiff.x * vDiff.x + vDiff.y * vDiff.y;

    if (fRadialDistSqr > fRadiusSqr)
        return;

    if (m_bIgnoreEventsBehindPlayer)
    {
        const float fPlaneDist = DotProduct(m_ViewVec, vCameraOrigin);
        const float fPlanarDist = DotProduct(pEntity->GetPosition(), m_ViewVec);
        if (fPlanarDist - fPlaneDist < 0.0f)
            return;
    }

    const bool bLOS = CWorld::GetIsLineOfSightClear(vCameraOrigin, pEntity->GetPosition(), true, false, false, false,
                                                    false, true, false);

    if (bLOS == true)
    {
        uint32 iTimeMs = CTimer::GetTimeInMilliseconds();
        const int iPriority = m_EventPriorities[eType];
        const bool bCanAddNewEventOfType = iTimeMs > m_NextTimeToAcceptEvents[eType];

        for (int e = 0; e < 8; e++)
        {
            TInterestingEvent &pEvent = m_Events[e];

            const bool bLookingAtThisEvent = (m_iLookingAtEvent == e);

            const bool bDurationExpired = iTimeMs > pEvent.m_iStartTime + m_EventDurations[pEvent.m_eType];

            if (pEvent.m_pEntity == NULL)
            {
                pEvent.m_eType = ENone;
                pEvent.m_pEntity = NULL;
            }

            const EType eExistingType = (EType)pEvent.m_eType;
            const int iExistingPriority = m_EventPriorities[eExistingType];

            if (eExistingType == ENone ||
                (!bLookingAtThisEvent && bCanAddNewEventOfType && (iPriority >= iExistingPriority || bDurationExpired)))
            {
                if (pEvent.m_pEntity)
                    pEvent.m_pEntity->CleanUpOldReference(&pEvent.m_pEntity);

                pEvent.m_eType = eType;
                pEvent.m_iStartTime = iTimeMs;
                pEvent.m_pEntity = pEntity;
                pEntity->RegisterReference(&pEvent.m_pEntity);

                if (m_bUseTimeDelayBeforeAddingSimilarEvent)
                    iTimeMs += m_EventDurations[eType] / 2;

                m_NextTimeToAcceptEvents[eType] = iTimeMs;
                return;
            }
        }
    }
}

const TInterestingEvent *CInterestingEvents::GetInterestingEvent()
{
    uint32 iTimeMs = CTimer::GetTimeInMilliseconds();

    if (m_bWaitForEventDurationToComplete && m_iLookingAtEvent != -1)
    {
        TInterestingEvent *pLookingAtEvent = &m_Events[m_iLookingAtEvent];
        if (pLookingAtEvent->m_pEntity &&
            iTimeMs < pLookingAtEvent->m_iStartTime + m_EventDurations[pLookingAtEvent->m_eType])
            return pLookingAtEvent;
    }

    int iBestEventPriority = 0;
    int iBestEventIndex = -1;
    for (int e = 0; e < 8; e++)
    {
        TInterestingEvent *pEvent = &m_Events[e];
        if (pEvent->m_pEntity && iTimeMs < pEvent->m_iStartTime + m_EventDurations[pEvent->m_eType])
        {
            if (m_EventPriorities[pEvent->m_eType] > iBestEventPriority || (uint16)CGeneral::GetRandomNumber() < 128)
            {
                iBestEventPriority = m_EventPriorities[pEvent->m_eType];
                iBestEventIndex = e;
            }
        }
    }

    m_iLookingAtEvent = iBestEventIndex;

    if (iBestEventIndex == -1)
        return NULL;

    return &m_Events[iBestEventIndex];
}

void CInterestingEvents::InvalidateEvent(const TInterestingEvent *pInvalidEvent)
{
    for (int i = 0; i < 8; i++)
    {
        TInterestingEvent *pEvent = &m_Events[i];
        if (pEvent == pInvalidEvent)
        {
            pEvent->m_iStartTime = 0;

            if (pEvent->m_pEntity)
            {
                pEvent->m_pEntity->CleanUpOldReference(&pEvent->m_pEntity);
                pEvent->m_pEntity = NULL;
            }

            if (i == m_iLookingAtEvent)
                m_iLookingAtEvent = -1;

            return;
        }
    }
}

void CInterestingEvents::InvalidateNonVisibleEvents()
{
    CVector vCameraOrigin = TheCamera.Cams[TheCamera.ActiveCam].Source;

    for (int i = 0; i < 8; i++)
    {
        TInterestingEvent *pEvent = &m_Events[i];
        if (pEvent->m_pEntity)
        {
            bool bLOS = CWorld::GetIsLineOfSightClear(vCameraOrigin, pEvent->m_pEntity->GetPosition(), true, false,
                                                      false, false, false, true, false);
            if (!bLOS)
            {
                pEvent->m_iStartTime = 0;
                if (pEvent->m_pEntity)
                    pEvent->m_pEntity->CleanUpOldReference(&pEvent->m_pEntity);
                pEvent->m_pEntity = NULL;

                if (i == m_iLookingAtEvent)
                    m_iLookingAtEvent = -1;
            }
        }
    }
}

void *CPedIntelligence::operator new(size_t nSize)
{
    return CPools::GetPedIntelligencePool().New();
}

void *CPedIntelligence::operator new(size_t nSize, int32 index)
{
    return CPools::GetPedIntelligencePool().New(index);
}

void CPedIntelligence::operator delete(void *pVoid)
{
    CPools::GetPedIntelligencePool().Delete((CPedIntelligence *)pVoid);
}

void CPedIntelligence::operator delete(void *pVoid, int32 index)
{
    CPools::GetPedIntelligencePool().Delete((CPedIntelligence *)pVoid);
}
