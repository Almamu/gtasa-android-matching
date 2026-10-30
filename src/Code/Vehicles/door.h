#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../../RWMBR/SDK/src/baframe.h"

class CVector;
class CVehicle;

class CTrainDoor
{
public:
    float fMaxTrans;
    float fMinTrans;
    bool bPositive;
    UInt8 m_nDoorState;
    uint8 nAxes;
    float m_fTrans;
    float m_fPrevTrans;
    float m_fTransVel;
    CTrainDoor();
    void Init(float, float, bool, uint8);
    void Process(CVehicle *);
    void Open(float fRatio);
    float RetDoorTransVel() const;
    float RetDoorTrans() const { return m_fTrans; }
    float RetTranslationWhenClosed() const;
    float RetTranslationWhenOpen() const;
    bool IsClosed() const;
    bool IsFullyOpen() const;
    bool IsInUse();
    uint8 RetAxes() const;
    UInt8 RetDoorState() const;
};

class CDoor
{
public:
    float m_fOpenAngle;
    float m_fClosedAngle;
    uint16 m_nDirn;
    uint8 m_nAxis;
    uint8 m_nDoorState;
    float m_fAngle;
    float m_fPrevAngle;
    float m_fAngVel;
    static float DOOR_SPEED_MAX_CAPPED;
    CDoor()
    {
        m_fOpenAngle = 0.0f;
        m_fClosedAngle = 0.0f;
        m_nDirn = 0;
        m_nAxis = 0;
        m_nDoorState = 0;
        m_fAngle = 0.0f;
        m_fPrevAngle = 0.0f;
        m_fAngVel = 0.0f;
    }
    void Init(float fOpen, float fClosed, uint8 nDirn, uint8 nAxis, uint16 nExtraFlags)
    {
        m_fOpenAngle = fOpen;
        m_fClosedAngle = fClosed;
        m_nAxis = nAxis;
        m_nDirn = nDirn | nExtraFlags;
    }
    bool Process(CVehicle *pVehicle, CVector &vecOldMoveSpeed, CVector &vecOldTurnSpeed, CVector &vecOffset);
    bool ProcessImpact(CVehicle *pVehicle, CVector &vecOldMoveSpeed, CVector &vecOldTurnSpeed, CVector &vecOffset);
    void Open(float fAngRatio);
    float RetDoorAngVel() const;
    float RetDoorAngle() const { return m_fAngle; }
    float RetAngleWhenClosed() const { return m_fClosedAngle; }
    float RetAngleWhenOpen() const { return m_fOpenAngle; }
    float GetAngleOpenRatio() const;
    bool IsClosed() const;
    bool IsFullyOpen() const;
    uint8 RetAxes() const;
    UInt8 RetDoorState() const;
    // a door that isn't one (a vehicle's extra wheels) keeps the wheel positions in its angles; the getter is
    // unconfirmed (its inlined copies read other offsets)
    void SetExtraWheelPositions(float fWheel1, float fWheel2, float fWheel3, float fWheel4)
    {
        m_fOpenAngle = fWheel1;
        m_fClosedAngle = fWheel2;
        m_fAngle = fWheel3;
        m_fPrevAngle = fWheel4;
    }
    void GetExtraWheelPositions(float &fWheel1, float &fWheel2, float &fWheel3, float &fWheel4)
    {
        fWheel1 = m_fOpenAngle;
        fWheel2 = m_fClosedAngle;
        fWheel3 = m_fAngle;
        fWheel4 = m_fPrevAngle;
    }
};

class CBouncingPanel
{
public:
    int16 m_nComponentIndex;
    int16 m_nBounceAxis;
    float m_fBounceApplyMult;
    CVector m_vecBounceAngle;
    CVector m_vecBounceTurnSpeed;
    static float BOUNCE_SPRING_DAMP_MULT;
    static float BOUNCE_SPRING_RETURN_MULT;
    static float BOUNCE_VEL_CHANGE_LIMIT;
    static float BOUNCE_HANGING_DAMP_MULT;
    static float BOUNCE_HANGING_RETURN_MULT;
    CBouncingPanel() { m_nComponentIndex = -1; }
    void ResetPanel();
    void SetPanel(int16 nIndex, int16 nAxis, float fMult);
    void ProcessPanel(CVehicle *pVehicle, RwFrame *pNode, CVector vecOldMoveSpeed, CVector vecOldTurnSpeed,
                      float fReturnMult, float fDampMult);
    int16 GetCompIndex() { return m_nComponentIndex; }
};
