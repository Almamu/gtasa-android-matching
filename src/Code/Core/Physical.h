#pragma once

#include "Endianness.h"
#include "Entity.h"
#include "EntryInfoList.h"
#include "dma.h"
#include "../Maths/Vector.h"
#include "../Weapons/WeaponInfo.h"
#include "../../RWMBR/SDK/include/mbr/rtquat.h"

class CColPoint;
class CEntity;
class CMatrix;
class CPhysical;
class CPtrNodeDoubleLink;
class CRealTimeShadow;
class CRect;
class CRepeatSector;
class CVector;

class CPhysical : public CEntity
{
public:
    float m_fPrevDistFromCam;
    UInt32 m_LastCollisionTime;
    struct CPhysicalFlags
    {
        uint32 bExtraHeavy : 1;
        uint32 bDoGravity : 1;
        uint32 bInfiniteMass : 1;
        uint32 bInfiniteMassFixed : 1;
        uint32 bPedPhysics : 1;
        uint32 bDoorPhysics : 1;
        uint32 bHangingPhysics : 1;
        uint32 bPoolBallPhysics : 1;
        uint32 bIsInWater : 1;
        uint32 bCollidedThisFrame : 1;
        uint32 bUnFreezable : 1;
        uint32 bTrainForceCol : 1;
        uint32 bSkipLineCol : 1;
        uint32 bCoorsFrozenByScript : 1;
        uint32 bDontLoadCollision : 1;
        uint32 bHalfSpeedCollision : 1;
        uint32 bForceHitReturnFalse : 1;
        uint32 bDontProcessCollisionOurSelves : 1;
        uint32 bNotDamagedByBullets : 1;
        uint32 bNotDamagedByFlames : 1;
        uint32 bNotDamagedByCollisions : 1;
        uint32 bNotDamagedByMelee : 1;
        uint32 bOnlyDamagedByPlayer : 1;
        uint32 bIgnoresExplosions : 1;
        uint32 bFlyer : 1;
        uint32 bNeverGoStatic : 1;
        uint32 bUsingSpecialColModel : 1;
        uint32 bForceFullWaterCheck : 1;
        uint32 bUsesCollisionRecords : 1;
        uint32 bRenderScorched : 1;
        uint32 bDoorHitEndStop : 1;
        uint32 bCarriedByRope : 1;
    };
    CPhysical::CPhysicalFlags m_nPhysicalFlags;
    CVector m_vecMoveSpeed;
    CVector m_vecTurnSpeed;
    CVector m_vecMoveFriction;
    CVector m_vecTurnFriction;
    CVector m_vecAverageMoveSpeed;
    CVector m_vecAverageTurnSpeed;
    float m_fMass;
    float m_fTurnMass;
    float m_fMassMultiplier;
    float m_fAirResistance;
    float m_fElasticity;
    float m_fBuoyancyConstant;
    CVector m_vecCOM;
    CEntryInfoList m_listEntryInfo;
    CPtrNodeDoubleLink *m_pMovingListNode;
    uint8 m_nNoOfStaticFrames;
    uint8 m_nNoOfCollisionRecords;
    UInt8 m_LastMaterialToHaveBeenStandingOn;
    CEntity *m_aCollisionRecordPtrs[6];
    float m_fTrueDistanceTravelled;
    float m_fDamageImpulseMagnitude;
    CEntity *m_pDamageEntity;
    CVector m_vecDamageNormal;
    CVector m_vecDamagePos;
    uint16 m_nDamagedPieceType;
    CEntity *m_pAttachToEntity;
    CVector m_vecAttachPosnOffset;
    CVector m_vecAttachTiltOffset;
    RtQuat m_AttachQuat;
    CEntity *m_pNOCollisionVehicle;
    float m_lightingFromCollision;
    float m_lightingFromPointLights;
    CRealTimeShadow *m_pRealTimeShadow;
    virtual void Add();  // vtable 2
    virtual void Remove();  // vtable 4
    void RemoveAndAdd();
    void AddToMovingList();
    void RemoveFromMovingList();
    CPhysical();
    virtual ~CPhysical();  // vtable 0
    CMatrix &GetMatrix();
    const CMatrix &GetMatrix() const;
    virtual CRect GetBoundRect() const;  // vtable 10
    void SetMoveSpeed(float x, float y, float z);
    void SetMoveSpeed(const CVector &vecMoveSpeed);
    const CVector &GetMoveSpeed() const;
    void SetTurnSpeed(float x, float y, float z);
    void SetTurnSpeed(const CVector &vecTurnSpeed);
    const CVector &GetTurnSpeed() const;
    void SetMass(float fMass);
    float GetMass();
    void SetTurnMass(float fTurnMass);
    float GetTurnMass();
    void SetAirResistance(float fAirResistance);
    float GetAirResistance();
    void SetElasticity(float fElasticity);
    float GetElasticity();
    void SetBuoyancyConstant(float fBuoyancyConstant);
    float GetBuoyancyConstant();
    void SetCentreOfMass(float x, float y, float z);
    void SetCentreOfMass(const CVector &);
    void SetIgnoresExplosions(bool bIgnore);
    bool GetIgnoresExplosions() const;
    void SetNeverGoStatic(bool bArg);
    bool GetNeverGoStatic() const;
    void SetUsesCollisionRecords(bool bUsesCollRecords);
    bool GetUsesCollisionRecords() const;
    virtual void ProcessControl();  // vtable 11
    void SkipPhysics();
    virtual void ProcessCollision();  // vtable 12
    virtual void ProcessShift();  // vtable 13
    virtual bool TestCollision(bool bApplySpeed);  // vtable 14
    void FlushCollisionRecords();
    void AddCollisionRecord(CEntity *pEntity);
    bool GetHasCollidedWith(CEntity *pEntity);
    bool GetHasCollidedWithAnyObject();
    void FlushDamagedPieceRecord();
    void SetDamagedPieceRecord(float fImpulseMagnitude, CEntity *pEntity, CColPoint &colPoint, float fReverseNormal);
    uint16 GetDamagedPieceType() const;
    float GetDamageImpulseMagnitude() const;
    CEntity *GetDamageEntity() const;
    void ApplyMoveForce(float xd, float yd, float zd);
    void ApplyMoveForce(CVector vecForce);
    void ApplyTurnForce(float xd, float yd, float zd, float xo, float yo, float zo);
    void ApplyTurnForce(CVector vecForce, CVector vecOffset);
    void ApplyForce(float, float, float, float, float, float);
    void ApplyForce(CVector vecForce, CVector vecOffset, bool bValidTorque);
    CVector GetSpeed(float xo, float yo, float zo);
    CVector GetSpeed(CVector vecOffset);
    float GetDistanceTravelled();
    void RemoveRefsToEntity(CEntity *pEntity);
    static void PlacePhysicalRelativeToOtherPhysical(CPhysical *pBasePhysical, CPhysical *pToBePlacedPhysical, CVector Offset);
    float ApplyScriptCollision(CVector vecColNormal, float fElasticity, float fAdhesiveLimit, CVector *pVecColPos);
    CEntity *AttachEntityToEntity(CEntity *pEnt, CVector vecPos, CVector vecTilt);
    CEntity *AttachEntityToEntity(CEntity *pEnt, CVector *pVecPos, RtQuat *pQuat);
    void DettachEntityFromEntity(float height, float direction, float strength, bool bMakeSpin);
    void DettachAutoAttachedEntity();
    void PositionAttachedEntity();
    void ApplyMoveSpeed();
    void ApplyTurnSpeed();
    void ApplySpeed();
    void UnsetIsInSafePosition();
    float GetLightingFromCol(bool bLightForRender) const;
    float GetLightingTotal() const;
    Bool8 CanPhysicalBeDamaged(eWeaponType WeaponUsed, Bool8 *pBeingShotAt);
protected:
    void ApplyGravity();
    void ApplyFriction();
    void ApplyAirResistance();
    bool CheckCollision();
    bool CheckCollision_SimpleCar();
    bool ApplyCollision(CEntity *pEntity, CColPoint &colPoint, float &fImpulseMagnitude);
    bool ApplyCollision(CPhysical *pPhysical, CColPoint &colPoint, float &fImpulseMagnitudeA, float &fImpulseMagnitudeB);
    bool ApplyCollisionAlt(CEntity *pEntity, CColPoint &colPoint, float &fImpulseMagnitude, CVector &vecMoveInc, CVector &vecTurnInc);
    bool ApplySoftCollision(CEntity *pEntity, CColPoint &colPoint, float &fImpulseMagnitude);
    bool ApplySoftCollision(CPhysical *pPhysical, CColPoint &colPoint, float &fImpulseMagnitudeA, float &fImpulseMagnitudeB);
    bool ApplySpringCollision(float fSpringStrength, CVector &vecDirection, CVector &vecOffset, float fCompressionRatio, float fSuspensionBias, float &fImpulseMagnitude);
    bool ApplySpringCollisionAlt(float fSpringStrength, CVector &vecDirection, CVector &vecOffset, float fCompressionRatio, float fSuspensionBias, CVector &vecColNormal, float &fImpulseMagnitude);
    bool ApplySpringDampening(float fDampeningScalar, float fSpringForce, CVector &vecDirection, CVector &vecOffset, CVector &vecSpeed);
    bool ApplySpringDampeningOld(float fDampeningScalar, float fSpringForce, CVector &vecDirection, CVector &vecOffset, CVector &vecSpeed);
    void ApplyFrictionMoveForce(float, float, float);
    void ApplyFrictionMoveForce(CVector vecForce);
    void ApplyFrictionTurnForce(float, float, float, float, float, float);
    void ApplyFrictionTurnForce(CVector vecForce, CVector vecOffset);
    void ApplyFrictionForce(float, float, float, float, float, float);
    void ApplyFrictionForce(CVector vecForce, CVector vecOffset);
    bool ApplyFriction(float fAdhesiveLimit, CColPoint &colPoint);
    bool ApplyFriction(CPhysical *pPhysical, float fAdhesiveLimit, CColPoint &colPoint);
    bool ProcessCollisionSectorList(Int32 x, Int32 y);
    bool ProcessShiftSectorList(Int32 x, Int32 y);
    bool ProcessCollisionSectorList_SimpleCar(CRepeatSector *pSectorList);
    virtual int32 ProcessEntityCollision(CEntity *pEntity, CColPoint *aColPoints);  // vtable 23
};
