#include "Trailer.h"
#include "../Audio/AEVehicleAudioEntity.h"
#include "../Collision/ColModel.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Maths/Maths.h"
#include "../Core/Timer.h"
#include "../Core/World.h"
#include "../Control/record.h"
#include "../ModelInfo/VehicleModelInfo.h"

float CTrailer::m_fTrailerSuspensionForce = 1.5f;
float CTrailer::m_fTrailerDampingForce = 0.1f;

CTrailer::CTrailer(int nModelIndex, UInt8 CreatedBy) : CAutomobile(nModelIndex, CreatedBy, false)
{
    m_vehicleType = VEHICLE_TYPE_TRAILER;

    m_aSupportRatios[0] = 1.0f;
    m_aSupportRatios[1] = 1.0f;
    m_fSupportExtension = 1.0f;
    m_fSupportMinRatio = 1.0f;

    if (GetModelIndex() == 606 || GetModelIndex() == 607)
    {
        m_fSupportExtension = -1000.0f;
    }

    SetupSuspensionLines();

    SetStatus(STATUS_ABANDONED);
}

CTrailer::~CTrailer()
{
}

float TRAILER_TOWED_MINRATIO = 0.9f;

void CTrailer::ProcessControl()
{
    CAutomobile::ProcessControl();

    if (m_nFlags.bWasPostponed)
    {
        return;
    }

    if (m_fSupportExtension == -1000.0f)
    {
        return;
    }

    if (m_pTowingVehicle && m_fSupportExtension > 0.0f)
    {
        m_fSupportExtension = CMaths::Max(m_fSupportExtension + CTimer::GetTimeStep() * -0.002f, 0.0f);
    }
    else if (m_fSupportExtension < 1.0f && !m_pTowingVehicle)
    {
        if (m_fSupportExtension > 0.1f)
        {
            m_fSupportExtension = CMaths::Min(m_fSupportExtension + CTimer::GetTimeStep() * 0.002f, 1.0f);
        }
        else
        {
            m_fSupportExtension += CTimer::GetTimeStep() * 0.0005f;
        }

        m_nNoOfStaticFrames = 0;
    }

    if (GetStatus() == 10 || GetStatus() == 11)
    {
        m_fSupportMinRatio = MAX(TRAILER_TOWED_MINRATIO, m_fSupportExtension);
    }
    else
    {
        m_fSupportMinRatio = m_fSupportExtension;
    }

    m_aSupportRatios[0] = m_fSupportMinRatio;
    m_aSupportRatios[1] = m_fSupportMinRatio;
}

bool CTrailer::ProcessAI(uint32 &nProcContFlags)
{
    bool nReturnValue = CAutomobile::ProcessAI(nProcContFlags);

    if (GetStatus() == STATUS_ABANDONED && (m_fSupportExtension > 0.5f || m_fSupportExtension == -1000.0f))
    {
        ScanForTowLink();
    }
    else if (GetStatus() == 10 && m_pTowingVehicle)
    {
        if (m_fSupportExtension == -1000.0f)
        {
            float fHeadingDiff = m_pTowingVehicle->GetHeading();
            float fThisHeading = GetHeading();

            if (fHeadingDiff > fThisHeading + PI)
            {
                fHeadingDiff -= TWOPI;
            }
            else if (fHeadingDiff < fThisHeading - PI)
            {
                fHeadingDiff += TWOPI;
            }

            SetSteerAngle(fHeadingDiff - fThisHeading);
        }
        else
        {
            SetBrakePedal(m_pTowingVehicle->GetBrakePedal());
        }
    }

    return nReturnValue;
}

void CTrailer::ResetSuspension()
{
    CAutomobile::ResetSuspension();

    m_aSupportRatios[0] = 1.0f;
    m_aSupportRatios[1] = 1.0f;

    if (m_pTowingVehicle && m_fSupportExtension > -1000.0f)
    {
        m_fSupportExtension = 0.0f;
    }
    else
    {
        m_fSupportExtension = 1.0f;
    }
}

bool CTrailer::GetTowHitchPos(CVector &vecResult, bool bGenericPosOk, CVehicle *pVeh)
{
    CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());

    vecResult = pModelInfo->GetPosnOnVehicle(VEHICLE_HOOKUP_POSN);

    if (pVeh && pVeh->GetModelIndex() == 525)
    {
        return false;
    }

    if (vecResult.x != 0.0f || vecResult.y != 0.0f || vecResult.z != 0.0f)
    {
        vecResult = GetMatrix() * vecResult;

        return true;
    }

    if (bGenericPosOk)
    {
        vecResult.x = 0.0f;
        vecResult.y = pModelInfo->GetColModel().GetBoundBoxMax().y + 1.0f;
        vecResult.z = 0.5f - m_fHeightAboveRoad;

        vecResult = GetMatrix() * vecResult;

        return true;
    }

    return false;
}

bool CTrailer::GetTowBarPos(CVector &vecResult, bool bGenericPosOk, CVehicle *pVeh)
{
    if (bGenericPosOk || GetModelIndex() == 606 || GetModelIndex() == 607)
    {
        vecResult.x = 0.0f;
        vecResult.y = CModelInfo::GetModelInfo(GetModelIndex())->GetColModel().GetBoundBoxMin().y + 0.05f;
        vecResult.z = 0.5f - m_fHeightAboveRoad;

        vecResult = GetMatrix() * vecResult;

        return true;
    }

    return false;
}

bool CTrailer::BreakTowLink()
{
    if (m_pTowingVehicle)
    {
        m_pTowingVehicle->m_VehicleAudioEntity.AddAudioEvent(114, 0.0f);

        if (m_pTowingVehicle)
        {
            if (m_pTowingVehicle->m_pVehicleBeingTowed)
            {
                m_pTowingVehicle->m_pVehicleBeingTowed->CleanUpOldReference((CEntity **)&m_pTowingVehicle->m_pVehicleBeingTowed);
                m_pTowingVehicle->m_pVehicleBeingTowed = NULL;
            }

            m_pTowingVehicle->CleanUpOldReference((CEntity **)&m_pTowingVehicle);
            m_pTowingVehicle = NULL;
        }
    }

    if (GetStatus() == 10 || GetStatus() == 11)
    {
        SetStatus(STATUS_ABANDONED);

        return true;
    }

    return false;
}

float RELINK_TRAILER_DIFF_LIMIT_XY = 0.48f;
float RELINK_TRAILER_DIFF_LIMIT_Z = 1.0f;

void CTrailer::ScanForTowLink()
{
    if (m_pTowingVehicle)
    {
        return;
    }

    if (CVehicleRecording::IsPlaybackGoingOnForCar(this))
    {
        return;
    }

    if (GetModelIndex() == 610)
    {
        return;
    }

    CVector vecTowBarPos(0.0f, 0.0f, 0.0f), vecTowHitchPos(0.0f, 0.0f, 0.0f);

    if (GetTowHitchPos(vecTowHitchPos, false, this))
    {
        CEntity *ppResults[16];
        int16 nNum, i;

        CWorld::FindObjectsInRange(vecTowHitchPos, 10.0f, true, &nNum, 16, ppResults, false, true, false, false, false);

        for (i = 0; i < nNum; i++)
        {
            CVehicle *pVehicle = (CVehicle *)ppResults[i];

            if (pVehicle != this && pVehicle->GetTowBarPos(vecTowBarPos, false, this))
            {
                CVector vecDiff = vecTowHitchPos - vecTowBarPos;

                if (vecDiff.Magnitude2D() < RELINK_TRAILER_DIFF_LIMIT_XY &&
                    CMaths::Abs(vecDiff.z) < RELINK_TRAILER_DIFF_LIMIT_Z)
                {
                    SetTowLink(pVehicle, false);

                    return;
                }
            }
        }
    }
}
