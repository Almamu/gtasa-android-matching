// Doesn't match yet (13 of 15 functions match):
// - CDoor::Process is 1100 bytes against the original's 1104. The locals follow the DWARF; what's left is block
//   layout: ours hoists the m_fAngVel load above `Abs(fAngVel) > 0.001f || Abs(m_fAngVel) > 0.001f` and if-converts
//   the second test (the original reloads it in the add block), and lays out the open/closed clamp with the
//   `fOpen >= fClosed` branch first (the original branches on `fOpen < fClosed`). Split ifs, ternaries, a bool and
//   `!(a < b)` spellings didn't change either.
// - CBouncingPanel::ProcessPanel is the same size: the `m_vecBounceAngle += m_vecBounceTurnSpeed * time step` z
//   product is commuted (ts * z against z * ts); config/nonmatching.csv can take it once Process matches.
#include "door.h"
#include "Automobile.h"
#include "Vehicle.h"
#include "../Core/Camera.h"
#include "../Core/General.h"
#include "../Core/Timer.h"
#include "../Maths/Maths.h"
#include "../Maths/matrix.h"
#include "../ModelInfo/VehicleModelInfo.h"

float CDoor::DOOR_SPEED_MAX_CAPPED = 0.5f;
float CBouncingPanel::BOUNCE_SPRING_DAMP_MULT = 0.95f;
float CBouncingPanel::BOUNCE_SPRING_RETURN_MULT = 0.1f;
float CBouncingPanel::BOUNCE_VEL_CHANGE_LIMIT = 0.1f;
float CBouncingPanel::BOUNCE_HANGING_DAMP_MULT = 0.98f;
float CBouncingPanel::BOUNCE_HANGING_RETURN_MULT = 0.02f;

bool CDoor::Process(CVehicle *pVehicle, CVector &vecOldMoveSpeed, CVector &vecOldTurnSpeed, CVector &vecOffset)
{
    bool bDoorBounced = false;

    CVector vecVelocity = pVehicle->GetSpeed(vecOffset);
    CVector vecOldVelocity = CrossProduct(vecOldTurnSpeed, vecOffset) + vecOldMoveSpeed;

    CVector vecAcceleration = vecVelocity - vecOldVelocity;
    vecAcceleration.z += CTimer::GetTimeStep() * ((m_nDirn & 0x20) ? 0.0016f : 0.008f);

    CMatrix mat(pVehicle->GetMatrix());
    vecAcceleration = Multiply3x3(vecAcceleration, mat);

    CVector vecDirn(0.0f, 0.0f, 0.0f);
    uint8 nDirn = m_nDirn & 15;
    switch (nDirn)
    {
    case 0:
        vecDirn.x = 1.0f;
        break;
    case 1:
        vecDirn.y = 1.0f;
        break;
    case 2:
        vecDirn.z = 1.0f;
        break;
    case 3:
        vecDirn.x = -1.0f;
        break;
    case 4:
        vecDirn.y = -1.0f;
        break;
    case 5:
        vecDirn.z = -1.0f;
        break;
    }

    float fSin = CMaths::Sin(m_fAngle);
    float fCos = CMaths::Cos(m_fAngle);
    float fAngVel;

    switch (m_nAxis)
    {
    case 2:
        vecDirn = CVector(fCos * vecDirn.x - fSin * vecDirn.y, fSin * vecDirn.x + fCos * vecDirn.y, vecDirn.z);
        fAngVel = CrossProduct(vecAcceleration, vecDirn).z;
        break;
    case 0:
        vecDirn = CVector(vecDirn.x, fCos * vecDirn.y - fSin * vecDirn.z, fSin * vecDirn.y + fCos * vecDirn.z);
        fAngVel = CrossProduct(vecAcceleration, vecDirn).x;
        break;
    }

    if (m_nDirn & 0x40)
    {
        if (TheCamera.m_WideScreenOn ||
            (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR && ((CAutomobile *)pVehicle)->nNoOfContactWheels == 0))
            m_fAngVel = fAngVel * 0.0f + m_fAngVel;
        else
            m_fAngVel = fAngVel * 0.025f + m_fAngVel;

        {
            float fRate = 0.98f;
            if (TheCamera.m_WideScreenOn || (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR &&
                                             ((CAutomobile *)pVehicle)->nNoOfContactWheels == 0))
                fRate = 0.95f;

            m_fAngVel =
                m_fAngVel * CMaths::Pow(fRate, CTimer::GetTimeStep()) + m_fAngle * -0.06f * CTimer::GetTimeStep();
        }
    }
    else
    {
        if (CMaths::Abs(fAngVel) > 0.001f || CMaths::Abs(m_fAngVel) > 0.001f)
            m_fAngVel += fAngVel;

        if (pVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BOAT)
            m_fAngVel *= 0.98f;
        else if (pVehicle->GetModelIndex() == 544)
            m_fAngVel = m_fAngVel * 0.92f + m_fAngle * -0.01f * CTimer::GetTimeStep();
        else
            m_fAngVel *= 0.97f;
    }

    float fCapSpeed = DOOR_SPEED_MAX_CAPPED;
    if (m_nDirn & 0x40)
        fCapSpeed = 0.02f;
    else if (m_nDirn & 0x100)
        fCapSpeed = 0.05f;

    if (m_fAngVel > fCapSpeed)
        m_fAngVel = fCapSpeed;
    else if (m_fAngVel < -fCapSpeed)
        m_fAngVel = -fCapSpeed;

    m_fAngle += m_fAngVel;

    if (!(m_nDirn & 0x80))
        m_nDoorState = 0;

    bool bPosOpenRotation = m_fOpenAngle >= m_fClosedAngle;

    if ((!bPosOpenRotation && m_fAngle < m_fOpenAngle) || (bPosOpenRotation && m_fAngle > m_fOpenAngle))
    {
        m_fAngle = m_fOpenAngle;
        m_fAngVel *= -0.8f;
        if (!(m_nDirn & 0x80))
            m_nDoorState = 1;
    }
    else if ((!bPosOpenRotation && m_fAngle > m_fClosedAngle) || (bPosOpenRotation && m_fAngle < m_fClosedAngle))
    {
        m_fAngle = m_fClosedAngle;
        if ((m_nDirn & 0x90) == 0x10 && CMaths::Abs(m_fAngVel) > 0.1f)
        {
            m_fAngVel = 0.0f;
            m_nDoorState = 4;
            bDoorBounced = true;
        }
        else
        {
            m_fAngVel *= (m_nDirn & 0x20) ? -0.9f : -0.4f;
            if (!(m_nDirn & 0x80))
                m_nDoorState = 2;
        }
    }

    return bDoorBounced;
}

bool CDoor::ProcessImpact(CVehicle *pVehicle, CVector &vecOldMoveSpeed, CVector &vecOldTurnSpeed, CVector &vecOffset)
{
    CVector vecVelocity = pVehicle->GetSpeed(vecOffset);
    CVector vecOldVelocity = CrossProduct(vecOldTurnSpeed, vecOffset) + vecOldMoveSpeed;

    CVector vecAcceleration = vecVelocity - vecOldVelocity;

    CMatrix mat(pVehicle->GetMatrix());

    CVector vecDirection;
    uint8 nDirn = m_nDirn & 15;
    switch (nDirn)
    {
    case 0:
        vecDirection = pVehicle->GetMatrix().GetRight();
        break;
    case 1:
        vecDirection = pVehicle->GetMatrix().GetForward();
        break;
    case 2:
        vecDirection = pVehicle->GetMatrix().GetUp();
        break;
    case 3:
        vecDirection = -pVehicle->GetMatrix().GetRight();
        break;
    case 4:
        vecDirection = -pVehicle->GetMatrix().GetForward();
        break;
    case 5:
        vecDirection = -pVehicle->GetMatrix().GetUp();
        break;
    }

    float fAngVel;
    switch (m_nAxis)
    {
    case 2:
        fAngVel = CrossProduct(vecAcceleration, vecDirection).z;
        break;
    case 0:
        fAngVel = CrossProduct(vecAcceleration, vecDirection).x;
        break;
    }

    const float POP_OPEN_DOOR_ACCEL_LIMIT = 0.1f;
    float fLimit = CGeneral::GetRandomNumberInRange(0.75f, 1.5f) * POP_OPEN_DOOR_ACCEL_LIMIT;

    bool bPosOpenRotation = m_fOpenAngle >= m_fClosedAngle;

    if (bPosOpenRotation && fAngVel > fLimit)
        return true;
    else if (!bPosOpenRotation && fAngVel < -fLimit)
        return true;

    return false;
}

void CDoor::Open(float fAngRatio)
{
    m_fPrevAngle = m_fAngle;

    if (fAngRatio < 1.0f)
    {
        m_fAngle = m_fOpenAngle * fAngRatio;
        if (m_fAngle == 0.0f)
            m_fAngVel = 0.0f;
    }
    else
    {
        m_fAngle = m_fOpenAngle;
        if (!(m_nDirn & 0x80))
            m_nDoorState = 1;
    }
}

float CDoor::GetAngleOpenRatio() const
{
    if (RetAngleWhenOpen() != 0.0f)
        return RetDoorAngle() / RetAngleWhenOpen();

    return 0.0f;
}

bool CDoor::IsClosed() const
{
    return RetDoorAngle() == RetAngleWhenClosed();
}

bool CDoor::IsFullyOpen() const
{
    if (CMaths::Abs(RetAngleWhenOpen()) - 0.5 <= CMaths::Abs(RetDoorAngle()))
        return true;

    return false;
}

bool CTrainDoor::IsClosed() const
{
    return RetDoorTrans() == RetTranslationWhenClosed();
}

bool CTrainDoor::IsFullyOpen() const
{
    if (CMaths::Abs(RetTranslationWhenOpen()) - 0.5 <= CMaths::Abs(RetDoorTrans()))
        return true;

    return false;
}

bool CTrainDoor::IsInUse()
{
    float fDiff = m_fPrevTrans - m_fTrans;
    m_fPrevTrans = m_fTrans;
    return CMaths::Abs(fDiff) > 0.002f;
}

float CTrainDoor::RetTranslationWhenClosed() const
{
    if (CMaths::Abs(fMinTrans) > CMaths::Abs(fMaxTrans))
        return fMaxTrans;

    return fMinTrans;
}

float CTrainDoor::RetTranslationWhenOpen() const
{
    if (CMaths::Abs(fMinTrans) > CMaths::Abs(fMaxTrans))
        return fMinTrans;

    return fMaxTrans;
}

void CTrainDoor::Open(float fRatio)
{
    m_fPrevTrans = m_fTrans;

    float fOpen = RetTranslationWhenOpen();

    if (fRatio < 1.0f)
        m_fTrans = fOpen * fRatio;
    else
    {
        m_nDoorState = 1;
        m_fTrans = fOpen;
    }
}

void CBouncingPanel::ResetPanel()
{
    m_nComponentIndex = -1;
}

void CBouncingPanel::SetPanel(int16 nIndex, int16 nAxis, float fMult)
{
    m_nComponentIndex = nIndex;
    m_nBounceAxis = nAxis;
    m_fBounceApplyMult = fMult;

    m_vecBounceAngle = CVector(0.0f, 0.0f, 0.0f);
    m_vecBounceTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
}

void CBouncingPanel::ProcessPanel(CVehicle *pVehicle, RwFrame *pNode, CVector vecOldMoveSpeed, CVector vecOldTurnSpeed,
                                  float fReturnMult, float fDampMult)
{
    CMatrix matrix(RwFrameGetMatrix(pNode), false);
    CVector vecOffset = Multiply3x3(pVehicle->GetMatrix(), matrix.GetTranslate());

    CVector vecVelocity = pVehicle->GetSpeed(vecOffset);
    CVector vecOldVelocity = CrossProduct(vecOldTurnSpeed, vecOffset) + vecOldMoveSpeed;
    CVector vecAccel = vecVelocity - vecOldVelocity;
    vecAccel = Multiply3x3(vecAccel, pVehicle->GetMatrix());

    switch ((uint16)m_nBounceAxis)
    {
    case 0:
        m_vecBounceTurnSpeed.y += m_fBounceApplyMult * CMaths::Min(BOUNCE_VEL_CHANGE_LIMIT,
                                                                   CMaths::Max(vecAccel.z, -BOUNCE_VEL_CHANGE_LIMIT));
        m_vecBounceTurnSpeed.z += m_fBounceApplyMult * CMaths::Min(BOUNCE_VEL_CHANGE_LIMIT,
                                                                   CMaths::Max(vecAccel.y, -BOUNCE_VEL_CHANGE_LIMIT));
        break;
    case 1:
        m_vecBounceTurnSpeed.x += m_fBounceApplyMult * CMaths::Min(BOUNCE_VEL_CHANGE_LIMIT,
                                                                   CMaths::Max(vecAccel.z, -BOUNCE_VEL_CHANGE_LIMIT));
        m_vecBounceTurnSpeed.z += m_fBounceApplyMult * CMaths::Min(BOUNCE_VEL_CHANGE_LIMIT,
                                                                   CMaths::Max(vecAccel.y, -BOUNCE_VEL_CHANGE_LIMIT));
        break;
    case 2:
        m_vecBounceTurnSpeed.x += m_fBounceApplyMult * CMaths::Min(BOUNCE_VEL_CHANGE_LIMIT,
                                                                   CMaths::Max(vecAccel.y, -BOUNCE_VEL_CHANGE_LIMIT));
        m_vecBounceTurnSpeed.y += m_fBounceApplyMult * CMaths::Min(BOUNCE_VEL_CHANGE_LIMIT,
                                                                   CMaths::Max(vecAccel.x, -BOUNCE_VEL_CHANGE_LIMIT));
        break;
    }

    if (fReturnMult > -1.0f && fDampMult > -1.0f)
    {
        m_vecBounceTurnSpeed -= m_vecBounceAngle * fReturnMult * CTimer::GetTimeStep();
    }
    else if (m_nBounceAxis == 2)
    {
        m_vecBounceTurnSpeed -= BOUNCE_HANGING_RETURN_MULT * m_vecBounceAngle * CTimer::GetTimeStep();
        fDampMult = BOUNCE_HANGING_DAMP_MULT;
    }
    else
    {
        m_vecBounceTurnSpeed -= BOUNCE_SPRING_RETURN_MULT * m_vecBounceAngle * CTimer::GetTimeStep();
        fDampMult = BOUNCE_SPRING_DAMP_MULT;
    }

    m_vecBounceTurnSpeed *= CMaths::Pow(fDampMult, CTimer::GetTimeStep());
    m_vecBounceAngle += m_vecBounceTurnSpeed * CTimer::GetTimeStep();

    switch ((uint16)m_nBounceAxis)
    {
    case 0:
        matrix.yx = m_vecBounceAngle.z;
        matrix.zx = m_vecBounceAngle.y;
        break;
    case 1:
        matrix.xy = m_vecBounceAngle.z;
        matrix.zy = m_vecBounceAngle.x;
        break;
    case 2:
        matrix.yz = m_vecBounceAngle.x;
        matrix.xz = m_vecBounceAngle.y;
        break;
    }

    matrix.UpdateRW();
}
