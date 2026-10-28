// WIP (chunk #185): first pass. Not drafted yet (the biggest functions): ProcessBuoyancy, ProcessControl (with its
// statics fThrust and WheelState), ProcessAI, PreRender, ProcessEntityCollision (static aPedColPoints),
// ProcessControlInputs, ProcessRiderAnims and FixHandsToBars (which use the handlebar vectors below).
// Drafted but not matching:
// - SetupSuspensionLines: the switch's phi defaults come from case 0, not case 2 as in the original (case order
//   doesn't change it), and two spill slots swap.
// - PlaceOnRoadProperly: RearPoint's multiply and add take their operands in the other order (fwd * CarLengthRear,
//   pos + ...); every spelling tried canonicalises the same way.
// - DamageKnockOffRider: the skill scaling isn't tail-merged as in the original (1.0f - skill * k with k 0.5 or
//   0.6), and the stack frame and scaling constants are laid out differently.
#include "Bike.h"
#include "../Core/Entity.h"
#include "../Core/Physical.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Core/General.h"
#include "../ModelInfo/ClumpModelInfo.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/RpAnimBlend.h"
#include "../Peds/Ped.h"
#include "../Animation/AnimManager.h"
#include "../Collision/ColModel.h"
#include "../Collision/ColLine.h"
#include "../Collision/ColSphere.h"
#include "../Collision/ColBox.h"
#include "../RwStuff/MemoryMgr.h"
#include "../Maths/Maths.h"
#include "../RwStuff/VisibilityPlugins.h"
#include "../Core/Camera.h"
#include "../Weapons/explosion.h"
#include "../Control/darkel.h"
#include "../Core/SurfaceTable.h"
#include "../Control/carctrl.h"
#include "../Event/Events.h"
#include "../Peds/PedIntelligence.h"
#include "../Renderer/weather.h"
#include "../Core/player.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/zonecull.h"
#include "../Maths/Vector2D.h"
#include "../Task/Task.h"
#include "../Renderer/specialfx.h"
#include "../../RWMBR/SDK/world/baclump.h"

float fFlySpeedMult = -0.6f;
CVector vecTestResistance(0.9f, 0.88f, 0.88f);
bool bTestDbg = true;

float fSteerAng1 = 1.0f;
float fSteerAng2 = 1.0f;
float fSteerAng3 = 1.0f;
float fBikeBurstForceMult = 0.02f;
float fBikeBurstFallSpeed = 0.3f;
float fBikeBurstFallSpeedPlayer = 0.55f;

RwObject *GetBikeAtomicObjectCB(RwObject *pObject, void *data)
{
    if (RpAtomicGetFlags((RpAtomic *)pObject) & rpATOMICRENDER)
        *(RpAtomic **)data = (RpAtomic *)pObject;

    return pObject;
}

CBike::CBike(int nModelIndex, UInt8 CreatedBy)
    : CVehicle(CreatedBy)
{
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(nModelIndex);
    int32 nHandlingIndex = pModelInfo->GetHandlingId();

    if (pModelInfo->GetVehicleClass() == VEHICLE_TYPE_BIKE)
    {
        RideAnimData.m_animGroup = CAnimManager::GetAnimationBlock(pModelInfo->GetAnimFileIndex())->m_firstAssocGroup;

        if (RideAnimData.m_animGroup < ANIM_BIKE_PED || RideAnimData.m_animGroup > ANIM_BIKEW_PED)
            RideAnimData.m_animGroup = ANIM_BIKE_PED;
    }

    m_baseVehicleType = m_vehicleType = VEHICLE_TYPE_BIKE;
    m_BlowUpTimer = 0.0f;
    nBrakesOn = 0;

    m_nBikeFlags.bShouldNotChangeColour = false;
    m_nBikeFlags.bPanelsAreThougher = false;
    m_nBikeFlags.bWaterTight = false;
    m_nBikeFlags.bGettingPickedUp = false;
    m_nBikeFlags.bOnSideStand = false;
    m_nBikeFlags.bPlayerBoost = false;
    m_nBikeFlags.bEngineOnFire = false;
    m_nBikeFlags.bWheelieForCamera = false;

    SetModelIndex(nModelIndex);
    pHandling = mod_HandlingManager.GetPointer(nHandlingIndex);

    pBikeHandling = mod_HandlingManager.GetBikePointer(nHandlingIndex);

    hFlagsLocal = pHandling->hFlags;

    pFlyingHandling = mod_HandlingManager.GetFlyingPointer(nHandlingIndex);

    fBrakeCount = 20.0f;
    pModelInfo->ChooseVehicleColour(m_colour1, m_colour2, m_colour3, m_colour4, 1);
    m_fSwingArmLength = 0.0f;
    m_fForkYOffset = 0.0f;
    m_fForkZOffset = 0.0f;
    m_fSteerAngleTan = CMaths::Tan(pModelInfo->GetSteerAngle() * PI / 180.0f);

    m_nFixLeftHand = 0;
    m_nFixRightHand = 0;

    m_fMass = pHandling->fMass;
    m_fTurnMass = pHandling->fTurnMass;
    m_vecCOM = pHandling->CentreOfMass;

    m_vecCOM.z = 0.1f;

    if (pHandling->fDragCoeff > 0.01f)
        m_fAirResistance = pHandling->fDragCoeff * 0.5f / 1000.0f;
    else
        m_fAirResistance = pHandling->fDragCoeff;
    m_fElasticity = 0.05f;
    m_fBuoyancyConstant = pHandling->fBuoyancyConstant;

    m_fSteerAngle = 0.0f;
    m_fGasPedal = 0.0f;
    m_fBrakePedal = 0.0f;

    pEntityThatSetUsOnFire = NULL;
    pBombOwner = NULL;

    m_fGasPedalAudioRevs = 0.0f;

    m_fTyreTemp = 1.0f;
    m_fBrakingSlide = 0.0f;
    fPrevSpeed = 0.0f;

    for (int32 i = 0; i < 2; i++)
    {
        aWheelSkidmarkType[i] = SKIDMARKTYPE_DEFAULT;
        bWheelBloody[i] = false;
        m_aWheelState[i] = WS_ROLLING;
        bMoreSkidMarks[i] = false;
        m_aWheelPitchAngles[i] = 0.0f;
        m_aWheelAngularVelocity[i] = 0.0f;
        m_nWheelStatus[i] = 0;
    }

    for (int32 i = 0; i < 4; i++)
    {
        m_aGroundPhysicalPtrs[i] = NULL;
        m_aGroundOffsets[i] = CVector(0.0f, 0.0f, 0.0f);
        m_aWheelRatios[i] = 1.0f;
        m_aRatioHistory[i] = 1.0f;
        m_aWheelCounts[i] = 0.0f;
    }

    nNoOfContactWheels = 0;
    m_nDriveWheelsOnGround = 0;
    m_nDriveWheelsOnGroundLastFrame = 0;
    m_fHeightAboveRoad = 0.0f;
    m_fExtraTractionMult = 1.0f;

    CColModel &colModel = pModelInfo->GetColModel();
    CCollisionData *pColData = colModel.GetCollisionData();

    if (pColData->m_pLineArray == NULL)
    {
        pColData->m_nNoOfLines = 4;
        pColData->m_pLineArray = (CColLine *)CMemoryMgr::Malloc(4 * sizeof(CColLine));
        pColData->m_pLineArray[1].m_vecStart.z = 99999.99f;
    }

    pColData->m_pLineArray[0].m_vecStart.z = 99999.99f;

    SetupSuspensionLines();

    AutoPilot.Mission = 0;
    AutoPilot.TempAction = 0;
    AutoPilot.LastTimeNotStuck = CTimer::GetTimeInMilliseconds();
    AutoPilot.AvoidLevelTransitions = false;
    SetStatus(STATUS_SIMPLE);

    m_nNumPassengers = 0;

    m_nVehicleFlags.bIsVan = false;
    m_nVehicleFlags.bIsBus = false;
    m_nVehicleFlags.bIsBig = false;
    m_nVehicleFlags.bLowVehicle = false;
    m_bLeanMatrix = false;
    m_LeanMatrix = GetMatrix();
    m_vecOldSpeedForPlayback = CVector(0.0f, 0.0f, 0.0f);

    m_VehicleAudioEntity.Initialise(this);
}

CBike::~CBike()
{
    m_VehicleAudioEntity.Terminate();
}

void CBike::SetModelIndex(uint32 index)
{
    CVehicle::SetModelIndex(index);
    SetupModelNodes();
}

void CBike::SetupModelNodes()
{
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());

    for (int32 i = 0; i < 10; i++)
        m_aBikeNodes[i] = NULL;
    CClumpModelInfo::FillFrameArray((RpClump *)m_pRwObject, m_aBikeNodes);
}

void CBike::SetupSuspensionLines()
{
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
    CColModel &colModel = pModelInfo->GetColModel();
    CCollisionData *pColData = colModel.GetCollisionData();
    int16 i;

    float fYOffset = 0.0f;
    CVector posn;
    RwFrame *pFrame = NULL;
    RwFrame *pParentFrame;
    RwMatrix tempNodeMatrx;

    bool bFirstTime = (pColData->m_pLineArray[1].m_vecStart.z == 99999.99f);

    bool bResetSuspension = (pColData->m_pLineArray[0].m_vecStart.z != 99999.99f);

    for (i = 0; i < 4; i++)
    {
        if (bResetSuspension)
        {
            posn = pColData->m_pLineArray[i].m_vecStart;
            posn.z = m_aWheelOrigHeights[i > 1 ? 1 : 0];
        }
        else
        {
            switch (i)
            {
            case 0:
                pParentFrame = m_aBikeNodes[4];
                fYOffset = 0.25f * pModelInfo->m_wheelScale;
                break;
            case 1:
                pParentFrame = m_aBikeNodes[4];
                fYOffset = -0.25f * pModelInfo->m_wheelScale;
                break;
            case 2:
                pParentFrame = m_aBikeNodes[5];
                fYOffset = 0.25f * pModelInfo->m_wheelScaleRear;
                break;
            case 3:
                pParentFrame = m_aBikeNodes[5];
                fYOffset = -0.25f * pModelInfo->m_wheelScaleRear;
                break;
            default:
                pParentFrame = NULL;
                break;
            }

            pFrame = RpClumpGetFrame((RpClump *)m_pRwObject);
            tempNodeMatrx = *RwFrameGetMatrix(pParentFrame);
            pParentFrame = RwFrameGetParent(pParentFrame);
            while (pParentFrame)
            {
                RwMatrixTransform(&tempNodeMatrx, RwFrameGetMatrix(pParentFrame), rwCOMBINEPOSTCONCAT);

                pParentFrame = RwFrameGetParent(pParentFrame);
                if (pParentFrame == pFrame)
                    pParentFrame = NULL;
            }
            posn = tempNodeMatrx.pos;

            if (i == 0)
                m_aWheelOrigHeights[0] = posn.z;
            else if (i == 2)
            {
                m_aWheelOrigHeights[1] = posn.z;

                if (m_aBikeNodes[3])
                {
                    tempNodeMatrx = *RwFrameGetMatrix(m_aBikeNodes[3]);
                    pParentFrame = RwFrameGetParent(m_aBikeNodes[3]);
                    while (pParentFrame)
                    {
                        RwMatrixTransform(&tempNodeMatrx, RwFrameGetMatrix(pParentFrame), rwCOMBINEPOSTCONCAT);

                        pParentFrame = RwFrameGetParent(pParentFrame);
                        if (pParentFrame == pFrame)
                            pParentFrame = NULL;
                    }

                    m_fSwingArmLength = CMaths::Sqrt((posn.y - tempNodeMatrx.pos.y) * (posn.y - tempNodeMatrx.pos.y) +
                                                     (posn.z - tempNodeMatrx.pos.z) * (posn.z - tempNodeMatrx.pos.z));
                }
                else
                    m_fSwingArmLength = 0.0f;
            }

            posn.y += fYOffset;
        }

        posn.z += pHandling->fSuspensionUpperLimit;
        pColData->m_pLineArray[i].m_vecStart = posn;
        posn.z += pHandling->fSuspensionLowerLimit - pHandling->fSuspensionUpperLimit -
                  pModelInfo->GetWheelScale(i == 0 || i == 1) * 0.5f;
        pColData->m_pLineArray[i].m_vecEnd = posn;

        m_fSuspensionLength[i] = pHandling->fSuspensionUpperLimit - pHandling->fSuspensionLowerLimit;
        m_fLineLength[i] = pColData->m_pLineArray[i].m_vecStart.z - pColData->m_pLineArray[i].m_vecEnd.z;
    }

    if (!bResetSuspension)
    {
        pFrame = m_aBikeNodes[2];

        tempNodeMatrx = *RwFrameGetMatrix(pFrame);
        pParentFrame = RwFrameGetParent(pFrame);
        while (pParentFrame)
        {
            RwMatrixTransform(&tempNodeMatrx, RwFrameGetMatrix(pParentFrame), rwCOMBINEPOSTCONCAT);

            pParentFrame = RwFrameGetParent(pParentFrame);
            if (pParentFrame == pFrame)
                pParentFrame = NULL;
        }

        m_fForkYOffset = tempNodeMatrx.pos.y;
        m_fForkZOffset = tempNodeMatrx.pos.z;
    }

    float fStart = pColData->m_pLineArray[0].m_vecStart.z;
    float fLength = m_fSuspensionLength[0];
    fLength *= 1.0f / (pHandling->fSuspensionForce * -4.0f) + 1.0f;
    m_fHeightAboveRoad = pModelInfo->GetWheelScale(true) * 0.5f + (fLength - fStart);

    for (i = 0; i < 2; i++)
        m_aWheelSuspensionHeights[i] = pModelInfo->GetWheelScale(i == 0) * 0.5f - m_fHeightAboveRoad;

    if (pColData->m_pLineArray[0].m_vecEnd.z < colModel.GetBoundBox().m_vecMin.z)
        colModel.GetBoundBox().m_vecMin.z = pColData->m_pLineArray[0].m_vecEnd.z;

    if (colModel.GetBoundSphere().m_fRadius <
        (colModel.GetBoundBox().m_vecMin.Magnitude() > colModel.GetBoundBox().m_vecMax.Magnitude()
             ? colModel.GetBoundBox().m_vecMin
             : colModel.GetBoundBox().m_vecMax)
            .Magnitude())
        colModel.GetBoundSphere().m_fRadius =
            (colModel.GetBoundBox().m_vecMin.Magnitude() > colModel.GetBoundBox().m_vecMax.Magnitude()
                 ? colModel.GetBoundBox().m_vecMin
                 : colModel.GetBoundBox().m_vecMax)
                .Magnitude();

    if ((pHandling->mFlags & MF_FORCE_GRND_CLEARANCE) && bFirstTime)
    {
        const float MIN_CLEARANCE_ON_MODEL = 0.25f;
        float fMinPos = MIN_CLEARANCE_ON_MODEL - m_fHeightAboveRoad;
        for (int i = 0; i < pColData->m_nNoOfSpheres; i++)
        {
            if (pColData->m_pSphereArray[i].m_vecCentre.z - pColData->m_pSphereArray[i].m_fRadius < fMinPos)
            {
                if (pColData->m_pSphereArray[i].m_fRadius > 0.4f)
                    pColData->m_pSphereArray[i].m_fRadius =
                        CMaths::Max(pColData->m_pSphereArray[i].m_vecCentre.z - fMinPos, 0.4f);

                pColData->m_pSphereArray[i].m_vecCentre.z = fMinPos + pColData->m_pSphereArray[i].m_fRadius;
            }
        }
    }
}

void CBike::GetComponentWorldPosition(int32 component, CVector &posn)
{
    if (m_aBikeNodes[component] == NULL)
        return;

    posn = RwFrameGetLTM(m_aBikeNodes[component])->pos;
}

bool CBike::IsComponentPresent(int32 component) const
{
    return m_aBikeNodes[component] != NULL;
}

void CBike::dmgDrawCarCollidingParticles(const CVector &DamagePosition, float fImpulse, eWeaponType weaponType)
{
}

bool CBike::DamageKnockOffRider(CVehicle *pVehicle, float fImpulse, uint16 nPieceType, CEntity *pDamageEntity,
                                CVector &vecDamagePos, CVector &vecDamageNormal)
{
    float fFallImpulse = fImpulse * 800.0f / pVehicle->m_fMass;

    if (pVehicle->GetStatus() == STATUS_PLAYER)
    {
        fFallImpulse *= 0.42f;
        if (pVehicle->pDriver)
            fFallImpulse *= 1.0f - pVehicle->pDriver->GetBikeRidingSkill() * 0.5f;
    }
    else if (pVehicle->pDriver)
    {
        if (pVehicle->pDriver->m_nPedFlags.CantBeKnockedOffBike != 2)
            fFallImpulse *= 1.0f - pVehicle->pDriver->GetBikeRidingSkill() * 0.6f;
    }

    if (pVehicle->pDriver && fFallImpulse > 10.0f && pVehicle->pDriver->GetPedState() == PED_DRIVING &&
        (!pVehicle->pDriver->GetPedIntelligence()->GetTaskActive() ||
         pVehicle->pDriver->GetPedIntelligence()->GetTaskActive()->GetTaskType() != 1022 ||
         pVehicle->pDriver->GetPedType() == PEDTYPE_COP))
    {
        float fScaledFront = 0.6f;
        float fFrontDotProd = DotProduct(vecDamageNormal, pVehicle->GetMatrix().GetForward());
        if (CMaths::Abs(fFrontDotProd) > 0.85f)
        {
            fScaledFront = CMaths::Max(DotProduct(vecDamageNormal, CVector(0.0f, 0.0f, 1.0f)), 0.0f);
            if (fScaledFront < 0.85f)
                fScaledFront = 0.0f;
            fScaledFront = 0.6f + 7.0f * fScaledFront * fScaledFront;
        }

        float fScaledTop = 0.05f;
        if (pVehicle->GetMatrix().GetUp().z < 0.0f)
            fScaledFront = 5.0f;

        float fScaledBottom = 1.5f;
        if (pVehicle->GetModelIndex() == 468)
        {
            fScaledFront *= 0.65f;
            fScaledTop = 0.0375f;
        }
        else if (pVehicle->GetVehicleType() == VEHICLE_TYPE_QUADBIKE)
        {
            fScaledBottom = 3.0f;
            fScaledTop = 0.0375f;
            fScaledFront *= 0.65f;
        }

        if (pVehicle->pDriver && fFrontDotProd > 0.0f)
            fScaledFront *= 1.0f - pVehicle->pDriver->GetBikeRidingSkill() * 0.6f;

        fFallImpulse *= fScaledFront * CMaths::Abs(DotProduct(vecDamageNormal, pVehicle->GetMatrix().GetForward())) +
                        CMaths::Abs(DotProduct(vecDamageNormal, pVehicle->GetMatrix().GetRight())) * 0.45f +
                        fScaledTop * CMaths::Max(DotProduct(vecDamageNormal, pVehicle->GetMatrix().GetUp()), 0.0f) -
                        fScaledBottom * CMaths::Min(DotProduct(vecDamageNormal, pVehicle->GetMatrix().GetUp()), 0.0f);

        if (pVehicle->pDriver->IsPlayer() && CCullZones::CamStairsForPlayer() &&
            CCullZones::FindZoneWithStairsAttributeForPlayer())
            fFallImpulse = 0.0f;

        if (fFallImpulse > 75.0f || (fFallImpulse > 20.0f && pVehicle->pDriver->m_nPedFlags.CantBeKnockedOffBike == 3))
        {
            if ((pVehicle->pDriver && pVehicle->pDriver->m_nPedFlags.CantBeKnockedOffBike == 1) ||
                (pVehicle->pPassengers[0] && pVehicle->pPassengers[0]->m_nPedFlags.CantBeKnockedOffBike == 1))
                return false;

            CVector2D dir2d(-vecDamageNormal.x, -vecDamageNormal.y);
            int32 dirOffset = -10;

            if (pVehicle->pDriver)
            {
                dirOffset = pVehicle->pDriver->GetLocalDirection(dir2d);
                CEventKnockOffBike event(pVehicle, pVehicle->m_vecMoveSpeed, vecDamageNormal, fImpulse,
                                         fFallImpulse * 0.05f, WEAPONTYPE_RAMMEDBYCAR, dirOffset, 0, NULL, true, false);
                pVehicle->pDriver->GetPedIntelligence()->AddEvent(event, false);
            }

            if (pVehicle->pPassengers[0])
            {
                if (dirOffset == -10)
                    dirOffset = pVehicle->pPassengers[0]->GetLocalDirection(dir2d);

                CEventKnockOffBike event(pVehicle, pVehicle->m_vecMoveSpeed, vecDamageNormal, fImpulse,
                                         fFallImpulse * 0.05f, WEAPONTYPE_RAMMEDBYCAR, dirOffset, 0, NULL, false,
                                         false);
                pVehicle->pPassengers[0]->GetPedIntelligence()->AddEvent(event, false);

                if (pVehicle->pDriver == FindPlayerPed(-1))
                {
                    dirOffset = pVehicle->pDriver->GetLocalDirection(dir2d);
                    CEventKnockOffBike event(pVehicle, pVehicle->m_vecMoveSpeed, vecDamageNormal, fImpulse,
                                             fFallImpulse * 0.05f, WEAPONTYPE_RAMMEDBYCAR, dirOffset, 0, NULL, true,
                                             false);
                    pVehicle->pDriver->GetPedIntelligence()->AddEvent(event, false);
                }
            }

            return true;
        }
    }

    return false;
}

void CBike::VehicleDamage(float fImpulse, uint16 nPieceType, CEntity *pDamageEntity, CVector *pVecDamagePos,
                          CVector *pVecDamageNormal, eWeaponType weaponType)
{
    if (fImpulse > 0.0f || GetDamageImpulseMagnitude() < 1.0f)
        return;

    if (!m_nVehicleFlags.bCanBeDamaged)
        return;

    fImpulse = GetDamageImpulseMagnitude();

    ReduceVehicleDamage(fImpulse);

    if (m_nBikeFlags.bOnSideStand && fImpulse > 20.0f)
        m_nBikeFlags.bOnSideStand = false;

    DamageKnockOffRider(this, GetDamageImpulseMagnitude(), 0, pDamageEntity, *pVecDamagePos, m_vecDamageNormal);

    if (GetDamageEntity())
    {
        if (GetDamageEntity()->GetIsTypeVehicle())
        {
            LastDamagedWeaponType = WEAPONTYPE_RAMMEDBYCAR;
            pLastDamageEntity = GetDamageEntity();

            pLastDamageEntity->RegisterReference(&pLastDamageEntity);
        }
    }

    if (m_nPhysicalFlags.bNotDamagedByCollisions)
        return;

    if (GetDamageEntity() && GetDamageEntity()->GetIsTypeBuilding() &&
        DotProduct(m_vecDamageNormal, GetMatrix().GetUp()) > 0.6f)
        return;

    if (fImpulse > 25.0f && GetStatus() != STATUS_WRECKED)
    {
        if (GetIsLawEnforcer() && FindPlayerVehicle(-1, false) && GetDamageEntity() == FindPlayerVehicle(-1, false) &&
            GetStatus() != STATUS_ABANDONED &&
            m_vecMoveSpeed.Magnitude() <= FindPlayerVehicle(-1, false)->m_vecMoveSpeed.Magnitude() &&
            FindPlayerVehicle(-1, false)->m_vecMoveSpeed.Magnitude() > 0.1f)
        {
            FindPlayerPed(-1)->SetWantedLevelNoDrop(1);
        }

        fImpulse -= 25.0f;
        fImpulse *= pHandling->fCollisionDamageMultiplier;

        if (fImpulse > 0.0f)
        {
            if (fImpulse > 5.0f)
            {
                if (pDriver)
                {
                    CEntity *pEnt = GetDamageEntity();
                    if (pEnt)
                    {
                        if (pEnt->GetIsTypeVehicle())
                        {
                            if (!(FindPlayerVehicle(-1, false) == this &&
                                  ((CVehicle *)pEnt)->GetVehicleCreatedBy() == 2))
                            {
                                if (((CVehicle *)pEnt)->pDriver)
                                    pDriver->Say(66, 0, 1.0f, false, false, false);
                            }
                        }
                    }
                }
            }

            float fOldHealth = m_nHealth;
            if (this == FindPlayerVehicle(-1, false))
            {
                m_nHealth -= m_nVehicleFlags.bTakeLessDamage ? fImpulse / 6.0f : fImpulse / 2.0f;
            }
            else
            {
                if (!m_nVehicleFlags.bTakeLessDamage)
                {
                    if (GetDamageEntity() && GetDamageEntity() == FindPlayerVehicle(-1, false))
                        m_nHealth -= fImpulse / 1.5f;
                    else
                        m_nHealth -= fImpulse * 0.25f;
                }
                else
                {
                    m_nHealth -= fImpulse / 12.0f;
                }
            }

            if (m_nHealth <= 1.0f && fOldHealth > 1.0f)
                m_nHealth = 1.0f;
        }
    }

    if (m_nHealth < 250.0f && !m_nBikeFlags.bEngineOnFire)
    {
        m_nBikeFlags.bEngineOnFire = true;
        m_BlowUpTimer = 0.0f;
        pEntityThatSetUsOnFire = GetDamageEntity();
        if (pEntityThatSetUsOnFire)
            pEntityThatSetUsOnFire->RegisterReference(&pEntityThatSetUsOnFire);
    }
}

CPed *CBike::KnockOffRider(eWeaponType nHitType, uint8 nLocalDirn, CPed *pPed, bool bBeingJacked)
{
    return pPed;
}

void CBike::SetRemoveAnimFlags(CPed *pPed)
{
    if (pPed->GetType() == ENTITY_TYPE_PED)
    {
        CAnimBlendAssociation *pAnim = RpAnimBlendClumpGetFirstAssociation((RpClump *)pPed->m_pRwObject, 0x1000);
        while (pAnim)
        {
            pAnim->SetFlag(ASSOC_DELETEFADEDOUT);
            pAnim = RpAnimBlendGetNextAssociation(pAnim, 0x1000);
        }
    }
}

void CBike::ReduceHornCounter()
{
    if (m_cHorn)
        m_cHorn--;
}

void CBike::ProcessControlCollisionCheck(bool bDoMovement)
{
    CMatrix matOld(GetMatrix());

    SetIsStuck(false);

    SkipPhysics();

    m_fTrueDistanceTravelled = 0.0f;
    m_nPhysicalFlags.bSkipLineCol = false;
    m_nPhysicalFlags.bHalfSpeedCollision = false;

    for (int i = 0; i < 4; i++)
        m_aWheelRatios[i] = 1.0f;

    if (bDoMovement)
    {
        ApplyMoveSpeed();
        ApplyTurnSpeed();

        for (uint16 nCounter = 0; CheckCollision() && nCounter < 5; nCounter++)
        {
            GetMatrix() = matOld;
            ApplyMoveSpeed();
            ApplyTurnSpeed();
        }
    }
    else
    {
        bool bUsesCollision = GetUsesCollision();
        SetUsesCollision(false);
        CheckCollision();
        SetUsesCollision(bUsesCollision);
    }

    SetIsStuck(false);
    SetIsInSafePosition(true);
}

void CBike::Teleport(CVector NewCoors, Bool8 bClearOrientation)
{
    CWorld::Remove(this);

    SetPosition(NewCoors);
    if (bClearOrientation)
        SetOrientation(0.0f, 0.0f, 0.0f);

    SetMoveSpeed(0.0f, 0.0f, 0.0f);
    m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);

    ResetSuspension();

    CWorld::Add(this);
}

void CBike::ResetSuspension()
{
    for (int32 i = 0; i < 2; i++)
    {
        m_aWheelPitchAngles[i] = 0.0f;
        m_aWheelState[i] = WS_ROLLING;
    }

    for (int32 i = 0; i < 4; i++)
    {
        m_aWheelRatios[i] = 1.0f;
        m_aWheelCounts[i] = 0.0f;
    }
}

void CBike::Render()
{
    Int32 alphaTestRef = 0;
    RwRenderStateGet(rwRENDERSTATEALPHATESTFUNCTIONREF, &alphaTestRef);
    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)1);

    DontUseSmallerRemovalRange = CTimer::GetTimeInMilliseconds() + 3000;

    CVehicle::Render();

    if (m_bLightOnFR)
    {
        CalculateLeanMatrix();
        DoHeadLightBeam(0, m_LeanMatrix, true);
    }

    RwRenderStateSet(rwRENDERSTATEALPHATESTFUNCTIONREF, (void *)alphaTestRef);
}

Bool8 CBike::GetAllWheelsOffGround()
{
    return m_nDriveWheelsOnGround == 0;
}

void CBike::DebugCode()
{
}

void CBike::BlowUpCar(CEntity *pCulprit, Bool8 bInACutscene)
{
    if (!m_nVehicleFlags.bCanBeDamaged)
        return;

    m_vecMoveSpeed.z += 0.13f;

    SetStatus(STATUS_WRECKED);
    m_nPhysicalFlags.bRenderScorched = true;

    CVisibilityPlugins::SetClumpForAllAtomicsFlag((RpClump *)m_pRwObject, 0x4000);

    m_nHealth = 0.0f;
    DelayedExplosion = 0;

    TheCamera.CamShake(0.4f, GetPosition().x, GetPosition().y, GetPosition().z);

    KillPedsInVehicle();

    m_nVehicleFlags.bLightsOn = false;
    OverrideLights = 0;
    m_nVehicleFlags.bEngineOn = false;

    ChangeLawEnforcerState(false);

    CExplosion::AddExplosion(this, pCulprit, EXP_TYPE_CAR, GetPosition(), 0, true, -1.0f, bInACutscene);

    CDarkel::RegisterCarBlownUpByPlayer(this, 0);
}

void CBike::RemoveRefsToVehicle(CEntity *pEntity)
{
    for (int32 i = 0; i < 4; i++)
    {
        if (m_aGroundPhysicalPtrs[i] == pEntity)
            m_aGroundPhysicalPtrs[i] = NULL;
    }
}

bool CBike::SetUpWheelColModel(CColModel *pColModel)
{
    CVector posn;
    RwFrame *pFrame;
    RwFrame *pParentFrame = m_aBikeNodes[1];
    RwMatrix tempNodeMatrx;
    CCollisionData *pColData = pColModel->GetCollisionData();

    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
    CColModel &colModel = GetColModel();

    pColModel->GetBoundSphere() = colModel.GetBoundSphere();
    pColModel->GetBoundBox() = colModel.GetBoundBox();

    pFrame = m_aBikeNodes[4];

    tempNodeMatrx = *RwFrameGetMatrix(pFrame);
    pFrame = RwFrameGetParent(pFrame);
    while (pFrame)
    {
        RwMatrixTransform(&tempNodeMatrx, RwFrameGetMatrix(pFrame), rwCOMBINEPOSTCONCAT);
        pFrame = RwFrameGetParent(pFrame);
        if (pFrame == pParentFrame)
            pFrame = NULL;
    }
    pColData->m_pSphereArray[0].Set(pModelInfo->m_wheelScale * 0.5f, tempNodeMatrx.pos, 67, 13, 255);

    pFrame = m_aBikeNodes[5];

    tempNodeMatrx = *RwFrameGetMatrix(pFrame);
    pFrame = RwFrameGetParent(pFrame);
    while (pFrame)
    {
        RwMatrixTransform(&tempNodeMatrx, RwFrameGetMatrix(pFrame), rwCOMBINEPOSTCONCAT);
        pFrame = RwFrameGetParent(pFrame);
        if (pFrame == pParentFrame)
            pFrame = NULL;
    }
    pColData->m_pSphereArray[1].Set(pModelInfo->m_wheelScaleRear * 0.5f, tempNodeMatrx.pos, 67, 15, 255);
    pColData->m_nNoOfSpheres = 2;
    return true;
}

bool CBike::BurstTyre(uint8 nWheelPieceType, bool bApplyForce)
{
    if (m_nVehicleFlags.bTyresDontBurst || m_nPhysicalFlags.bRenderScorched)
        return false;

    switch (nWheelPieceType)
    {
    case 13:
        nWheelPieceType = 0;
        break;
    case 15:
        nWheelPieceType = 1;
        break;
    }

    bool bBurstTyre = false;
    if (m_nWheelStatus[nWheelPieceType] == 0)
    {
        m_nWheelStatus[nWheelPieceType] = 1;

        m_VehicleAudioEntity.AddAudioEvent(90, 0.0f);

        if (GetStatus() == STATUS_SIMPLE)
            CCarCtrl::SwitchVehicleToRealPhysics(this);

        if (bApplyForce)
        {
            ApplyMoveForce(CGeneral::GetRandomNumberInRange(-fBikeBurstForceMult, fBikeBurstForceMult) * m_fMass *
                           GetMatrix().GetRight());
            ApplyTurnForce(CGeneral::GetRandomNumberInRange(-fBikeBurstForceMult, fBikeBurstForceMult) * m_fTurnMass *
                               GetMatrix().GetRight(),
                           GetMatrix().GetForward());
        }
        bBurstTyre = true;
    }

    float fSpeed;
    if (pDriver &&
        ((nWheelPieceType == 13 && (m_aRatioHistory[0] < 1.0f || m_aRatioHistory[1] < 1.0f)) ||
         (nWheelPieceType == 14 && (m_aRatioHistory[2] < 1.0f || m_aRatioHistory[3] < 1.0f))) &&
        (fSpeed = m_vecMoveSpeed.Magnitude()) > fBikeBurstFallSpeed)
    {
        if (GetStatus() != STATUS_PLAYER || fSpeed > fBikeBurstFallSpeedPlayer)
        {
            if (nWheelPieceType == 13)
            {
                CEventKnockOffBike event(this, m_vecMoveSpeed, m_vecDamageNormal, 0.0f, 0.0f, WEAPONTYPE_RAMMEDBYCAR, 0,
                                         0, NULL, true, false);
                pDriver->GetPedIntelligence()->AddEvent(event, false);
                if (pPassengers[0])
                {
                    CEventKnockOffBike event(this, m_vecMoveSpeed, m_vecDamageNormal, 0.0f, 0.0f,
                                             WEAPONTYPE_RAMMEDBYCAR, 0, 0, NULL, false, false);
                    pPassengers[0]->GetPedIntelligence()->AddEvent(event, false);
                }
            }
            else
            {
                ApplyTurnForce(2.0f * fBikeBurstForceMult * m_fTurnMass * GetMatrix().GetRight(),
                               GetMatrix().GetForward());
            }
        }
    }

    return bBurstTyre;
}

void CBike::DoBurstAndSoftGroundRatios()
{
    int nWheelLine1 = 0, nWheelLine2 = 1;
    bool aWheelOk[4] = {true, true, true, true};

    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
    float fForwardSpeed = CMaths::Abs(DotProduct(m_vecMoveSpeed, GetMatrix().GetForward()));

    for (int32 i = 0; i < 2; i++)
    {
        if (i == 1)
        {
            nWheelLine1 = 2;
            nWheelLine2 = 3;
        }

        switch (m_nWheelStatus[i])
        {
        case 2:
            m_aWheelRatios[nWheelLine1] = 1.0f;
            m_aWheelRatios[nWheelLine2] = 1.0f;
            aWheelOk[nWheelLine1] = false;
            aWheelOk[nWheelLine2] = false;
            break;
        case 1:
            if (CGeneral::GetRandomNumberInRange(0, (uint32)(fForwardSpeed * 40.0f) + 98) < 100)
            {
                float fWheelRatioAdd =
                    0.2f * (m_fLineLength[nWheelLine1] - m_fSuspensionLength[nWheelLine1]) / m_fLineLength[nWheelLine1];

                m_aWheelRatios[nWheelLine1] = CMaths::Min(m_aWheelRatios[nWheelLine1] + fWheelRatioAdd, 1.0f);
                m_aWheelRatios[nWheelLine2] = CMaths::Min(m_aWheelRatios[nWheelLine2] + fWheelRatioAdd, 1.0f);
            }
            aWheelOk[nWheelLine1] = false;
            aWheelOk[nWheelLine2] = false;
            break;
        default:
            if ((m_aWheelRatios[nWheelLine1] < 1.0f && m_aWheelColPoints[nWheelLine1].GetSurfaceTypeB() == 178) ||
                (m_aWheelRatios[nWheelLine2] < 1.0f && m_aWheelColPoints[nWheelLine2].GetSurfaceTypeB() == 178))
            {
                float fBumpAngle = 1.5f / (pModelInfo->GetWheelScale(i == 0) * 0.5f);

                if (fForwardSpeed > 0.3f)
                    fBumpAngle *= fForwardSpeed / 0.3f;

                float fWheelAngleFrac = m_aWheelPitchAngles[i] / fBumpAngle;
                fWheelAngleFrac -= CMaths::Floor(fWheelAngleFrac);

                float fNewWheelAngleFrac =
                    (m_aWheelPitchAngles[i] + m_aWheelAngularVelocity[i] * CTimer::GetTimeStep()) / fBumpAngle;
                fNewWheelAngleFrac -= CMaths::Floor(fNewWheelAngleFrac);

                if ((m_aWheelAngularVelocity[i] > 0.0f && fNewWheelAngleFrac < fWheelAngleFrac) ||
                    (m_aWheelAngularVelocity[i] < 0.0f && fNewWheelAngleFrac > fWheelAngleFrac))
                {
                    float fWheelRatioAdd = 0.3f * (m_fLineLength[nWheelLine1] - m_fSuspensionLength[nWheelLine1]) /
                                           m_fLineLength[nWheelLine1];

                    m_aWheelRatios[nWheelLine1] = CMaths::Max(m_aWheelRatios[nWheelLine1] - fWheelRatioAdd, 0.2f);
                    m_aWheelRatios[nWheelLine2] = CMaths::Max(m_aWheelRatios[nWheelLine2] - fWheelRatioAdd, 0.2f);
                }
                aWheelOk[nWheelLine1] = false;
                aWheelOk[nWheelLine2] = false;
            }
            break;
        }
    }

    for (int32 i = 0; i < 4; i++)
    {
        if (aWheelOk[i] && m_aWheelRatios[i] < 1.0f &&
            g_surfaceInfos.GetAdhesionGroup(m_aWheelColPoints[i].GetSurfaceTypeB()) == 4 && GetModelIndex() != 432)
        {
            float fSinkRatio = 0.25f;
            if (hFlagsLocal & HF_OFFROAD_ABILITIES_X2)
                fSinkRatio = 0.1f;
            else if (hFlagsLocal & HF_OFFROAD_ABILITIES)
                fSinkRatio = 0.15f;

            m_aWheelRatios[i] +=
                (m_fLineLength[i] - m_fSuspensionLength[i]) *
                (fSinkRatio * CMaths::Max(0.4f, 1.0f - 0.7f * fForwardSpeed / 0.3f - 0.7f * CWeather::WetRoads)) /
                m_fLineLength[i];
            m_aWheelRatios[i] = CMaths::Min(m_aWheelRatios[i], 1.0f);
        }
    }
}

void CBike::DoSoftGroundResistance(uint32 &nProcContFlags)
{
    if ((m_aWheelRatios[0] < 1.0f && g_surfaceInfos.GetAdhesionGroup(m_aWheelColPoints[0].GetSurfaceTypeB()) == 4) ||
        (m_aWheelRatios[1] < 1.0f && g_surfaceInfos.GetAdhesionGroup(m_aWheelColPoints[1].GetSurfaceTypeB()) == 4) ||
        (m_aWheelRatios[2] < 1.0f && g_surfaceInfos.GetAdhesionGroup(m_aWheelColPoints[2].GetSurfaceTypeB()) == 4) ||
        (m_aWheelRatios[3] < 1.0f && g_surfaceInfos.GetAdhesionGroup(m_aWheelColPoints[3].GetSurfaceTypeB()) == 4))
    {
        CVector vecThisSpeed = m_vecMoveSpeed - DotProduct(m_vecMoveSpeed, GetMatrix().GetUp()) * GetMatrix().GetUp();
        if (GetGasPedal() > 0.3f)
        {
            if (vecThisSpeed.MagnitudeSqr() < 0.3f * 0.3f)
                nProcContFlags += 4;

            vecThisSpeed -= DotProduct(vecThisSpeed, GetMatrix().GetForward()) * GetMatrix().GetForward();
        }

        ApplyMoveForce(-0.02f * m_fMass * CTimer::GetTimeStep() * vecThisSpeed);
    }
    else if ((m_aWheelRatios[0] < 1.0f && m_aWheelColPoints[0].GetSurfaceTypeB() == 178) ||
             (m_aWheelRatios[1] < 1.0f && m_aWheelColPoints[1].GetSurfaceTypeB() == 178) ||
             (m_aWheelRatios[2] < 1.0f && m_aWheelColPoints[2].GetSurfaceTypeB() == 178) ||
             (m_aWheelRatios[3] < 1.0f && m_aWheelColPoints[3].GetSurfaceTypeB() == 178))
    {
        CVector vecThisSpeed = m_vecMoveSpeed - DotProduct(m_vecMoveSpeed, GetMatrix().GetUp()) * GetMatrix().GetUp();

        ApplyMoveForce(-CVehicle::ms_fRailTrackResistance * m_fMass * CTimer::GetTimeStep() * vecThisSpeed);
    }
}

void CBike::Fix()
{
    m_nVehicleFlags.bIsDamaged = false;
    m_nBikeFlags.bEngineOnFire = false;

    m_nWheelStatus[0] = 0;
    m_nWheelStatus[1] = 0;
}

void CBike::SetupDamageAfterLoad()
{
}

void CBike::PlayCarHorn()
{
    UInt32 r;

    if (IsAlarmActivated())
        return;
    if (m_cHorn != 0)
        return;
    if (m_NoHornCount)
    {
        m_NoHornCount--;
        return;
    }

    m_NoHornCount = (CGeneral::GetRandomNumber() & 127) + 150;

    r = m_NoHornCount & 7;

    if (r < 2)
    {
        m_cHorn = 45;
    }
    else if (r < 4)
    {
        if (pDriver && AutoPilot.SlowingDownForCar)
            pDriver->Say(22, 0, 1.0f, false, false, false);
        m_cHorn = 45;
    }
    else
    {
        if (pDriver)
            pDriver->Say(22, 0, 1.0f, false, false, false);
    }
}

void CBike::PlayHornIfNecessary()
{
    if (AutoPilot.SlowingDownForPed || AutoPilot.SlowingDownForCar)
        PlayCarHorn();
}

void CBike::PlaceOnRoadProperly()
{
    CVector FrontPoint, RearPoint;
    CVector VecAlongLength, ResultCoors;
    float Elevation, SinElevation, CosElevation;
    CColPoint TestColPoint;
    CEntity *TestEntity;
    CVector Up, HighPoint;
    float CarLengthFront = GetColModel().GetBoundBoxMax().y;
    float CarLengthRear = GetColModel().GetBoundBoxMin().y;

    VecAlongLength = GetMatrix().GetForward();

    RearPoint.x = GetPosition().x + VecAlongLength.x * CarLengthRear;
    RearPoint.y = GetPosition().y + VecAlongLength.y * CarLengthRear;

    FrontPoint.x = GetPosition().x + VecAlongLength.x * CarLengthFront;
    FrontPoint.y = GetPosition().y + VecAlongLength.y * CarLengthFront;

    FrontPoint.z = GetPosition().z - 5.0f;
    HighPoint = FrontPoint;
    HighPoint.z = GetPosition().z + 5.0f;

    if (CWorld::ProcessVerticalLine(HighPoint, FrontPoint.z, TestColPoint, TestEntity, true, false, false, false, false,
                                    false, NULL))
    {
        FrontPoint.z = TestColPoint.GetPosition().z;
        StoredCollPolys[0].lighting = TestColPoint.GetLightingB();
        pEntityWeAreOnForVisibilityCheck = TestEntity;

        m_nFlags.bTunnel = TestEntity->m_nFlags.bTunnel;
        m_nFlags.bTunnelTransition = TestEntity->m_nFlags.bTunnelTransition;
    }
    else
    {
        FrontPoint.z = GetPosition().z;
    }

    RearPoint.z = GetPosition().z - 5.0f;
    HighPoint = RearPoint;
    HighPoint.z = GetPosition().z + 5.0f;

    if (CWorld::ProcessVerticalLine(HighPoint, RearPoint.z, TestColPoint, TestEntity, true, false, false, false, false,
                                    false, NULL))
    {
        RearPoint.z = TestColPoint.GetPosition().z;
        StoredCollPolys[1].lighting = TestColPoint.GetLightingB();
        pEntityWeAreOnForVisibilityCheck = TestEntity;

        m_nFlags.bTunnel = TestEntity->m_nFlags.bTunnel;
        m_nFlags.bTunnelTransition = TestEntity->m_nFlags.bTunnelTransition;
    }
    else
    {
        RearPoint.z = GetPosition().z;
    }

    Elevation = CMaths::ATan((FrontPoint.z - RearPoint.z) / (CarLengthFront - CarLengthRear));

    GetMatrix().xx = (FrontPoint.y - RearPoint.y) / (CarLengthFront - CarLengthRear);
    GetMatrix().yx = -(FrontPoint.x - RearPoint.x) / (CarLengthFront - CarLengthRear);
    GetMatrix().zx = 0.0f;
    CosElevation = CMaths::Cos(Elevation);
    GetMatrix().xy = -CosElevation * GetMatrix().yx;
    GetMatrix().yy = CosElevation * GetMatrix().xx;
    SinElevation = CMaths::Sin(Elevation);
    GetMatrix().zy = SinElevation;

    Up = CrossProduct(GetMatrix().GetRight(), GetMatrix().GetForward());
    GetMatrix().xz = Up.x;
    GetMatrix().yz = Up.y;
    GetMatrix().zz = Up.z;

    ResultCoors = (FrontPoint + RearPoint) * 0.5f;

    ResultCoors.z += GetHeightAboveRoad();

    SetPosition(ResultCoors);
}

void CBike::CalculateLeanMatrix()
{
    if (m_bLeanMatrix)
        return;

    CMatrix matTemp;
    matTemp.SetRotateX(CMaths::Abs(RideAnimData.m_fLeanAngle) * -0.05f);
    matTemp.RotateY(RideAnimData.m_fLeanAngle);
    m_LeanMatrix = GetMatrix();
    m_LeanMatrix *= matTemp;

    CVector vecDrop =
        GetMatrix().GetUp() * GetColModel().GetBoundBoxMin().z * (1.0f - CMaths::Cos(RideAnimData.m_fLeanAngle));
    m_LeanMatrix.tx += vecDrop.x;
    m_LeanMatrix.ty += vecDrop.y;
    m_LeanMatrix.tz += vecDrop.z;

    m_bLeanMatrix = true;
}

bool CBike::IsRoomForPedToLeaveCar(uint32 nDoor, CVector *pvecCarJackOffset)
{
    return true;
}

void CBike::ProcessDrivingAnims(CPed *pPed, bool8 playRadioAnim)
{
    if (!m_nFlags.bOffscreen || GetStatus() == STATUS_PLAYER)
        ProcessRiderAnims(pPed, this, &RideAnimData, pBikeHandling, 0);
}

void CBike::GetCorrectedWorldDoorPosition(CVector &vecPosToRunTo, CVector vecAnimOffset, CVector vecSeatPos)
{
    CVector vecRight = CrossProduct(GetMatrix().GetForward(), CVector(0.0f, 0.0f, 1.0f));
    CVector vecUp = CrossProduct(vecRight, GetMatrix().GetForward());

    float fUpRight = DotProduct(GetMatrix().GetUp(), vecRight);
    CColModel &colModel = GetColModel();
    float fRightAdjust = 0.0f;
    if (colModel.GetBoundBoxMax().z > colModel.GetBoundBoxMax().x)
        fRightAdjust = colModel.GetBoundBoxMax().z - colModel.GetBoundBoxMax().x;

    vecPosToRunTo = CVector(0.0f, 0.0f, 0.0f);

    vecPosToRunTo += GetMatrix().GetForward() * (vecSeatPos.y - vecAnimOffset.y);

    vecPosToRunTo += vecRight * (vecSeatPos.x - vecAnimOffset.x + fUpRight * fRightAdjust);

    vecPosToRunTo += vecUp * (vecSeatPos.z - vecAnimOffset.z);

    vecPosToRunTo += GetPosition();
}

CVector vecBmxHandleBarPos(0.25f, 0.29f, 0.525f);
CVector vecMtbHandleBarPos(0.25f, 0.29f, 0.525f);
CVector vecChopperHandleBarPos(0.25f, 0.21f, 0.69f);
CVector vecTweakHandleBarPos(0.0f, -0.04f, 0.04f);
CVector vecTweakHandleBarPos2(-0.075f, -0.03f, 0.0f);

float CBike::FindWheelWidth(bool bRear)
{
    return 0.15f;
}
