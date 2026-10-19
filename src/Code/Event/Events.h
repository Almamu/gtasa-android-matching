#pragma once

#include <stddef.h>
#include "../Animation/AnimManagerData.h"
#include "../Core/Endianness.h"
#include "../Core/SArray.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../ModelInfo/PedModelInfo.h"
#include "../Weapons/WeaponInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PedType.h"
#include "../Peds/PlayerPed.h"
#include "../Core/player.h"
#include "../Core/ModelIndices.h"
#include "../Core/Pad.h"
#include "../Control/script.h"
#include "../Core/Wanted.h"
#include "../Objects/Object.h"
#include "../Vehicles/Vehicle.h"
#include "EventTypes.h"
#include "../Collision/ColSphere.h"
#include "../Peds/PedGeometryAnalyser.h"
#include "../Ragdoll/IKChain.h"
#include "../ModelInfo/ModelInfo.h"
#include "../Task/Task.h"
#include "../Task/TaskAnims.h"
#include "../Task/TaskAttack.h"
#include "../Task/TaskPolice.h"
#include "../Task/TaskSeekEntity.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskCollisionResponse.h"
#include "../Task/TaskGoTo.h"
#include "../Task/TaskTypes.h"

class C2dEffect;
class CBuilding;
class CEntity;
class CEvent;
class CEventDamage;
class CEventGroupEvent;
class CEventKnockOffBike;
class CInformFriendsEvent;
class CInformGroupEvent;
class CObject;
class CPed;
class CPedDamageResponse;
class CPedGroup;
class CTask;
class CVector;
class CVehicle;
struct InteriorInfo_t;
class Interior_c;

class CEvent
{
    int m_iAccumulatedTime;
    bool m_bIsPersistent;
public:
    CEvent();
    virtual ~CEvent();  // vtable 0
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
    void ForcePersistence(const bool b) { m_bIsPersistent = b; }
    virtual int GetEventType() const = 0;  // vtable 2
    virtual int GetEventPriority() const = 0;  // vtable 3
    virtual int GetLifeTime() const = 0;  // vtable 4
    virtual CEvent *Clone() const = 0;  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const { return true; }  // vtable 7
    virtual bool IsCriminalEvent() const { return false; }  // vtable 8
    virtual void ReportCriminalEvent(CPed *pPed) const {}  // vtable 9
    virtual bool HasEditableResponse() const { return false; }  // vtable 10
    virtual CEntity *GetSourceEntity() const { return NULL; }  // vtable 11
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return GetEventPriority() >= otherEvent.GetEventPriority(); }  // vtable 12
    virtual float GetLocalSoundLevel() const { return 0.0f; }  // vtable 13
    virtual bool DoInformVehicleOccupants(CPed *pPed) const { return false; }  // vtable 14
    float GetSoundLevel(const CEntity *pSourceEnt, const CVector &vecMicPos) const;
    static float CalcSoundLevelIncrement(float fOrig, float fAdd);
    void Tick() { m_iAccumulatedTime++; }
    void UnTick() { m_iAccumulatedTime--; }
    virtual bool IsValid(CPed *pPed) const { return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime(); }  // vtable 15
    virtual bool CanBeInterruptedBySameEvent() const { return false; }  // vtable 16
};

class CInformFriendsEvent
{
    CPed *m_pPedToInform;
    CEvent *m_pEvent;
    int m_informTime;
public:
    CInformFriendsEvent();
    ~CInformFriendsEvent();
    void Process();
    void Set(CPed *pPed, CEvent *pEvent, const int iTime);
    void Flush();
};

class CInformFriendsEventQueue
{
    static int ms_iQueueSize;
    static CInformFriendsEvent ms_informFriendsEvents[8];
public:
    CInformFriendsEventQueue();
    ~CInformFriendsEventQueue();
    static void Init();
    static bool Add(CPed *pPedToInform, CEvent *pEvent);
    static void Process();
    static void Flush();
    static int CountEvents();
    static int CountTasks(SArray<CTask *> &);
};

class CInformGroupEvent
{
    CPed *m_pPedWhoInformed;
    CPedGroup *m_pPedWhoInformedGroup;
    CEvent *m_pEvent;
    int m_informTime;
public:
    CInformGroupEvent();
    ~CInformGroupEvent();
    void Process();
    void Set(CPed *pPed, CPedGroup *pGroup, CEvent *pEvent, const int iTime);
    void Flush();
};

class CInformGroupEventQueue
{
    static int ms_iQueueSize;
    static CInformGroupEvent ms_informGroupEvents[8];
public:
    CInformGroupEventQueue();
    ~CInformGroupEventQueue();
    static void Init();
    static bool Add(CPed *pPedWhoInformed, CPedGroup *pPedGroup, CEvent *pEvent);
    static void Process();
    static void Flush();
    static int CountEvents();
    static int CountTasks(SArray<CTask *> &);
};

class CEventEditableResponse : public CEvent
{
public:
    bool m_bWitnessedFirstHand;
protected:
    int16 m_iTaskType;
    int16 m_iFacialTaskType;
public:
    CEventEditableResponse();
    virtual ~CEventEditableResponse();  // vtable 0
    virtual CEvent *Clone() const  // vtable 5
    {
        CEventEditableResponse *pClone = (CEventEditableResponse *)CloneEditable();
        pClone->m_iTaskType = m_iTaskType;
        pClone->m_iFacialTaskType = m_iFacialTaskType;
        pClone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
        return pClone;
    }
    virtual CEvent *CloneEditable() const = 0;  // vtable 17
    virtual bool HasEditableResponse() const { return true; }  // vtable 10
    void ComputeResponseTaskType(CPed *pPed, const bool bUseInGroupDecisionMaker);
    bool ComputeResponseTaskOfType(CPed *pPed, const int iTaskTypeToSeek) const;
    void ComputeResponseTaskType(CPedGroup *pPedGroup);
    bool WillRespond() const;
    void SetResponseTaskType(const int iTaskType);
    void SetFacialResponseTaskType(const int);
    int GetResponseTaskType() const { return m_iTaskType; }
    int GetFacialResponseTaskType() const { return m_iFacialTaskType; }
    bool InformGroup(CPed *pPed) const;
    bool InformRespectedFriends(CPed *pPed) const;
    bool InformVehicleOccupants(CPed *pPed) const;
    bool TriggerLookAt(CPed *pPed) const;
};

class CEventGunShot : public CEventEditableResponse
{
public:
    static float ms_fGunShotSenseRangeForRiot2;
protected:
    CEntity *m_pFiringEntity;
    CVector m_vShotOrigin;
    CVector m_vShotTarget;
    bool m_bSilent;
public:
    CEventGunShot(CEntity *, CVector, CVector, bool);
    virtual ~CEventGunShot();  // vtable 0
    virtual int GetEventType() const { return 15; }  // vtable 2
    virtual int GetEventPriority() const { return 35; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventGunShot(m_pFiringEntity, m_vShotOrigin, m_vShotTarget, m_bSilent); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const;  // vtable 6
    virtual bool IsCriminalEvent() const  // vtable 8
    {
        if (m_pFiringEntity && m_pFiringEntity->GetIsTypePed() && ((CPed *)m_pFiringEntity)->IsPlayer())
            return true;
        return false;
    }
    virtual void ReportCriminalEvent(CPed *pPed) const {}  // vtable 9
    virtual CEntity *GetSourceEntity() const { return m_pFiringEntity; }  // vtable 11
    virtual float GetLocalSoundLevel() const { return m_bSilent ? 0.0f : 160.0f; }  // vtable 13
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if (otherEvent.GetEventType() == GetEventType())
        {
            const CEventGunShot &other = (const CEventGunShot &)otherEvent;
            bool bThisIsPlayer = m_pFiringEntity && m_pFiringEntity->GetIsTypePed() && ((CPed *)m_pFiringEntity)->IsPlayer();
            bool bOtherIsPlayer = other.m_pFiringEntity && other.m_pFiringEntity->GetIsTypePed() && ((CPed *)other.m_pFiringEntity)->IsPlayer();
            return bThisIsPlayer && !bOtherIsPlayer;
        }
        return CEvent::TakesPriorityOver(otherEvent);
    }
    CEntity *GetFiringEntity() const { return m_pFiringEntity; }
    CVector GetPos() const;
};

class CEventVehicleCollision : public CEvent
{
public:
    static const float ms_fDamageThresholdSpeed;
    static const float ms_fMaxPlayerImpulse;
    static const float ms_fHighDamageImpulseThreshold;
    static const float ms_fLowDamageImpulseThreshold;
private:
    uint16 m_iPieceType;
    uint16 m_nForceReaction;
    float m_fImpulseMagnitude;
    CVehicle *m_pVehicle;
    CVector m_vNormal;
    CVector m_vPos;
    int8 m_iMoveState;
    int8 m_iDirectionToWalkRoundCar;
public:
    CEventVehicleCollision(const uint16, const float, const CVehicle *, const CVector &, const CVector &, const int, uint16);
    virtual ~CEventVehicleCollision();  // vtable 0
    virtual int GetEventType() const { return 1; }  // vtable 2
    virtual int GetEventPriority() const { return 58; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventVehicleCollision(m_iPieceType, m_fImpulseMagnitude, m_pVehicle, m_vNormal, m_vPos, m_iMoveState, m_nForceReaction); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const;  // vtable 6
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
    uint16 GetForceReaction() { return m_nForceReaction; }
    float GetDamageImpulseMagnitude() const { return m_fImpulseMagnitude; }
    const CVehicle *GetVehicle() const { return m_pVehicle; }
    const CVector &GetNormal() const;
    const CVector &GetPos() const;
    const int GetMoveState() const { return m_iMoveState; }
    void SetDirectionToWalkRoundCar(int) const;
    const int GetDirectionToWalkRoundCar() const { return m_iDirectionToWalkRoundCar; }
};

class CEventPedCollisionWithPed : public CEvent
{
public:
    static const float ms_fPedBrushKnockdown;
protected:
    uint16 m_iPieceType;
    float m_fImpulseMagnitude;
    CPed *m_pOtherPed;
    CVector m_vNormal;
    CVector m_vPos;
    int16 m_iPedMoveState;
    int16 m_iOtherPedMoveState;
public:
    CEventPedCollisionWithPed(const uint16, const float, const CPed *, const CVector &, const CVector &, const int, const int);
    virtual ~CEventPedCollisionWithPed();  // vtable 0
    virtual int GetEventType() const { return 2; }  // vtable 2
    virtual int GetEventPriority() const { return 60; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventPedCollisionWithPed(m_iPieceType, m_fImpulseMagnitude, m_pOtherPed, m_vNormal, m_vPos, m_iPedMoveState, m_iOtherPedMoveState); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const;  // vtable 6
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if (CEventHandler::IsTemporaryEvent(otherEvent))
            return true;
        return CEvent::TakesPriorityOver(otherEvent);
    }
    const CVector &GetNormal() const;
    const int GetPedMoveState() { return m_iPedMoveState; }
    CPed *GetOtherPed() const { return m_pOtherPed; }
    const int GetOtherPedMoveState() { return m_iOtherPedMoveState; }
};

class CEventPedCollisionWithPlayer : public CEventPedCollisionWithPed
{
public:
    CEventPedCollisionWithPlayer(const uint16, const float, const CPed *, const CVector &, const CVector &, const int, const int);
    virtual ~CEventPedCollisionWithPlayer();  // vtable 0
    virtual int GetEventType() const { return 3; }  // vtable 2
    virtual CEvent *Clone() const { return new CEventPedCollisionWithPlayer(m_iPieceType, m_fImpulseMagnitude, m_pOtherPed, m_vNormal, m_vPos, m_iPedMoveState, m_iOtherPedMoveState); }  // vtable 5
};

class CEventPlayerCollisionWithPed : public CEventPedCollisionWithPed
{
public:
    CEventPlayerCollisionWithPed(const uint16, const float, const CPed *, const CVector &, const CVector &, const int, const int);
    virtual ~CEventPlayerCollisionWithPed();  // vtable 0
    virtual int GetEventType() const { return 4; }  // vtable 2
    virtual CEvent *Clone() const { return new CEventPlayerCollisionWithPed(m_iPieceType, m_fImpulseMagnitude, m_pOtherPed, m_vNormal, m_vPos, m_iPedMoveState, m_iOtherPedMoveState); }  // vtable 5
};

class CEventObjectCollision : public CEvent
{
public:
    static const float ms_fStraightAheadDotProduct;
private:
    uint16 m_iPieceType;
    int16 m_iMoveState;
    float m_fImpulseMagnitude;
    CObject *m_pObject;
    CVector m_vNormal;
    CVector m_vPos;
public:
    CEventObjectCollision(const uint16, const float, const CObject *, const CVector &, const CVector &, const int);
    virtual ~CEventObjectCollision();  // vtable 0
    virtual int GetEventType() const { return 5; }  // vtable 2
    virtual int GetEventPriority() const { return 57; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventObjectCollision(m_iPieceType, m_fImpulseMagnitude, m_pObject, m_vNormal, m_vPos, m_iMoveState); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->m_pAttachToEntity)
            return false;
        if (m_pObject && !m_pObject->m_nPhysicalFlags.bDoorPhysics && !pPed->IsPlayer())
            return pPed->IsAlive();
        return false;
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
    CObject *GetObject() const { return m_pObject; }
    const CVector &GetNormal() const;
    const int GetMoveState() const;
    bool IsHeadOnCollision(const CPed &ped) const;
};

class CEventBuildingCollision : public CEvent
{
public:
    static const float ms_fMaxTreatBuildingAsObjectSize;
    static const float ms_fMaxTreatBuildingAsObjectHeight;
    static const float ms_fStraightAheadDotProduct;
protected:
    uint16 m_iPieceType;
    int16 m_iMoveState;
    float m_fImpulseMagnitude;
    CBuilding *m_pBuilding;
    CVector m_vNormal;
    CVector m_vPos;
public:
    CEventBuildingCollision(const uint16, const float, const CBuilding *, const CVector &, const CVector &, const int);
    virtual ~CEventBuildingCollision();  // vtable 0
    virtual int GetEventType() const { return 6; }  // vtable 2
    virtual int GetEventPriority() const { return 59; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventBuildingCollision(m_iPieceType, m_fImpulseMagnitude, m_pBuilding, m_vNormal, m_vPos, m_iMoveState); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const;  // vtable 6
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return otherEvent.GetEventType() != GetEventType(); }  // vtable 12
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
    float GetDamageImpulseMagnitude() const;
    CBuilding *GetBuilding() const { return m_pBuilding; }
    const CVector &GetNormal() const { return m_vNormal; }
    const CVector &GetPosition() const { return m_vPos; }
    const int GetMoveState() const { return m_iMoveState; }
    static bool CanTreatBuildingAsObject(const CBuilding &building);
    bool IsHeadOnCollision(const CPed &ped) const;
};

class CEventDraggedOutCar : public CEventEditableResponse
{
    CPed *m_pDraggingPed;
    CVehicle *m_pVehicle;
    bool m_bWasDriver;
public:
    CEventDraggedOutCar(const CVehicle *, const CPed *, const bool);
    virtual ~CEventDraggedOutCar();  // vtable 0
    virtual int GetEventType() const { return 7; }  // vtable 2
    virtual int GetEventPriority() const { return 40; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventDraggedOutCar(m_pVehicle, m_pDraggingPed, m_bWasDriver); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive() && m_pDraggingPed; }  // vtable 6
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const { return pPedGroup->GetGroupMembership()->GetLeader() == FindPlayerPed(-1); }  // vtable 7
    virtual CEntity *GetSourceEntity() const { return m_pDraggingPed; }  // vtable 11
    virtual float GetLocalSoundLevel() const { return 100.0f; }  // vtable 13
    CVehicle *GetVehicle() const;
    CPed *GetDraggingPed() const;
    bool GetWasDriver() const { return m_bWasDriver; }
};

class CPedDamageResponse
{
public:
    float m_fHealthLost;
    float m_fArmourLost;
    bool m_bKilled;
    bool m_bInstantKill;
    bool m_bDamageCalculated;
    bool m_bAffectsPed;
    CPedDamageResponse();
    ~CPedDamageResponse();
    void SetDamageCalculated() { m_bDamageCalculated = true; }
};

class CPedDamageResponseCalculator
{
public:
    static float ms_fStealthKillDamage;
private:
    const CEntity *m_pInflictor;
    float m_fRawDamage;
    ePedPieceTypes m_eHitZone;
    eWeaponType m_eWeaponUsed;
    bool m_bJumpedOutOfMovingCar;
public:
    CPedDamageResponseCalculator(const CEntity *, const float, const eWeaponType, const ePedPieceTypes, const bool);
    ~CPedDamageResponseCalculator();
    void AdjustPedDamage(CPed *pVictim);
    void ComputeDamageResponse(CPed *pVictim, CPedDamageResponse &damageResponse, const bool bTriggerPainAudio);
private:
    void AccountForPedDamageStats(CPed *pVictim, CPedDamageResponse &damageResponse);
    void AccountForPedArmour(CPed *pVictim, CPedDamageResponse &damageResponse);
    void ComputeWillKillPed(CPed *pVictim, CPedDamageResponse &damageResponse, const bool bTriggerPainAudio);
    bool ComputeWillForceDeath(CPed *pVictim, CPedDamageResponse &damageResponse);
    bool IsBleedingWeapon(CPed *pVictim);
};

class CEventDamage : public CEventEditableResponse
{
    CEntity *m_pInflictor;
    uint32 m_nDamageTime;
    eWeaponType m_eWeaponUsed;
    ePedPieceTypes m_eHitZone;
    uint8 m_iPedHitDir;
    uint8 m_bJumpedOutOfMovingCar : 1;
    uint8 m_bFallDown : 1;
    uint8 m_bAnimAdded : 1;
    uint8 m_bWitnessedInVehicle : 1;
    uint8 m_bStealthMode : 1;
    AssocGroupId m_nAnimGroup;
    AnimationId m_nAnimId;
    float m_fAnimBlendSpeed;
    float m_fAnimPlaySpeed;
    CPedDamageResponse m_pedDamageResponse;
public:
    CEventDamage(CEntity *, const uint32, const eWeaponType, const ePedPieceTypes, const uint8, const bool, const bool);
    CEventDamage(const CEventDamage &);
    virtual ~CEventDamage();  // vtable 0
    CEventDamage &operator=(const CEventDamage &src);
    virtual int GetEventType() const { return 9; }  // vtable 2
    virtual int GetEventPriority() const { return 65; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventDamage(*this); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const;  // vtable 6
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const;  // vtable 7
    virtual bool IsCriminalEvent() const  // vtable 8
{
        if (m_pInflictor)
        {
            if (m_pInflictor->GetIsTypePed() && ((CPed *)m_pInflictor)->IsPlayer())
                return true;
            if (m_pInflictor->GetIsTypeVehicle() && ((CVehicle *)m_pInflictor)->pDriver == FindPlayerPed(-1))
                return true;
        }
        return false;
    }
    virtual void ReportCriminalEvent(CPed *pPed) const  // vtable 9
{
        if (IsCriminalEvent() && m_pInflictor)
        {
            bool bPoliceDontCare = CPedType::PoliceDontCareAboutCrimesAgainstPedType(pPed->GetPedType());
            if (m_eWeaponUsed <= WEAPONTYPE_CHAINSAW)
            {
            if (pPed->GetPedType() == PEDTYPE_COP)
                FindPlayerWanted(-1)->RegisterCrime(CRIME_HIT_COP, m_pInflictor->GetPosition(), (u_native)pPed, bPoliceDontCare);
            else
                FindPlayerWanted(-1)->RegisterCrime(CRIME_HIT_PED, m_pInflictor->GetPosition(), (u_native)pPed, bPoliceDontCare);
            }
            else if (m_eWeaponUsed <= WEAPONTYPE_SPRAYCAN)
            {
            if (pPed->GetPedType() == PEDTYPE_COP)
                FindPlayerWanted(-1)->RegisterCrime(CRIME_SHOOT_COP, m_pInflictor->GetPosition(), (u_native)pPed, bPoliceDontCare);
            else
                FindPlayerWanted(-1)->RegisterCrime(CRIME_SHOOT_PED, m_pInflictor->GetPosition(), (u_native)pPed, bPoliceDontCare);
            }
            else if (m_eWeaponUsed == WEAPONTYPE_RAMMEDBYCAR || m_eWeaponUsed == WEAPONTYPE_RUNOVERBYCAR)
            {
            if (pPed->GetPedType() == PEDTYPE_COP)
                FindPlayerWanted(-1)->RegisterCrime(CRIME_RUNOVER_COP, m_pInflictor->GetPosition(), (u_native)pPed, bPoliceDontCare);
            else
                FindPlayerWanted(-1)->RegisterCrime(CRIME_RUNOVER_PED, m_pInflictor->GetPosition(), (u_native)pPed, bPoliceDontCare);
            }
        }
    }
    virtual CEntity *GetSourceEntity() const  // vtable 11
{
        if (!m_pInflictor)
            return NULL;
        if (m_pInflictor->GetIsTypeVehicle() && ((CVehicle *)m_pInflictor)->pDriver)
            return ((CVehicle *)m_pInflictor)->pDriver;
        return m_pInflictor;
    }
    virtual float GetLocalSoundLevel() const { return 55.0f; }  // vtable 13
    virtual bool DoInformVehicleOccupants(CPed *pPed) const { return GetSourceEntity() && m_eWeaponUsed != WEAPONTYPE_DROWNING; }  // vtable 14
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if (otherEvent.GetEventType() == CEventTypes::EVENT_IN_WATER && HasKilledPed() && m_bWitnessedFirstHand)
            return true;
        if (otherEvent.GetEventType() == CEventTypes::EVENT_ON_FIRE && HasKilledPed() && m_bWitnessedFirstHand)
            return true;
        if (otherEvent.GetEventType() == CEventTypes::EVENT_KNOCK_OFF_BIKE && HasKilledPed() && m_bWitnessedFirstHand)
            return true;
        if (m_pInflictor && m_pInflictor->GetIsTypePed() && ((CPed *)m_pInflictor)->IsPlayer() && otherEvent.GetEventType() == CEventTypes::EVENT_DAMAGE)
        {
            if (otherEvent.GetSourceEntity() != m_pInflictor)
                return true;
            if (HasKilledPed() && m_bWitnessedFirstHand)
                return true;
        }
        else if (otherEvent.GetEventType() == CEventTypes::EVENT_DAMAGE && GetSourceEntity() != otherEvent.GetSourceEntity())
            return true;
        return CEvent::TakesPriorityOver(otherEvent);
    }
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
    bool IsSameEventForAI(CEventDamage *pEvent);
    bool HasKilledPed() const { return m_pedDamageResponse.m_bKilled; }
    void ComputeDeathAnim(CPed *pPed, bool bAtGenerateEventStage);
    void ComputeDamageAnim(CPed *pPed, bool bAtGenerateEventStage);
    void ComputeHeadShot(bool &bHeadShot) const;
    void ComputeBodyPartToRemove(int &iBodyPartToRemove) const;
    CEntity *GetInflictor() const { return m_pInflictor; }
    uint32 GetDamageTime() const { return m_nDamageTime; }
    eWeaponType GetWeaponUsed() const { return m_eWeaponUsed; }
    float GetDamageApplied() const { return m_pedDamageResponse.m_fHealthLost + m_pedDamageResponse.m_fArmourLost; }
    ePedPieceTypes GetHitZone() const { return m_eHitZone; }
    void SetHitZone(ePedPieceTypes eHitZone) { m_eHitZone = eHitZone; }
    uint8 GetPedHitDir() const { return m_iPedHitDir; }
    bool GetFallDown() { return m_bFallDown; }
    void SetIsStealthMode(const bool b) { m_bStealthMode = b; }
    bool GetIsStealthMode() const { return m_bStealthMode; }
    AssocGroupId GetAnimGroup() { return m_nAnimGroup; }
    AnimationId GetAnimId() { return m_nAnimId; }
    void SetAnimId(AnimationId);
    float GetAnimBlend() { return m_fAnimBlendSpeed; }
    float GetAnimSpeed() { return m_fAnimPlaySpeed; }
    bool GetAnimAdded() { return m_bAnimAdded; }
    void SetAnimInfo(AssocGroupId nAnimGroup, AnimationId nAnimId, float fAnimBlend, float fAnimSpeed)
    {
        m_nAnimGroup = nAnimGroup;
        m_nAnimId = nAnimId;
        m_fAnimBlendSpeed = fAnimBlend;
        m_fAnimPlaySpeed = fAnimSpeed;
    }
    void SetAnimAdded() { m_bAnimAdded = true; }
    CPedDamageResponse &GetDamageResponseData() { return m_pedDamageResponse; }
    void ProcessDamage(CPed *pPed) const;
private:
    void From(const CEventDamage &src);
};

class CEventDeath : public CEvent
{
    bool m_bHasDrowned;
    int m_iTimeOfDeath;
public:
    CEventDeath(const bool);
    CEventDeath(const bool, const int);
    virtual ~CEventDeath();  // vtable 0
    virtual int GetEventType() const { return 10; }  // vtable 2
    virtual int GetEventPriority() const { return 73; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventDeath(m_bHasDrowned, m_iTimeOfDeath); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
    int GetTimeOfDeath() const { return m_iTimeOfDeath; }
    bool HasDrowned() const;
};

class CEventDeadPed : public CEventEditableResponse
{
public:
    static const float ms_fNoticeDeadPedRange;
    static const float ms_fNoticeStealthDeadPedRange;
private:
    CPed *m_pDeadPed;
    bool m_bHasDrowned;
    int m_iTimeOfDeath;
public:
    CEventDeadPed(CPed *, const bool, const int);
    virtual ~CEventDeadPed();  // vtable 0
    virtual int GetEventType() const { return 11; }  // vtable 2
    virtual int GetEventPriority() const { return 15; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventDeadPed(m_pDeadPed, m_bHasDrowned, m_iTimeOfDeath); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!m_pDeadPed || m_pDeadPed == pPed)
            return false;
        if (!pPed->IsAlive())
            return false;
        if (g_ikChainMan.IsLooking(pPed) && g_ikChainMan.GetLookAtEntity(pPed) == m_pDeadPed)
            return false;
        if (m_pDeadPed->m_nPhysicalFlags.bIsInWater)
            return false;
        CVector vDiff = m_pDeadPed->GetPosition() - pPed->GetPosition();
        float fDistSqr = vDiff.MagnitudeSqr();
        if (m_pDeadPed->m_nPedFlags.bKilledByStealth)
        {
            if (fDistSqr > 64.0f)
                return false;
            if (DotProduct(vDiff, pPed->m_pMat->GetForward()) < 0.0f)
                return false;
        }
        return fDistSqr < 400.0f;
    }
    virtual CEntity *GetSourceEntity() const { return m_pDeadPed; }  // vtable 11
    virtual float GetLocalSoundLevel() const { return 60.0f; }  // vtable 13
    CPed *GetDeadPed() const { return m_pDeadPed; }
    bool HasDrowned() const;
    int GetTimeOfDeath() const;
};

class CEventGroupEvent : public CEvent
{
    CPed *m_pDistressedPed;
    CEvent *m_pEvent;
public:
    CEventGroupEvent(CPed *, CEvent *);
    virtual ~CEventGroupEvent();  // vtable 0
    virtual int GetEventType() const { return 47; }  // vtable 2
    virtual int GetEventPriority() const { return 41; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventGroupEvent(m_pDistressedPed, m_pEvent); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return false; }  // vtable 6
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const { return pPedGroup->GetGroupMembership()->IsMember(m_pDistressedPed); }  // vtable 7
    virtual float GetLocalSoundLevel() const { return 100.0f; }  // vtable 13
    CPed *GetDistressedPed() const { return m_pDistressedPed; }
    CEvent *GetBaseEvent() const { return m_pEvent; }
    int GetBaseEventPriority() const;
    int GetBaseEventType() const;
    bool BaseEventTakesPriorityOverBaseEvent(const CEventGroupEvent &other) const;
};

class CEventPotentialGetRunOver : public CEventEditableResponse
{
protected:
    CVehicle *m_pThreatVehicle;
public:
    CEventPotentialGetRunOver(CVehicle *);
    virtual ~CEventPotentialGetRunOver();  // vtable 0
    virtual int GetEventType() const { return 12; }  // vtable 2
    virtual int GetEventPriority() const { return 51; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventPotentialGetRunOver(m_pThreatVehicle); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!pPed->IsAlive())
            return false;
        if (pPed->m_pAttachToEntity || pPed->m_nPedFlags.bInVehicle)
            return false;
        return m_pThreatVehicle && m_pThreatVehicle->GetBaseVehicleType() != VEHICLE_TYPE_BOAT;
    }
    virtual CEntity *GetSourceEntity() const { return m_pThreatVehicle ? m_pThreatVehicle->pDriver : NULL; }  // vtable 11
    virtual float GetLocalSoundLevel() const { return 100.0f; }  // vtable 13
    CVehicle *GetThreatVehicle() const { return m_pThreatVehicle; }
};

class CEventPotentialWalkIntoVehicle : public CEventEditableResponse
{
protected:
    CVehicle *m_pThreatVehicle;
    int m_iMoveState;
public:
    CEventPotentialWalkIntoVehicle(CVehicle *, const int);
    virtual ~CEventPotentialWalkIntoVehicle();  // vtable 0
    virtual int GetEventType() const { return 56; }  // vtable 2
    virtual int GetEventPriority() const { return 29; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventPotentialWalkIntoVehicle(m_pThreatVehicle, m_iMoveState); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const;  // vtable 6
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
    CVehicle *GetThreatVehicle() const { return m_pThreatVehicle; }
    const int GetMoveState() const;
};

class CEventPotentialWalkIntoObject : public CEventEditableResponse
{
protected:
    CObject *m_pObject;
    int m_iMoveState;
public:
    CEventPotentialWalkIntoObject(CObject *, const int);
    virtual ~CEventPotentialWalkIntoObject();  // vtable 0
    virtual int GetEventType() const { return 44; }  // vtable 2
    virtual int GetEventPriority() const { return 27; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventPotentialWalkIntoObject(m_pObject, m_iMoveState); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsPlayer() || !pPed->IsAlive())
            return false;
        if (!m_pObject || m_iMoveState == PEDMOVE_STILL)
            return false;
        if (pPed->m_pAttachToEntity)
            return false;
        if (m_pObject->m_pAttachToEntity == pPed)
            return false;
        if (m_pObject->m_nPhysicalFlags.bDoorPhysics)
            return false;
        const CBox &box = CModelInfo::GetModelInfo(m_pObject->m_nModelIndex)->GetColModel().GetBoundBox();
        if (box.m_vecMax.x - box.m_vecMin.x < 0.01f || box.m_vecMax.y - box.m_vecMin.y < 0.01f || box.m_vecMax.z - box.m_vecMin.z < 0.01f)
            return false;
        CTask *pTask = pPed->GetPedIntelligence()->GetTaskActive();
        if (pTask)
        {
            if (pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_AVOID_ENTITY && ((CTaskComplexAvoidEntity *)pTask)->GetEntity() == m_pObject)
                return false;
            if (pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_WALK_ROUND_OBJECT && ((CTaskComplexWalkRoundObject *)pTask)->GetObject() == m_pObject)
                return false;
        }
        return true;
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
    CObject *GetObject() const { return m_pObject; }
    const int GetMoveState() const;
};

class CEventPotentialWalkIntoPed : public CEventEditableResponse
{
protected:
    CVector m_vTarget;
    CPed *m_pOtherPed;
    int m_iMoveState;
public:
    CEventPotentialWalkIntoPed(CPed *, const CVector &, const int);
    virtual ~CEventPotentialWalkIntoPed();  // vtable 0
    virtual int GetEventType() const { return 13; }  // vtable 2
    virtual int GetEventPriority() const { return 28; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventPotentialWalkIntoPed(m_pOtherPed, m_vTarget, m_iMoveState); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!pPed->IsAlive())
            return false;
        if (!m_pOtherPed || m_iMoveState == PEDMOVE_STILL)
            return false;
        CTask *pTask = pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_PARTNER_DEAL);
        if (!pTask)
            pTask = pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_BE_IN_COUPLE);
        if (!pTask)
            pTask = pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_PARTNER_GREET);
        if (pTask)
        {
            CTask *pOtherTask = m_pOtherPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_PARTNER_DEAL);
            if (!pOtherTask)
                pOtherTask = m_pOtherPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_BE_IN_COUPLE);
            if (!pOtherTask)
                pOtherTask = m_pOtherPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_PARTNER_GREET);
            if (pOtherTask && pTask->GetTaskType() == pOtherTask->GetTaskType())
                return false;
        }
        CTaskComplexFollowPedFootsteps *pFollowTask = (CTaskComplexFollowPedFootsteps *)pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_FOLLOW_PED_FOOTSTEPS);
        if (pFollowTask && pFollowTask->GetTargetPed() == m_pOtherPed)
            return false;
        CTaskComplexKillPedOnFoot *pKillTask = (CTaskComplexKillPedOnFoot *)pPed->GetPedIntelligence()->FindTaskByType(CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT);
        if (pKillTask && pKillTask->GetTargetPed() == m_pOtherPed)
            return false;
        CTask *pSimplestTask = pPed->GetPedIntelligence()->GetTaskActiveSimplest();
        if (!pSimplestTask)
            return false;
        return CTask::IsGoToTask(pSimplestTask);
    }
    virtual CEntity *GetSourceEntity() const { return m_pOtherPed; }  // vtable 11
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if (CEventHandler::IsTemporaryEvent(otherEvent))
            return true;
        return CEvent::TakesPriorityOver(otherEvent);
    }
    CPed *GetOtherPed() const { return m_pOtherPed; }
    const CVector &GetTarget() const { return m_vTarget; }
    const int GetMoveState() const;
};

class CEventVehicleHitAndRun : public CEvent
{
    CPed *m_pKnockedDownPed;
    CVehicle *m_pInflictor;
public:
    CEventVehicleHitAndRun(CPed *, CVehicle *);
    virtual ~CEventVehicleHitAndRun();  // vtable 0
    virtual int GetEventType() const { return 14; }  // vtable 2
    virtual int GetEventPriority() const { return 14; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventVehicleHitAndRun(m_pKnockedDownPed, m_pInflictor); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive(); }  // vtable 6
    virtual bool IsCriminalEvent() const  // vtable 8
    {
        if (m_pInflictor->pDriver && m_pInflictor->pDriver->IsPlayer())
            return true;
        return false;
    }
    virtual void ReportCriminalEvent(CPed *pPed) const  // vtable 9
    {
        if (IsCriminalEvent())
        {
            if (m_pKnockedDownPed->GetPedType() == PEDTYPE_COP)
                FindPlayerWanted(-1)->RegisterCrime(CRIME_RUNOVER_COP, m_pInflictor->GetPosition(), (u_native)m_pInflictor->pDriver, false);
            else
                FindPlayerWanted(-1)->RegisterCrime(CRIME_RUNOVER_PED, m_pInflictor->GetPosition(), (u_native)m_pInflictor->pDriver, false);
        }
    }
    CPed *GetKnockedDownPed() const;
    CVehicle *GetInflictor() const { return m_pInflictor; }
    virtual float GetLocalSoundLevel() const { return 100.0f; }  // vtable 13
};

class CEventPedEnteredMyVehicle : public CEventEditableResponse
{
protected:
    CPed *m_pPedThatEnteredVehicle;
    CVehicle *m_pVehicle;
    int m_iTargetDoor;
public:
    CEventPedEnteredMyVehicle(const CPed *, const CVehicle *, const int);
    virtual ~CEventPedEnteredMyVehicle();  // vtable 0
    virtual int GetEventType() const { return 17; }  // vtable 2
    virtual int GetEventPriority() const { return 39; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventPedEnteredMyVehicle(m_pPedThatEnteredVehicle, m_pVehicle, m_iTargetDoor); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsAlive() && pPed->m_pMyVehicle && pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle == m_pVehicle)
            return m_pPedThatEnteredVehicle != NULL;
        return false;
    }
    virtual CEntity *GetSourceEntity() const { return m_pPedThatEnteredVehicle; }  // vtable 11
    virtual float GetLocalSoundLevel() const { return 60.0f; }  // vtable 13
    CVehicle *GetVehicle() const { return m_pVehicle; }
    CPed *GetPedThatEnteredVehicle() const { return m_pPedThatEnteredVehicle; }
    int GetTargetDoor() const { return m_iTargetDoor; }
};

class CEventRevived : public CEvent
{
public:
    CEventRevived();
    virtual ~CEventRevived();  // vtable 0
    virtual int GetEventType() const { return 18; }  // vtable 2
    virtual int GetEventPriority() const { return 74; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventRevived(); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->GetCharCreatedBy() == 2)  // a mission char; the name of 2 isn't in the DWARF
            return false;
        return !pPed->IsAlive();
    }
};

class CEventChatPartner : public CEvent
{
    bool m_bIsLeader;
    CPed *m_pOtherPed;
public:
    CEventChatPartner(const bool, CPed *);
    virtual ~CEventChatPartner();  // vtable 0
    virtual int GetEventType() const { return 19; }  // vtable 2
    virtual int GetEventPriority() const { return 5; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventChatPartner(m_bIsLeader, m_pOtherPed); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive() && m_pOtherPed; }  // vtable 6
    const bool IsLeader() const { return m_bIsLeader; }
    CPed *GetOtherPed() const { return m_pOtherPed; }
};

class CEventSexyPed : public CEventEditableResponse
{
    CPed *m_pSexyPed;
public:
    CEventSexyPed(CPed *);
    virtual ~CEventSexyPed();  // vtable 0
    virtual int GetEventType() const { return 20; }  // vtable 2
    virtual int GetEventPriority() const { return 4; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventSexyPed(m_pSexyPed); }  // vtable 17
    virtual CEntity *GetSourceEntity() const { return m_pSexyPed; }  // vtable 11
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!pPed->IsAlive() || !m_pSexyPed || !m_pSexyPed->IsAlive())
            return false;
        if (g_ikChainMan.IsLooking(pPed) && g_ikChainMan.GetLookAtEntity(pPed) == m_pSexyPed)
            return false;
        CTask *pTask = pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_PARTNER_DEAL);
        if (!pTask)
            pTask = pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_BE_IN_COUPLE);
        if (!pTask)
            pTask = pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_PARTNER_GREET);
        if (pTask)
        {
            CTask *pOtherTask = m_pSexyPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_PARTNER_DEAL);
            if (!pOtherTask)
                pOtherTask = m_pSexyPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_BE_IN_COUPLE);
            if (!pOtherTask)
                pOtherTask = m_pSexyPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_PARTNER_GREET);
            if (pOtherTask && pTask->GetTaskType() == pOtherTask->GetTaskType())
                return false;
        }
        return true;
    }
    CPed *GetSexyPed() const { return m_pSexyPed; }
};

class CEventSexyVehicle : public CEvent
{
    CVehicle *m_pSexyVehicle;
public:
    CEventSexyVehicle(CVehicle *);
    virtual ~CEventSexyVehicle();  // vtable 0
    virtual int GetEventType() const { return 21; }  // vtable 2
    virtual int GetEventPriority() const { return 3; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventSexyVehicle(m_pSexyVehicle); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive() && m_pSexyVehicle; }  // vtable 6
    CVehicle *GetSexyVehicle() const { return m_pSexyVehicle; }
};

class CEventPedToChase : public CEvent
{
    CPed *m_pPedToChase;
public:
    CEventPedToChase(CPed *);
    virtual ~CEventPedToChase();  // vtable 0
    virtual int GetEventType() const { return 25; }  // vtable 2
    virtual int GetEventPriority() const { return 1; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventPedToChase(m_pPedToChase); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive(); }  // vtable 6
    CPed *GetPedToChase() const { return m_pPedToChase; }
};

class CEventPedToFlee : public CEvent
{
    CPed *m_pPedToFlee;
public:
    CEventPedToFlee(CPed *);
    virtual ~CEventPedToFlee();  // vtable 0
    virtual int GetEventType() const { return 26; }  // vtable 2
    virtual int GetEventPriority() const { return 2; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventPedToFlee(m_pPedToFlee); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive(); }  // vtable 6
    CPed *GetPedToFlee() const { return m_pPedToFlee; }
};

class CEventAttractor : public CEventEditableResponse
{
protected:
    C2dEffect *m_pEffect;
    CEntity *m_pEntity;
    bool8 m_forceUse;
public:
    CEventAttractor(C2dEffect *, CEntity *, bool8);
    virtual ~CEventAttractor();  // vtable 0
    virtual int GetEventType() const { return 27; }  // vtable 2
    virtual int GetEventPriority() const { return 0; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventAttractor(m_pEffect, m_pEntity, m_forceUse); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const;  // vtable 6
    C2dEffect *GetEffect() const { return m_pEffect; }
    CEntity *GetEntity() const;
    static bool IsEffectActive(const CEntity *pEntity, const C2dEffect *pEffect);
};

class CEventScriptedAttractor : public CEventAttractor
{
public:
    CEventScriptedAttractor(C2dEffect *, CEntity *);
    virtual ~CEventScriptedAttractor();  // vtable 0
    virtual int GetEventType() const { return 48; }  // vtable 2
    virtual CEvent *CloneEditable() const { return new CEventScriptedAttractor(m_pEffect, m_pEntity); }  // vtable 17
};

class CEventVehicleToSteal : public CEvent
{
    CVehicle *m_pVehicle;
public:
    CEventVehicleToSteal(CVehicle *);
    virtual ~CEventVehicleToSteal();  // vtable 0
    virtual int GetEventType() const { return 28; }  // vtable 2
    virtual int GetEventPriority() const { return 7; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventVehicleToSteal(m_pVehicle); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!pPed->IsAlive() || !m_pVehicle)
            return false;
        CTaskComplexEnterCarAsDriver *pTask = (CTaskComplexEnterCarAsDriver *)FindPlayerPed(-1)->GetPedIntelligence()->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
        if (pTask && pTask->GetTargetVehicle())
            return false;
        if (m_pVehicle == FindPlayerPed(-1)->m_pMyVehicle)
        {
            if (CTheScripts::IsPlayerOnAMission())
                return false;
            if (CPad::GetPad(0)->DisablePlayerControls & 0x20)
                return false;
        }
        switch (pPed->GetPedType())
        {
        case PEDTYPE_COP:
            return pPed->m_pMyVehicle == m_pVehicle;
        case PEDTYPE_CRIMINAL:
            return pPed->m_pMyVehicle != m_pVehicle;
        }
        return false;
    }
    CVehicle *GetVehicle() const { return m_pVehicle; }
};

class CEventAcquaintancePed : public CEventEditableResponse
{
protected:
    CPed *m_pAcquaintancePed;
public:
    CEventAcquaintancePed(CPed *);
    virtual ~CEventAcquaintancePed();  // vtable 0
    virtual int GetEventType() const = 0;  // vtable 2
    virtual int GetEventPriority() const = 0;  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const = 0;  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (m_pAcquaintancePed && !pPed->m_pFire && pPed->IsAlive() && m_pAcquaintancePed->IsAlive())
            return !CPedGroups::AreInSameGroup(pPed, m_pAcquaintancePed);
        return false;
    }
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const  // vtable 7
{
        if (!m_pAcquaintancePed)
            return false;
        if (pPedGroup->GetGroupMembership()->IsMember(m_pAcquaintancePed))
            return false;
        if ((GetEventType() == CEventTypes::EVENT_ACQUAINTANCE_PED_RESPECT || GetEventType() == CEventTypes::EVENT_ACQUAINTANCE_PED_LIKE) && m_pAcquaintancePed == pPedGroup->m_lastPedRespondedTo)
            return false;
        if (GetEventType() == CEventTypes::EVENT_ACQUAINTANCE_PED_RESPECT || GetEventType() == CEventTypes::EVENT_ACQUAINTANCE_PED_LIKE)
        {
            if (pPedGroup->GetGroupMembership()->GetLeader() && pPedGroup->GetGroupMembership()->GetLeader()->IsPlayer())
                return false;
            if (CPedGroups::ms_groups[FindPlayerPed(-1)->GetPlayerData()->m_PlayerGroup].GetGroupMembership()->IsMember(m_pAcquaintancePed))
                return false;
        }
        return true;
    }
    virtual CEntity *GetSourceEntity() const { return m_pAcquaintancePed; }  // vtable 11
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if (otherEvent.GetEventType() == GetEventType())
        {
            const CEventAcquaintancePed &other = (const CEventAcquaintancePed &)otherEvent;
            bool bThisIsPlayer = m_pAcquaintancePed && m_pAcquaintancePed->IsPlayer();
            bool bOtherIsPlayer = other.m_pAcquaintancePed && other.m_pAcquaintancePed->IsPlayer();
            return bThisIsPlayer && !bOtherIsPlayer;
        }
        return CEvent::TakesPriorityOver(otherEvent);
    }
    CPed *GetAcquaintancePed() const { return m_pAcquaintancePed; }
};

class CEventAcquaintancePedRespect : public CEventAcquaintancePed
{
public:
    CEventAcquaintancePedRespect(CPed *);
    virtual ~CEventAcquaintancePedRespect();  // vtable 0
    virtual int GetEventType() const { return 39; }  // vtable 2
    virtual int GetEventPriority() const { return 23; }  // vtable 3
    virtual CEvent *CloneEditable() const { return new CEventAcquaintancePedRespect(m_pAcquaintancePed); }  // vtable 17
};

class CEventAcquaintancePedLike : public CEventAcquaintancePed
{
public:
    CEventAcquaintancePedLike(CPed *);
    virtual ~CEventAcquaintancePedLike();  // vtable 0
    virtual int GetEventType() const { return 38; }  // vtable 2
    virtual int GetEventPriority() const { return 22; }  // vtable 3
    virtual CEvent *CloneEditable() const { return new CEventAcquaintancePedLike(m_pAcquaintancePed); }  // vtable 17
};

class CEventAcquaintancePedDislike : public CEventAcquaintancePed
{
public:
    CEventAcquaintancePedDislike(CPed *);
    virtual ~CEventAcquaintancePedDislike();  // vtable 0
    virtual int GetEventType() const { return 37; }  // vtable 2
    virtual int GetEventPriority() const { return 24; }  // vtable 3
    virtual CEvent *CloneEditable() const { return new CEventAcquaintancePedDislike(m_pAcquaintancePed); }  // vtable 17
};

class CEventAcquaintancePedHate : public CEventAcquaintancePed
{
public:
    CEventAcquaintancePedHate(CPed *);
    virtual ~CEventAcquaintancePedHate();  // vtable 0
    virtual int GetEventType() const { return 36; }  // vtable 2
    virtual int GetEventPriority() const { return 26; }  // vtable 3
    virtual CEvent *CloneEditable() const { return new CEventAcquaintancePedHate(m_pAcquaintancePed); }  // vtable 17
};

class CEventAcquaintancePedHateBadlyLit : public CEventAcquaintancePed
{
    int m_iTimeSpotted;
    CVector m_vTargetPosAtSpotTime;
public:
    CEventAcquaintancePedHateBadlyLit(CPed *, const int, const CVector &);
    virtual ~CEventAcquaintancePedHateBadlyLit();  // vtable 0
    virtual int GetEventType() const { return 63; }  // vtable 2
    virtual int GetEventPriority() const { return 25; }  // vtable 3
    virtual CEvent *CloneEditable() const { return new CEventAcquaintancePedHateBadlyLit(m_pAcquaintancePed, m_iTimeSpotted, m_vTargetPosAtSpotTime); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (m_pAcquaintancePed && !pPed->m_pFire && pPed->IsAlive() && m_pAcquaintancePed->IsAlive() && !CPedGroups::AreInSameGroup(pPed, m_pAcquaintancePed))
        {
            CEvent *pEvent = pPed->GetPedIntelligence()->GetCurrentEvent();
            if (pEvent && pEvent->GetEventType() == CEventTypes::EVENT_ACQUAINTANCE_PED_HATE_BADLY_LIT && pEvent->GetSourceEntity() == GetSourceEntity())
            {
                const CEventAcquaintancePedHateBadlyLit *pOther = (const CEventAcquaintancePedHateBadlyLit *)pEvent;
                return m_iTimeSpotted - pOther->m_iTimeSpotted >= 2000 && (m_vTargetPosAtSpotTime - pOther->m_vTargetPosAtSpotTime).MagnitudeSqr() >= 1.0f;
            }
            return true;
        }
        return false;
    }
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
    int GetTimeSpotted() const;
    const CVector &GetTargetPosAtSpotTime() const { return m_vTargetPosAtSpotTime; }
};

class CEventSeenCop : public CEventAcquaintancePed
{
public:
    CEventSeenCop(CPed *);
    virtual ~CEventSeenCop();  // vtable 0
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (m_pAcquaintancePed && !pPed->m_pFire && pPed->IsAlive() && m_pAcquaintancePed->IsAlive())
            return !CPedGroups::AreInSameGroup(pPed, m_pAcquaintancePed);
        return false;
    }
    virtual int GetEventType() const { return 72; }  // vtable 2
    virtual int GetEventPriority() const { return 21; }  // vtable 3
    virtual CEvent *CloneEditable() const { return new CEventSeenCop(m_pAcquaintancePed); }  // vtable 17
};

class CEventVehicleThreat : public CEventEditableResponse
{
    CVehicle *m_pThreatVehicle;
public:
    CEventVehicleThreat(CVehicle *);
    virtual ~CEventVehicleThreat();  // vtable 0
    virtual int GetEventType() const { return 30; }  // vtable 2
    virtual int GetEventPriority() const { return 19; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventVehicleThreat(m_pThreatVehicle); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive(); }  // vtable 6
    const CVehicle *GetThreatVehicle() const;
};

class CEventKnockOffBike : public CEvent
{
public:
    CVector m_vecColSpeed;
    CVector m_vecColNormal;
    float m_fCollisionImpulse;
    float m_fPedDamage;
    int m_nDownTime;
    CPed *m_pDraggingPed;
    int8 m_nDirn;
    mutable uint8 m_bWasDriver : 1;  // set by AffectsPed (const)
    uint8 m_bForce : 1;
private:
    int8 m_eWeaponUsed;
    int8 m_nExitDoor;
    CVehicle *m_pVehicle;
public:
    CEventKnockOffBike();
    CEventKnockOffBike(CVehicle *, const CVector &, const CVector &, float, float, eWeaponType, int8, const int, CPed *, const bool, const bool);
    CEventKnockOffBike(const CEventKnockOffBike &);
    virtual ~CEventKnockOffBike();  // vtable 0
    CEventKnockOffBike &operator=(const CEventKnockOffBike &src);
    virtual int GetEventType() const { return 8; }  // vtable 2
    virtual int GetEventPriority() const { return 70; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventKnockOffBike(*this); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!pPed->IsAlive())
            return false;
        if (m_pVehicle && m_pVehicle->GetStatus() == 12)  // the status's name isn't in the DWARF
            return false;
        if (pPed->m_nPedFlags.CantBeKnockedOffBike == 1 && !m_bForce)
            return false;
        if (!m_pVehicle)
            return false;
        if (m_pVehicle->pDriver == pPed)
        {
            m_bWasDriver = true;
            return true;
        }
        for (int i = 0; i < 3; i++)
        {
            if (m_pVehicle->pPassengers[i] == pPed)
                return true;
        }
        return false;
    }
    virtual float GetLocalSoundLevel() const { return 60.0f; }  // vtable 13
    virtual bool IsCriminalEvent() const { return true; }  // vtable 8
    virtual void ReportCriminalEvent(CPed *pPed) const  // vtable 9
{
        if (IsCriminalEvent() && pPed->GetPedType() == PEDTYPE_COP && m_pDraggingPed && m_pDraggingPed->IsPlayer())
            FindPlayerWanted(-1)->RegisterCrime(CRIME_SHOOT_COP, pPed->GetPosition(), (u_native)pPed, false);
    }
    const CVehicle *GetVehicle() const { return m_pVehicle; }
    int GetDownTime() const { return m_nDownTime; }
    void SetPedOutCar(CPed *pPed);
    AnimationId CalcForcesAndAnims(CPed *pPed);
    bool SetPedSafePosition(CPed *pPed);
    CPed *GetDraggingPed() const { return m_pDraggingPed; }
    bool GetWasDriver() const { return m_bWasDriver; }
    void ForceKnockOffBike() { m_bForce = true; }
    eWeaponType GetWeaponUsed() { return (eWeaponType)m_eWeaponUsed; }
private:
    void From(const CEventKnockOffBike &src);
};

class CEventGunAimedAt : public CEventEditableResponse
{
    CPed *m_pAggressorPed;
public:
    CEventGunAimedAt(CPed *);
    virtual ~CEventGunAimedAt();  // vtable 0
    virtual int GetEventType() const { return 31; }  // vtable 2
    virtual int GetEventPriority() const { return 50; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventGunAimedAt(m_pAggressorPed); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsPlayer())
            return false;
        if (pPed->GetPedIntelligence()->GetTaskActive() && pPed->GetPedIntelligence()->GetTaskActive()->GetTaskType() == CTaskTypes::TASK_COMPLEX_REACT_TO_GUN_AIMED_AT)
            return false;
        if (!m_pAggressorPed)
            return false;
        if (!pPed->GetPedIntelligence()->IsInSeeingRange(m_pAggressorPed->GetPosition()))
            return false;
        if (!pPed->IsAlive())
            return false;
        if (CPedGroups::AreInSameGroup(pPed, m_pAggressorPed))
            return false;
        if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle && pPed->m_pMyVehicle->IsPassenger(pPed) && pPed->m_pMyVehicle->pDriver)
            return false;
        if (pPed->GetPedType() == PEDTYPE_COP)
            CCrime::ReportCrime(CRIME_TARGET_COP, pPed, FindPlayerPed(-1));
        return true;
    }
    virtual CEntity *GetSourceEntity() const { return m_pAggressorPed; }  // vtable 11
    virtual bool IsCriminalEvent() const  // vtable 8
    {
        if (m_pAggressorPed && m_pAggressorPed->IsPlayer())
            return true;
        return false;
    }
    virtual void ReportCriminalEvent(CPed *pPed) const  // vtable 9
{
        if (IsCriminalEvent())
            CPedType::PoliceDontCareAboutCrimesAgainstPedType(pPed->GetPedType());
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if (m_pAggressorPed && m_pAggressorPed->IsPlayer() && otherEvent.GetSourceEntity() != m_pAggressorPed)
        {
            switch (otherEvent.GetEventType())
            {
            case CEventTypes::EVENT_DAMAGE:
            case CEventTypes::EVENT_ACQUAINTANCE_PED_HATE:
            case CEventTypes::EVENT_ACQUAINTANCE_PED_RESPECT:
                return true;
            }
        }
        return CEvent::TakesPriorityOver(otherEvent);
    }
    CPed *GetAggressorPed() const { return m_pAggressorPed; }
    static void AddGunAimedAtEventToVehicleOccupants(const CVehicle &vehicle, CPed *pAggressorPed);
};

class CEventScriptCommand : public CEvent
{
protected:
    int m_iTaskPriority;
    CTask *m_pTask;
    bool m_bAcceptWhenDead;
public:
    CEventScriptCommand(const int, CTask *, const bool);
    virtual ~CEventScriptCommand();  // vtable 0
    virtual int GetEventType() const { return 32; }  // vtable 2
    virtual int GetEventPriority() const  // vtable 3
{
        if (m_bAcceptWhenDead)
            return 75;
        if (m_pTask)
        {
            if (m_pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_NAMED_ANIM && ((CTaskSimpleRunNamedAnim *)m_pTask)->GetIsDontInterrupt())
                return 71;
            if (m_pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_DIE)
                return 71;
            if (m_pTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_SWIM || m_pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE || m_pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_DIE)
                return 71;
        }
        return 53;
    }
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventScriptCommand(m_iTaskPriority, m_pTask, m_bAcceptWhenDead); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive() || m_bAcceptWhenDead; }  // vtable 6
    virtual bool IsValid(CPed *pPed) const  // vtable 15
{
        if (pPed)
            return pPed->IsAlive();
        return CEvent::IsValid(pPed);
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if ((m_bAcceptWhenDead && otherEvent.GetEventType() == CEventTypes::EVENT_DEATH) || (m_bAcceptWhenDead && otherEvent.GetEventType() == CEventTypes::EVENT_DAMAGE))
            return true;
        return CEvent::TakesPriorityOver(otherEvent);
    }
    virtual CTask *CloneScriptTask() const { return m_pTask ? m_pTask->Clone() : NULL; }  // vtable 17
    int GetTaskPriority() const { return m_iTaskPriority; }
    CTask *GetTask() const { return m_pTask; }
};

class CEventInAir : public CEvent
{
public:
    CEventInAir();
    virtual ~CEventInAir();  // vtable 0
    virtual int GetEventType() const { return 33; }  // vtable 2
    virtual int GetEventPriority() const { return 61; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventInAir(); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        CTask *pTask = pPed->GetPedIntelligence()->GetTaskActive();
        if (pTask && (pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_USE_SWAT_ROPE || pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_DIVE_FROM_ATTACHED_ENTITY_AND_GET_UP || pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_IN_AIR_AND_LAND))
            return false;
        CTask *pSimplestTask = pPed->GetPedIntelligence()->GetTaskActiveSimplest();
        if (pSimplestTask && pSimplestTask->GetTaskType() == CTaskTypes::TASK_SIMPLE_FALL)
            return false;
        if (pPed->m_pDamageEntity || !pPed->m_nFlags.bUsesCollision || pPed->m_pAttachToEntity)
            return false;
        if (!CPedGeometryAnalyser::IsInAir(*pPed))
            return false;
        return pPed->IsAlive();
    }
};

class CEventVehicleDied : public CEvent
{
    CVehicle *m_pDeadVehicle;
    mutable bool m_bLeavingVehicle;  // set by AffectsPed (const); DWARF doesn't record mutable
public:
    CEventVehicleDied(CVehicle *);
    virtual ~CEventVehicleDied();  // vtable 0
    virtual int GetEventType() const { return 35; }  // vtable 2
    virtual int GetEventPriority() const { return 72; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventVehicleDied(m_pDeadVehicle); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!pPed->IsAlive())
            return false;
        if (!m_bLeavingVehicle)
            m_bLeavingVehicle = pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR) != NULL;
        if (!m_bLeavingVehicle && !pPed->m_nPedFlags.bInVehicle)
            return false;
        return m_pDeadVehicle && pPed->m_pMyVehicle == m_pDeadVehicle;
    }
    CVehicle *GetDeadVehicle() { return m_pDeadVehicle; }
};

class CEventHealthLow : public CEventEditableResponse
{
public:
    CEventHealthLow();
    virtual ~CEventHealthLow();  // vtable 0
    virtual int GetEventType() const { return 53; }  // vtable 2
    virtual int GetEventPriority() const { return 68; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventHealthLow(); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive(); }  // vtable 6
};

class CEventHealthReallyLow : public CEventEditableResponse
{
public:
    CEventHealthReallyLow();
    virtual ~CEventHealthReallyLow();  // vtable 0
    virtual int GetEventType() const { return 52; }  // vtable 2
    virtual int GetEventPriority() const { return 69; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventHealthReallyLow(); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive(); }  // vtable 6
};

class CEventLowAngerAtPlayer : public CEventEditableResponse
{
public:
    CEventLowAngerAtPlayer();
    virtual ~CEventLowAngerAtPlayer();  // vtable 0
    virtual int GetEventType() const { return 50; }  // vtable 2
    virtual int GetEventPriority() const { return 33; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventLowAngerAtPlayer(); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive(); }  // vtable 6
};

class CEventHighAngerAtPlayer : public CEventEditableResponse
{
public:
    CEventHighAngerAtPlayer();
    virtual ~CEventHighAngerAtPlayer();  // vtable 0
    virtual int GetEventType() const { return 51; }  // vtable 2
    virtual int GetEventPriority() const { return 34; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventHighAngerAtPlayer(); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const { return pPed->IsAlive(); }  // vtable 6
};

class CEventLeaderEnteredCarAsDriver : public CEventEditableResponse
{
    CVehicle *m_pVehicle;
public:
    CEventLeaderEnteredCarAsDriver(CVehicle *);
    virtual ~CEventLeaderEnteredCarAsDriver();  // vtable 0
    virtual int GetEventType() const { return 54; }  // vtable 2
    virtual int GetEventPriority() const { return 46; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventLeaderEnteredCarAsDriver(m_pVehicle); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const { return false; }  // vtable 6
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const  // vtable 7
{
        if (m_pVehicle && pPedGroup->m_followLeader)
        {
            for (int i = 0; i < 7; i++)
            {
                CPed *pMember = pPedGroup->GetGroupMembership()->GetMember(i);
                if (pMember && (!pMember->m_nPedFlags.bInVehicle || pMember->m_pMyVehicle != m_pVehicle || pMember->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR)))
                    return true;
            }
        }
        return false;
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
    CVehicle *GetVehicle() const;
};

class CEventLeaderExitedCarAsDriver : public CEventEditableResponse
{
public:
    CEventLeaderExitedCarAsDriver();
    virtual ~CEventLeaderExitedCarAsDriver();  // vtable 0
    virtual int GetEventType() const { return 55; }  // vtable 2
    virtual int GetEventPriority() const { return 47; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventLeaderExitedCarAsDriver(); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const { return false; }  // vtable 6
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const  // vtable 7
{
        CPedGroupMembership *pMembership = pPedGroup->GetGroupMembership();
        for (int i = 0; i < 7; i++)
        {
            CPed *pMember = pMembership->GetMember(i);
            if (pMember)
            {
                if (pMember->m_pMyVehicle && pMember->m_nPedFlags.bInVehicle && pMember->m_pMyVehicle == pMembership->GetLeader()->m_pMyVehicle)
                    return true;
                if (pMember->GetPedIntelligence()->FindTaskByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER))
                    return true;
                if (pMember->GetPedIntelligence()->FindTaskByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER_WAIT))
                    return true;
            }
        }
        return false;
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
};

class CEventLeaderQuitEnteringCarAsDriver : public CEvent
{
public:
    CEventLeaderQuitEnteringCarAsDriver();
    virtual ~CEventLeaderQuitEnteringCarAsDriver();  // vtable 0
    virtual int GetEventType() const { return 57; }  // vtable 2
    virtual int GetEventPriority() const { return 48; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventLeaderQuitEnteringCarAsDriver(); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return false; }  // vtable 6
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const  // vtable 7
    {
        const CEventGroupEvent *pEvent = pPedGroup->GetGroupIntelligence()->GetCurrentEvent();
        if (pEvent && pEvent->GetBaseEvent()->GetEventType() == CEventTypes::EVENT_LEADER_ENTERED_CAR_AS_DRIVER)
            return true;
        return false;
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
};

class CEventOnFire : public CEvent
{
public:
    CEventOnFire();
    virtual ~CEventOnFire();  // vtable 0
    virtual int GetEventType() const { return 58; }  // vtable 2
    virtual int GetEventPriority() const { return 66; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventOnFire(); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!pPed->m_pFire)
            return false;
        if (pPed->m_nPhysicalFlags.bNotDamagedByFlames)
            return false;
        CTask *pTask = pPed->GetPedIntelligence()->GetTaskActive();
        if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_ON_FIRE)
            return false;
        CTask *pTaskSecondary = pPed->GetPedIntelligence()->GetTaskSecondaryPartialAnim();
        if (pTaskSecondary && pTaskSecondary->GetTaskType() == CTaskTypes::TASK_SIMPLE_PLAYER_ON_FIRE)
            return false;
        return pPed->IsAlive();
    }
    virtual float GetLocalSoundLevel() const { return 60.0f; }  // vtable 13
};

class CEventVehicleOnFire : public CEventEditableResponse
{
    CVehicle *m_pVehicleOnFire;
public:
    CEventVehicleOnFire(CVehicle *);
    virtual ~CEventVehicleOnFire();  // vtable 0
    virtual int GetEventType() const { return 79; }  // vtable 2
    virtual int GetEventPriority() const { return 54; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventVehicleOnFire(m_pVehicleOnFire); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!m_pVehicleOnFire)
            return false;
        if (pPed->m_pMyVehicle && pPed->m_pMyVehicle != m_pVehicleOnFire && pPed->m_nPedFlags.bInVehicle)
            return false;
        if (pPed->IsPlayer() || !pPed->IsAlive())
            return false;
        CPedGroup *pGroup = CPedGroups::GetPedsGroup(pPed);
        if (pGroup && !pGroup->GetGroupMembership()->IsLeader(pPed) && pPed->m_nPedFlags.bInVehicle)
            return false;
        if (pPed->m_nPedFlags.bInVehicle)
            return true;
        return (pPed->GetPosition() - m_pVehicleOnFire->GetPosition()).MagnitudeSqr() <= 100.0f;
    }
    virtual float GetLocalSoundLevel() const { return 60.0f; }  // vtable 13
    CVehicle *GetVehicleOnFire() const { return m_pVehicleOnFire; }
};

class CEventPotentialWalkIntoBuilding : public CEventBuildingCollision
{
public:
    CEventPotentialWalkIntoBuilding(const CBuilding *, const CVector &, const CVector &, const int);
    virtual ~CEventPotentialWalkIntoBuilding();  // vtable 0
    virtual int GetEventType() const { return 60; }  // vtable 2
    virtual int GetEventPriority() const { return 30; }  // vtable 3
    virtual CEvent *Clone() const { return new CEventPotentialWalkIntoBuilding(m_pBuilding, m_vNormal, m_vPos, m_iMoveState); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsPlayer())
            return false;
        if (!pPed->IsAlive() || pPed->m_pAttachToEntity)
            return false;
        if (m_iMoveState == PEDMOVE_STILL)
            return false;
        if (pPed->GetPedIntelligence()->GetCurrentEventType() == CEventTypes::EVENT_BUILDING_COLLISION && ((CEventBuildingCollision *)pPed->GetPedIntelligence()->GetCurrentEvent())->GetBuilding() == m_pBuilding)
            return false;
        if (pPed->GetPedIntelligence()->GetCurrentEventType() == CEventTypes::EVENT_BUILDING_COLLISION && ((CEventBuildingCollision *)pPed->GetPedIntelligence()->GetCurrentEvent())->GetBuilding() == m_pBuilding)
            return false;
        CTask *pTask = pPed->GetPedIntelligence()->GetTaskActive();
        if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_REACT_TO_GUN_AIMED_AT)
            return false;
        return true;
    }
};

class CEventHitByWaterCannon : public CEvent
{
    CVector m_vPos;
    CVector m_vVel;
public:
    CEventHitByWaterCannon(const CVector &, const CVector &);
    virtual ~CEventHitByWaterCannon();  // vtable 0
    virtual int GetEventType() const { return 64; }  // vtable 2
    virtual int GetEventPriority() const { return 64; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventHitByWaterCannon(m_vPos, m_vVel); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!pPed->IsAlive())
            return false;
        CTask *pTask = pPed->GetPedIntelligence()->GetTaskActive();
        if (pTask && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_FALL_AND_GET_UP)
            return false;
        return true;
    }
    virtual float GetLocalSoundLevel() const { return 55.0f; }  // vtable 13
    const CVector &GetPosition() const { return m_vPos; }
    const CVector &GetVelocity() const { return m_vVel; }
};

class CEventInWater : public CEvent
{
    float m_fBuoyancyFraction;
public:
    CEventInWater(float);
    virtual ~CEventInWater();  // vtable 0
    virtual int GetEventType() const { return 66; }  // vtable 2
    virtual int GetEventPriority() const { return 62; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventInWater(m_fBuoyancyFraction); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        CTask *pTask = pPed->GetPedIntelligence()->GetTaskActive();
        bool bIsPlayer = pPed->IsPlayer();
        if (pTask && !bIsPlayer && pTask->GetTaskType() == CTaskTypes::TASK_COMPLEX_IN_WATER)
            return false;
        return pPed->IsAlive();
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if (otherEvent.GetEventType() == CEventTypes::EVENT_KNOCK_OFF_BIKE || otherEvent.GetEventType() == CEventTypes::EVENT_DAMAGE || (otherEvent.GetEventType() == CEventTypes::EVENT_STUCK_IN_AIR && m_fBuoyancyFraction > 1.0f))
            return true;
        return CEvent::TakesPriorityOver(otherEvent);
    }
    float GetBuoyancyFraction() { return m_fBuoyancyFraction; }
};

class CEventStuckInAir : public CEvent
{
    CPed *m_pPed;
public:
    CEventStuckInAir(CPed *);
    virtual ~CEventStuckInAir();  // vtable 0
    virtual int GetEventType() const { return 93; }  // vtable 2
    virtual int GetEventPriority() const  // vtable 3
{
        if (m_pPed && m_pPed->GetPedIntelligence()->GetCurrentEventType() != CEventTypes::EVENT_STUCK_IN_AIR && m_pPed->GetPedIntelligence()->GetNumEventsInQueue() > 1)
            return 75;
        return 63;
    }
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventStuckInAir(m_pPed); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->m_nPedFlags.bIsStanding)
            return false;
        return pPed->GetPedIntelligence()->IsPedStuckInAir();
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if (otherEvent.GetEventPriority() <= 73 && otherEvent.GetEventType() != CEventTypes::EVENT_STUCK_IN_AIR)
            return true;
        return CEvent::TakesPriorityOver(otherEvent);
    }
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
};

class CEventInteriorUseInfo : public CEvent
{
public:
    InteriorInfo_t *m_pInteriorInfo;
    Interior_c *m_pInterior;
    int32 m_duration;
    bool8 m_doInstantly;
    CEventInteriorUseInfo(InteriorInfo_t *, Interior_c *, int32, bool8);
    virtual ~CEventInteriorUseInfo();  // vtable 0
    virtual int GetEventType() const { return 81; }  // vtable 2
    virtual int GetEventPriority() const { return 9; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventInteriorUseInfo(m_pInteriorInfo, m_pInterior, m_duration, m_doInstantly); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
    virtual bool IsValid(CPed *pPed) const  // vtable 15
{
        if (pPed)
            return pPed->IsAlive();
        return CEvent::IsValid(pPed);
    }
};

class CEventSignalAtPed : public CEvent
{
public:
    CPed *m_pPed;
    int32 m_initialPause;
    bool8 m_playAnimAtEnd;
    CEventSignalAtPed(CPed *, int32, bool8);
    virtual ~CEventSignalAtPed();  // vtable 0
    virtual int GetEventType() const { return 88; }  // vtable 2
    virtual int GetEventPriority() const { return 10; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventSignalAtPed(m_pPed, m_initialPause, m_playAnimAtEnd); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
    virtual bool IsValid(CPed *pPed) const  // vtable 15
{
        if (pPed)
            return pPed->IsAlive();
        return CEvent::IsValid(pPed);
    }
};

class CEventLeanOnVehicle : public CEvent
{
public:
    CVehicle *m_pVehicle;
    int32 m_time;
    CEventLeanOnVehicle(CVehicle *, int32);
    virtual ~CEventLeanOnVehicle();  // vtable 0
    virtual int GetEventType() const { return 92; }  // vtable 2
    virtual int GetEventPriority() const { return 12; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventLeanOnVehicle(m_pVehicle, m_time); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
    virtual bool IsValid(CPed *pPed) const  // vtable 15
{
        if (pPed)
            return pPed->IsAlive();
        return CEvent::IsValid(pPed);
    }
};

class CEventPassObject : public CEvent
{
public:
    CPed *m_pPed;
    bool8 m_isPasser;
    CEventPassObject(CPed *, bool8);
    virtual ~CEventPassObject();  // vtable 0
    virtual int GetEventType() const { return 89; }  // vtable 2
    virtual int GetEventPriority() const { return 11; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventPassObject(m_pPed, m_isPasser); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
    virtual bool IsValid(CPed *pPed) const  // vtable 15
{
        if (pPed)
            return pPed->IsAlive();
        return CEvent::IsValid(pPed);
    }
};

class CEventNewGangMember : public CEvent
{
public:
    CPed *m_pPed;
    CEventNewGangMember(CPed *);
    virtual ~CEventNewGangMember();  // vtable 0
    virtual int GetEventType() const { return 90; }  // vtable 2
    virtual int GetEventPriority() const { return 42; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventNewGangMember(m_pPed); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
};

class CEventDontJoinPlayerGroup : public CEvent
{
public:
    CPed *m_pPed;
    CEventDontJoinPlayerGroup(CPed *);
    virtual ~CEventDontJoinPlayerGroup();  // vtable 0
    virtual int GetEventType() const { return 94; }  // vtable 2
    virtual int GetEventPriority() const { return 43; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventDontJoinPlayerGroup(m_pPed); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
};

class CEventCreatePartnerTask : public CEvent
{
public:
    int32 m_type;
    CPed *m_pPartner;
    bool8 m_isLeader;
    float m_meetDist;
    CEventCreatePartnerTask(int32, CPed *, bool8, float);
    virtual ~CEventCreatePartnerTask();  // vtable 0
    virtual int GetEventType() const { return 70; }  // vtable 2
    virtual int GetEventPriority() const { return 6; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventCreatePartnerTask(m_type, m_pPartner, m_isLeader, m_meetDist); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
};

class CEventCopCarBeingStolen : public CEvent
{
    CPed *m_pCriminal;
    CVehicle *m_pTargetVehicle;
public:
    CEventCopCarBeingStolen(CPed *, CVehicle *);
    virtual ~CEventCopCarBeingStolen();  // vtable 0
    virtual int GetEventType() const { return 16; }  // vtable 2
    virtual int GetEventPriority() const { return 38; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventCopCarBeingStolen(m_pCriminal, m_pTargetVehicle); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
    {
        if (m_pCriminal && m_pTargetVehicle && m_pCriminal->IsAlive() && pPed->IsAlive() && pPed->GetPedType() == PEDTYPE_COP && m_pTargetVehicle == pPed->m_pMyVehicle)
            return pPed->m_nPedFlags.bInVehicle;
        return false;
    }
    CPed *GetCriminal() const { return m_pCriminal; }
    CVehicle *GetTargetVehicle() const { return m_pTargetVehicle; }
};

class CEventVehicleDamage : public CEventEditableResponse
{
protected:
    CVehicle *m_pVehicle;
    CEntity *m_pInflictor;
    eWeaponType m_eWeaponUsed;
public:
    CEventVehicleDamage(CVehicle *, CEntity *, const eWeaponType);
    virtual ~CEventVehicleDamage();  // vtable 0
    virtual int GetEventPriority() const { return 49; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!pPed->IsAlive() || !m_pInflictor)
            return false;
        if (pPed->m_nPedFlags.bInVehicle && pPed->m_pMyVehicle && pPed->m_pMyVehicle->IsPassenger(pPed) && pPed->m_pMyVehicle->pDriver)
            return false;
        return m_pVehicle && pPed->m_pMyVehicle == m_pVehicle;
    }
    virtual float GetLocalSoundLevel() const { return 55.0f; }  // vtable 13
    virtual CEntity *GetSourceEntity() const  // vtable 11
{
        if (!m_pInflictor)
            return NULL;
        if (m_pInflictor->GetIsTypeVehicle() && ((CVehicle *)m_pInflictor)->pDriver)
            return ((CVehicle *)m_pInflictor)->pDriver;
        return m_pInflictor;
    }
    virtual bool IsCriminalEvent() const  // vtable 8
{
        if (m_pInflictor)
        {
            if (m_pInflictor->GetIsTypePed() && ((CPed *)m_pInflictor)->IsPlayer())
                return true;
            if (m_pInflictor->GetIsTypeVehicle() && ((CVehicle *)m_pInflictor)->pDriver == FindPlayerPed(-1))
                return true;
        }
        return false;
    }
    virtual void ReportCriminalEvent(CPed *pPed) const  // vtable 9
{
        if (IsCriminalEvent() && m_pInflictor)
        {
            bool bPoliceDontCare = CPedType::PoliceDontCareAboutCrimesAgainstPedType(pPed->GetPedType());
            if (pPed->GetPedType() == PEDTYPE_COP)
                FindPlayerWanted(-1)->RegisterCrime(CRIME_RECKLESS_DRIVING, m_pInflictor->GetPosition(), (u_native)pPed, bPoliceDontCare);
        }
    }
    CVehicle *GetVehicle() const { return m_pVehicle; }
    CEntity *GetInflictor() const { return m_pInflictor; }
    eWeaponType GetWeaponUsed() const;
};

class CEventVehicleDamageCollision : public CEventVehicleDamage
{
public:
    CEventVehicleDamageCollision(CVehicle *, CEntity *, const eWeaponType);
    virtual ~CEventVehicleDamageCollision();  // vtable 0
    virtual int GetEventType() const { return 73; }  // vtable 2
    virtual CEvent *CloneEditable() const { return new CEventVehicleDamageCollision(m_pVehicle, m_pInflictor, m_eWeaponUsed); }  // vtable 17
};

class CEventVehicleDamageWeapon : public CEventVehicleDamage
{
public:
    CEventVehicleDamageWeapon(CVehicle *, CEntity *, const eWeaponType);
    virtual ~CEventVehicleDamageWeapon();  // vtable 0
    virtual int GetEventType() const { return 41; }  // vtable 2
    virtual CEvent *CloneEditable() const { return new CEventVehicleDamageWeapon(m_pVehicle, m_pInflictor, m_eWeaponUsed); }  // vtable 17
};

class CEventSpecial : public CEventEditableResponse
{
public:
    CEventSpecial();
    virtual ~CEventSpecial();  // vtable 0
    virtual int GetEventType() const { return 42; }  // vtable 2
    virtual int GetEventPriority() const { return 52; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventSpecial(); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const { return true; }  // vtable 6
};

class CEventGotKnockedOverByCar : public CEventEditableResponse
{
    CVehicle *m_pVehicle;
public:
    CEventGotKnockedOverByCar(CVehicle *);
    virtual ~CEventGotKnockedOverByCar();  // vtable 0
    virtual int GetEventType() const { return 43; }  // vtable 2
    virtual int GetEventPriority() const { return 37; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventGotKnockedOverByCar(m_pVehicle); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
    {
        if (m_pVehicle && !pPed->IsPlayer())
            return pPed->IsAlive();
        return false;
    }
    virtual float GetLocalSoundLevel() const { return 55.0f; }  // vtable 13
    virtual CEntity *GetSourceEntity() const { return m_pVehicle ? m_pVehicle->pDriver : NULL; }  // vtable 11
    CVehicle *GetVehicle() const { return m_pVehicle; }
};

class CEventCarUpsideDown : public CEvent
{
    CVehicle *m_pVehicle;
public:
    CEventCarUpsideDown(CVehicle *);
    virtual ~CEventCarUpsideDown();  // vtable 0
    virtual int GetEventType() const { return 45; }  // vtable 2
    virtual int GetEventPriority() const { return 18; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventCarUpsideDown(m_pVehicle); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsPlayer())
            return false;
        if (!pPed->m_nPedFlags.bInVehicle || !pPed->m_nPedFlags.bGetOutUpsideDownCar)
            return false;
        if (pPed->GetCharCreatedBy() == 2 && (!pPed->m_pMyVehicle || pPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BOAT))
            return false;
        if (pPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_QUADBIKE || pPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
            return false;
        return pPed->IsAlive();
    }
    CVehicle *GetVehicle() const { return m_pVehicle; }
};

class CEventPotentialWalkIntoFire : public CEventEditableResponse
{
    CVector m_vFirePos;
    float m_fStrength;
    float m_fFireRadius;
    int m_iMoveState;
public:
    CEventPotentialWalkIntoFire(const CVector &, const float, const int);
    virtual ~CEventPotentialWalkIntoFire();  // vtable 0
    virtual int GetEventType() const { return 46; }  // vtable 2
    virtual int GetEventPriority() const { return 31; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventPotentialWalkIntoFire(m_vFirePos, m_fStrength, m_iMoveState); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsAlive() && m_iMoveState != PEDMOVE_STILL)
        {
            CTask *pTask = pPed->GetPedIntelligence()->GetTaskActiveSimplest();
            if (pTask && CTask::IsGoToTask(pTask))
            {
                CColSphere sphere;
                sphere.Set(m_fFireRadius, m_vFirePos, 0, 0, 255);
                CVector vIntersect1, vIntersect2;
                return sphere.IntersectEdge(pPed->GetPosition(), ((CTaskSimpleGoTo *)pTask)->GetTarget(), vIntersect1, vIntersect2);
            }
        }
        return false;
    }
    const CVector &GetFirePos() const;
    float GetStrength() const;
    float GetFireRadius() const;
    int GetMoveState() const { return m_iMoveState; }
};

class CEventFireNearby : public CEventEditableResponse
{
    CVector m_vFirePos;
public:
    CEventFireNearby(const CVector &);
    virtual ~CEventFireNearby();  // vtable 0
    virtual int GetEventType() const { return 59; }  // vtable 2
    virtual int GetEventPriority() const { return 17; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventFireNearby(m_vFirePos); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_EXTINGUISH_FIRES))
            return false;
        return pPed->IsAlive();
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
    const CVector &GetFirePos() const;
};

class CEventGunShotWhizzedBy : public CEventGunShot
{
public:
    static float ms_fThresholdDist;
    CEventGunShotWhizzedBy(CEntity *, const CVector &, const CVector &, const bool);
    virtual ~CEventGunShotWhizzedBy();  // vtable 0
    virtual int GetEventType() const { return 49; }  // vtable 2
    virtual int GetEventPriority() const { return 36; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventGunShotWhizzedBy(m_pFiringEntity, m_vShotOrigin, m_vShotTarget, m_bSilent); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsPlayer() || !pPed->IsAlive())
            return false;
        CVector vDir = m_vShotTarget - m_vShotOrigin;
        vDir.Normalise();
        float fDot = DotProduct(pPed->GetPosition() - m_vShotOrigin, vDir);
        if (fDot <= 0.0f)
            return false;
        vDir *= fDot;
        CVector vClosest = m_vShotOrigin + vDir;
        CVector vDiff = pPed->GetPosition() - vClosest;
        vDiff.z = 0.0f;
        return vDiff.MagnitudeSqr() < ms_fThresholdDist * ms_fThresholdDist;
    }
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
};

class CEventSoundLoud : public CEventEditableResponse
{
    CEntity *m_pEntityMakingSound;
    float m_Volume;
public:
    CEventSoundLoud(CEntity &, float);
    virtual ~CEventSoundLoud();  // vtable 0
    virtual int GetEventType() const { return 61; }  // vtable 2
    virtual int GetEventPriority() const { return 16; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventSoundLoud(*m_pEntityMakingSound, m_Volume); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsPlayer() || !pPed->IsAlive())
            return false;
        if (!GetSourceEntity())
            return false;
        return GetSoundLevel(NULL, pPed->GetPosition()) >= 70.0f;
    }
    virtual CEntity *GetSourceEntity() const { return m_pEntityMakingSound; }  // vtable 11
    virtual float GetLocalSoundLevel() const { return m_Volume; }  // vtable 13
    const float GetVolume() const;
};

class CEventSoundQuiet : public CEventEditableResponse
{
    CEntity *m_pEntityMakingSound;
    float m_Volume;
    int m_iTimeHeard;
    CVector m_vTargetPosAtHeardTime;
public:
    CEventSoundQuiet(CEntity *, float, const int, const CVector &);
    virtual ~CEventSoundQuiet();  // vtable 0
    virtual int GetEventType() const { return 62; }  // vtable 2
    virtual int GetEventPriority() const { return 8; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventSoundQuiet(m_pEntityMakingSound, m_Volume, m_iTimeHeard, m_vTargetPosAtHeardTime); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsPlayer() || !pPed->IsAlive() || !GetSourceEntity())
            return false;
        float fSoundLevel = GetSoundLevel(NULL, pPed->GetPosition());
        if (fSoundLevel < 30.0f)
            return false;
        CEvent *pEvent = pPed->GetPedIntelligence()->GetCurrentEvent();
        if (pEvent && pEvent->GetEventType() == CEventTypes::EVENT_SOUND_QUIET && pEvent->GetSourceEntity() == GetSourceEntity())
        {
            const CEventSoundQuiet *pOther = (const CEventSoundQuiet *)pEvent;
            if (m_iTimeHeard - pOther->m_iTimeHeard < 2000 || (m_vTargetPosAtHeardTime - pOther->m_vTargetPosAtHeardTime).MagnitudeSqr() < 1.0f)
                return fSoundLevel - pOther->GetSoundLevel(NULL, pPed->GetPosition()) >= 3.0f;
        }
        return true;
    }
    virtual CEntity *GetSourceEntity() const { return m_pEntityMakingSound; }  // vtable 11
    virtual float GetLocalSoundLevel() const { return m_Volume; }  // vtable 13
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
    float GetVolume() const;
    int GetTimeHeard() const;
    const CVector &GetTargetPosAtHeardTime() const;
};

class CEventSeenPanickedPed : public CEventEditableResponse
{
    CPed *m_pPanickedPed;
public:
    CEventSeenPanickedPed(CPed *);
    virtual ~CEventSeenPanickedPed();  // vtable 0
    virtual int GetEventType() const { return 65; }  // vtable 2
    virtual int GetEventPriority() const { return 13; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventSeenPanickedPed(m_pPanickedPed); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsPlayer())
            return false;
        if (!m_pPanickedPed || m_pPanickedPed == pPed)
            return false;
        CEvent *pEvent = m_pPanickedPed->GetPedIntelligence()->GetCurrentEvent();
        if (!pEvent)
            return false;
        if (!pEvent->GetSourceEntity())
            return false;
        return (pPed->GetPosition() - m_pPanickedPed->GetPosition()).MagnitudeSqr() < 100.0f;
    }
    virtual CEntity *GetSourceEntity() const { return m_pPanickedPed; }  // vtable 11
};

class CEventAreaCodes : public CEvent
{
protected:
    CPed *m_pTargetPed;
public:
    CEventAreaCodes(CPed *);
    virtual ~CEventAreaCodes();  // vtable 0
    virtual int GetEventType() const { return 67; }  // vtable 2
    virtual int GetEventPriority() const { return 55; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventAreaCodes(m_pTargetPed); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (!m_pTargetPed)
            return false;
        CPed *pTarget = NULL;
        CTaskComplexKillPedOnFoot *pKillTask = (CTaskComplexKillPedOnFoot *)pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT);
        if (pKillTask)
        {
            pTarget = pKillTask->GetTargetPed();
            if (pTarget != m_pTargetPed)
            {
                CTaskComplexArrestPed *pArrestTask = (CTaskComplexArrestPed *)pPed->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ARREST_PED);
                if (pArrestTask)
                    pTarget = pArrestTask->GetTargetPed();
            }
        }
        if (pTarget != m_pTargetPed)
            return false;
        if (pTarget->GetPedIntelligence()->FindTaskByType(CTaskTypes::TASK_COMPLEX_GOTO_DOOR_AND_OPEN))
            return true;
        if (pPed->m_pEntityStandingOn && m_pTargetPed->m_pEntityStandingOn && pPed->m_pEntityStandingOn->GetAreaCode() == m_pTargetPed->m_pEntityStandingOn->GetAreaCode())
            return false;
        if (!m_pTargetPed->IsAlive() || !pPed->IsAlive())
            return false;
        if (pPed->m_pEntityStandingOn && pPed->m_pEntityStandingOn->GetAreaCode() == AREA_CODE_ALL)
            return false;
        if (m_pTargetPed->m_pEntityStandingOn && m_pTargetPed->m_pEntityStandingOn->GetAreaCode() == AREA_CODE_ALL)
            return false;
        return true;
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const  // vtable 12
{
        if (CEventHandler::IsTemporaryEvent(otherEvent))
            return true;
        return CEvent::TakesPriorityOver(otherEvent);
    }
    CPed *GetTargetPed() const { return m_pTargetPed; }
};

class CEventLeaderEntryExit : public CEventAreaCodes
{
public:
    CEventLeaderEntryExit(CPed *);
    virtual ~CEventLeaderEntryExit();  // vtable 0
    virtual int GetEventType() const { return 77; }  // vtable 2
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventLeaderEntryExit(m_pTargetPed); }  // vtable 5
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const { return m_pTargetPed && pPedGroup->GetGroupMembership()->GetLeader() == m_pTargetPed; }  // vtable 7
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
    virtual bool CanBeInterruptedBySameEvent() const { return true; }  // vtable 16
};

class CEventPlayerCommandToGroup : public CEventEditableResponse
{
protected:
    int m_iType;
    CPed *m_pPed;
public:
    CEventPlayerCommandToGroup(const int, CPed *);
    virtual ~CEventPlayerCommandToGroup();  // vtable 0
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual bool AffectsPed(CPed *pPed) const { return false; }  // vtable 6
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const  // vtable 7
{
        CPed *pLeader = pPedGroup->GetGroupMembership()->GetLeader();
        if (!pLeader || !pLeader->IsPlayer())
            return false;
        for (int i = 0; i < 7; i++)
        {
            CPed *pMember = pPedGroup->GetGroupMembership()->GetMember(i);
            if (pMember && pMember->GetAreaCode() != pLeader->GetAreaCode())
                return false;
        }
        return true;
    }
    virtual CEntity *GetSourceEntity() const { return m_pPed; }  // vtable 11
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return true; }  // vtable 12
    int GetCommandType() const { return m_iType; }
    CPed *GetSourcePed() const { return m_pPed; }
};

class CEventPlayerCommandToGroupAttack : public CEventPlayerCommandToGroup
{
public:
    CEventPlayerCommandToGroupAttack(CPed *);
    virtual ~CEventPlayerCommandToGroupAttack();  // vtable 0
    virtual int GetEventType() const { return 71; }  // vtable 2
    virtual int GetEventPriority() const { return 44; }  // vtable 3
    virtual CEvent *CloneEditable() const { return new CEventPlayerCommandToGroupAttack(m_pPed); }  // vtable 17
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const  // vtable 7
{
        if (CEventPlayerCommandToGroup::AffectsPedGroup(pPedGroup))
        {
            for (int i = 0; i < 7; i++)
            {
                CPed *pMember = pPedGroup->GetGroupMembership()->GetMember(i);
                if (pMember && !pMember->m_nPedFlags.bDoesntListenToPlayerGroupCommands)
                    return true;
            }
        }
        return false;
    }
};

class CEventPlayerCommandToGroupGather : public CEventPlayerCommandToGroup
{
public:
    CEventPlayerCommandToGroupGather(CPed *);
    virtual ~CEventPlayerCommandToGroupGather();  // vtable 0
    virtual int GetEventType() const { return 76; }  // vtable 2
    virtual int GetEventPriority() const { return 45; }  // vtable 3
    virtual CEvent *CloneEditable() const { return new CEventPlayerCommandToGroupGather(m_pPed); }  // vtable 17
};

class CEventEscalator : public CEvent
{
public:
    virtual int GetEventType() const { return 74; }  // vtable 2
    virtual int GetEventPriority() const { return 56; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *Clone() const { return new CEventEscalator(); }  // vtable 5
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (pPed->IsAlive() && !pPed->IsPlayer() && pPed->m_pEntityStandingOn)
        {
            int16 modelIndex = pPed->m_pEntityStandingOn->m_nModelIndex;
            return modelIndex == MI_ESCALATORSTEP || modelIndex == MI_ESCALATORSTEP8;
        }
        return false;
    }
    virtual bool TakesPriorityOver(const CEvent &otherEvent) const { return otherEvent.GetEventType() != GetEventType(); }  // vtable 12
};

class CEventDanger : public CEventEditableResponse
{
    CEntity *m_pDangerousEntity;
    float m_dangerRadius;
public:
    CEventDanger(CEntity *, float);
    virtual ~CEventDanger();  // vtable 0
    virtual int GetEventType() const { return 75; }  // vtable 2
    virtual int GetEventPriority() const { return 20; }  // vtable 3
    virtual int GetLifeTime() const { return 0; }  // vtable 4
    virtual CEvent *CloneEditable() const { return new CEventDanger(m_pDangerousEntity, m_dangerRadius); }  // vtable 17
    virtual bool AffectsPed(CPed *pPed) const  // vtable 6
{
        if (m_pDangerousEntity && m_pDangerousEntity != pPed->m_pMyVehicle)
        {
            CVector vDiff = pPed->GetPosition() - m_pDangerousEntity->GetPosition();
            vDiff.z = 0.0f;
            if (vDiff.MagnitudeSqr() <= m_dangerRadius * m_dangerRadius)
                return pPed->IsAlive();
        }
        return false;
    }
    virtual bool AffectsPedGroup(CPedGroup *pPedGroup) const  // vtable 7
{
        if (GetSourceEntity() && GetSourceEntity()->GetIsTypePed())
        {
            CPed *pLeader = pPedGroup->GetGroupMembership()->GetLeader();
            if (!pLeader)
                return false;
            CVector vDiff = pLeader->GetPosition() - m_pDangerousEntity->GetPosition();
            vDiff.z = 0.0f;
            return vDiff.MagnitudeSqr() <= m_dangerRadius * m_dangerRadius;
        }
        return false;
    }
    virtual CEntity *GetSourceEntity() const  // vtable 11
    {
        if (m_pDangerousEntity)
        {
            if (m_pDangerousEntity->GetIsTypeVehicle())
            {
                CPed *pDriver = ((CVehicle *)m_pDangerousEntity)->pDriver;
                return pDriver ? (CEntity *)pDriver : m_pDangerousEntity;
            }
            return m_pDangerousEntity;
        }
        return NULL;
    }
    CEntity *GetDangerousEntity() const { return m_pDangerousEntity; }
};

enum eEventPriorityList
{
    E_PRIORITY_ATTRACTOR,
    E_PRIORITY_PED_TO_CHASE,
    E_PRIORITY_PED_TO_FLEE,
    E_PRIORITY_SEXY_VEHICLE,
    E_PRIORITY_SEXY_PED,
    E_PRIORITY_CHAT_PARTNER,
    E_PRIORITY_CREATE_PARTNER_TASK,
    E_PRIORITY_VEHICLE_TO_STEAL,
    E_PRIORITY_SOUND_QUIET,
    E_PRIORITY_INTERIOR_USE_INFO,
    E_PRIORITY_SIGNAL_AT_PED,
    E_PRIORITY_PASS_OBJECT,
    E_PRIORITY_LEAN_ON_VEHICLE,
    E_PRIORITY_SEEN_PANICKED_PED,
    E_PRIORITY_VEHICLE_HIT_AND_RUN,
    E_PRIORITY_DEAD_PED,
    E_PRIORITY_SOUND_LOUD,
    E_PRIORITY_FIRE_NEARBY,
    E_PRIORITY_CAR_UPSIDE_DOWN,
    E_PRIORITY_VEHICLE_THREAT,
    E_PRIORITY_DANGER,
    E_PRIORITY_SEEN_COP,
    E_PRIORITY_PED_LIKE,
    E_PRIORITY_PED_RESPECT,
    E_PRIORITY_PED_DISLIKE,
    E_PRIORITY_PED_HATE_BADLY_LIT,
    E_PRIORITY_PED_HATE,
    E_PRIORITY_POTENTIAL_WALK_INTO_OBJECT,
    E_PRIORITY_POTENTIAL_WALK_INTO_PED,
    E_PRIORITY_POTENTIAL_WALK_INTO_VEHICLE,
    E_PRIORITY_POTENTIAL_WALK_INTO_BUILDING,
    E_PRIORITY_POTENTAIL_WALK_INTO_FIRE,
    E_PRIORITY_INTERIOR_LEAVE,
    E_PRIORITY_LOW_ANGER_AT_PLAYER,
    E_PRIORITY_HIGH_ANGER_AT_PLAYER,
    E_PRIORITY_SHOT_FIRED,
    E_PRIORITY_SHOT_FIRED_WHIZZED_BY,
    E_PRIORITY_GOT_KNOCKED_OVER_BY_CAR,
    E_PRIORITY_COP_CAR_BEING_STOLEN,
    E_PRIORITY_PED_ENTERED_MY_VEHICLE,
    E_PRIORITY_DRAGGED_OUT_CAR,
    E_PRIORITY_GROUP_EVENT,
    E_PRIORITY_NEW_GROUP_MEMBER,
    E_PRIORITY_DONT_JOIN_GROUP,
    E_PRIORITY_LEADER_ISSUED_GROUP_COMMAND_ATTACK,
    E_PRIORITY_LEADER_ISSUED_GROUP_COMMAND_GATHER,
    E_PRIORITY_LEADER_ENTERED_CAR_AS_DRIVER,
    E_PRIORITY_LEADER_EXITED_CAR_AS_DRIVER,
    E_PRIORITY_LEADER_QUIT_ENTERING_CAR_AS_DRIVER,
    E_PRIORITY_VEHICLE_DAMAGE,
    E_PRIORITY_GUN_AIMED_AT,
    E_PRIORITY_POTENTIAL_GET_RUN_OVER,
    E_PRIORITY_SPECIAL,
    E_PRIORITY_SCRIPT_COMMAND,
    E_PRIORITY_VEHICLE_ON_FIRE,
    E_PRIORITY_AREA_CODE,
    E_PRIORITY_ON_ESCALATOR,
    E_PRIORITY_BUILDING_COLLISION,
    E_PRIORITY_VEHICLE_COLLISION,
    E_PRIORITY_OBJECT_COLLISION,
    E_PRIORITY_PED_COLLISION_WITH_PED,
    E_PRIORITY_IN_AIR,
    E_PRIORITY_IN_WATER,
    E_PRIORITY_STUCK_IN_AIR,
    E_PRIORITY_HIT_BY_WATER_CANNON,
    E_PRIORITY_DAMAGE,
    E_PRIORITY_ON_FIRE,
    E_PRIORITY_PHYSICAL_DAMAGE,
    E_PRIORITY_HEALTH_LOW,
    E_PRIORITY_HEALTH_REALLY_LOW,
    E_PRIORITY_KNOCK_OFF_BIKE,
    E_PRIORITY_SCRIPT_COMMAND_SP,
    E_PRIORITY_VEHICLE_DIED,
    E_PRIORITY_DEATH,
    E_PRIORITY_REVIVED,
    E_PRIORITY_MAX,
};
