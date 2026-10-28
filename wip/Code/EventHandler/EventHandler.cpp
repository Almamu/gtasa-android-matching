// Not matching yet (chunk #116). Left:
// - not drafted yet (the biggest handlers): ComputeVehicleCollisionResponse, ComputePedCollisionWithPedResponse,
//   ComputePedCollisionWithPlayerResponse, ComputePlayerCollisionWithPedResponse, ComputeBuildingCollisionResponse,
//   ComputeDraggedOutCarResponse, ComputeKnockOffBikeResponse, ComputeDamageResponse,
//   ComputePersonalityResponseToDamage, ComputeVehiclePotentialCollisionResponse, ComputeShotFiredResponse,
//   ComputePedThreatResponse, ComputeGunAimedAtResponse, ComputeVehicleDamageResponse.
// - waiting on those: ComputeEventResponseTask(CEvent *, CTask *) (the dispatcher tail-calls them; the original
//   drops the arguments they don't use, §4.4), ComputeVehicleDiedResponse and ComputeVehicleOnFireResponse (they
//   tail-call ComputeKnockOffBikeResponse; only the registers differ).
// - not emitted: the weak Clone, GetTaskType, Serialize and deleting destructors of
//   CTaskComplexCarDriveMissionFleeScene, CTaskComplexCarDriveMissionKillPed and
//   CTaskComplexUseClosestFreeScriptedAttractorRun/Sprint (the original's headers have those virtuals inline).
// - same code, other layout or registers: HandleEvents (the both-null response block comes after the bReady=false
//   path in the original), ComputeSpecialResponse (the original doesn't tail-merge the stores of the cases that call
//   FindPlayerPed), ComputePotentialPedCollideResponse (case block order; no case order matches),
//   ComputeObjectCollisionResponse (vTarget's add comes before the new), ComputePedSoundQuietResponse,
//   ComputeVehiclePotentialPassiveCollisionResponse (the original reads bInVehicle as a word and tests the vehicle
//   before pTaskActiveSimplest).
// - guesses, marked where they are: ComputeChatPartnerResponse's numLoops range, ComputeDeadPedResponse's range.
#include "EventHandler.h"
#include "../Core/Timer.h"
#include "../Event/Events.h"
#include "../Event/EventTypes.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Task/Task.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskSecondary.h"
#include "../Core/General.h"
#include "../Peds/PedAttractor.h"
#include "../Vehicles/Vehicle.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskCollisionResponse.h"
#include "../Task/TaskFlee.h"
#include "../Task/TaskGangs.h"
#include "../Task/TaskGoTo.h"
#include "../Task/TaskInterior.h"
#include "../Task/TaskPartner.h"
#include "../Task/TaskPolice.h"
#include "../Task/TaskThreatResponse.h"
#include "../Task/TaskTypes.h"
#include "../Core/Wanted.h"
#include "../Task/TaskEmergencyServices.h"
#include "../Control/script.h"
#include "../Vehicles/handlingMgr.h"
#include "../Core/Camera.h"
#include "../Weapons/Weapon.h"
#include "../Task/TaskJumpFall.h"
#include "../Peds/PedGeometryAnalyser.h"
#include "../Peds/PedTaskRecord.h"
#include "../Core/World.h"
#include "../Core/player.h"
#include "../Core/Stats.h"
#include "../Control/darkel.h"
#include "../Peds/PedGroup.h"
#include "../Ragdoll/IKChain.h"
#include "../Task/TaskAttack.h"
#include "../Task/TaskSeekEntity.h"

CEventHandlerHistory::~CEventHandlerHistory()
{
    Flush();
}

void CEventHandlerHistory::Flush()
{
    ClearAllEvents();

    if (m_pStoredEventActive)
    {
        delete m_pStoredEventActive;
        m_pStoredEventActive = NULL;
    }
}

bool CEventHandlerHistory::IsRespondingToEvent(const int iEventType) const
{
    bool b = false;
    if (iEventType == -1)
    {
        b = (m_pCurrentEventActive || m_pStoredEventActive);
    }
    else
    {
        if (m_pCurrentEventActive && m_pCurrentEventActive->GetEventType() == iEventType)
        {
            b = true;
        }
        if (m_pStoredEventActive && m_pStoredEventActive->GetEventType() == iEventType)
        {
            b = true;
        }
    }
    return b;
}

void CEventHandlerHistory::StoreActiveEvent()
{
    if (m_pStoredEventActive)
    {
        delete m_pStoredEventActive;
    }
    m_pStoredEventActive = m_pCurrentEventActive;
    m_storeTimer.Set(CTimer::GetTimeInMilliseconds(), 2000);
}

void CEventHandlerHistory::TickStoredEvent(CPed *pPed)
{
    if (m_pStoredEventActive)
    {
        if (m_pCurrentEventPassive == NULL)
        {
            m_pCurrentEventActive = m_pStoredEventActive;
            m_pStoredEventActive = NULL;
        }
    }
}

void CEventHandlerHistory::RecordCurrentEvent(CPed *pPed, const CEvent &rCurrentEvent)
{
    if (rCurrentEvent.GetEventType() == CEventTypes::EVENT_SCRIPT_COMMAND)
    {
        return;
    }

    if (!CEventHandler::IsTemporaryEvent(rCurrentEvent))
    {
        if (m_pCurrentEventActive)
        {
            delete m_pCurrentEventActive;
        }
        m_pCurrentEventActive = rCurrentEvent.Clone();
        if (m_pStoredEventActive)
        {
            delete m_pStoredEventActive;
        }
        m_pStoredEventActive = NULL;
        if (m_pCurrentEventPassive)
        {
            delete m_pCurrentEventPassive;
        }
        m_pCurrentEventPassive = NULL;
    }
    else
    {
        if (m_pCurrentEventActive)
        {
            StoreActiveEvent();
            m_pCurrentEventActive = NULL;
        }
        if (m_pCurrentEventPassive)
        {
            delete m_pCurrentEventPassive;
        }
        m_pCurrentEventPassive = rCurrentEvent.Clone();
    }
}

void CEventHandlerHistory::ClearAllEvents()
{
    ClearTempEvent();
    ClearNonTempEvent();
}

void CEventHandlerHistory::ClearTempEvent()
{
    if (m_pCurrentEventPassive)
        delete m_pCurrentEventPassive;
    m_pCurrentEventPassive = NULL;
}

void CEventHandlerHistory::ClearNonTempEvent()
{
    if (m_pCurrentEventActive)
        delete m_pCurrentEventActive;
    m_pCurrentEventActive = NULL;
}

int CEventHandlerHistory::GetCurrentEventPriority() const
{
    if (m_pCurrentEventPassive)
    {
        return m_pCurrentEventPassive->GetEventPriority();
    }
    else if (m_pCurrentEventActive)
    {
        return m_pCurrentEventActive->GetEventPriority();
    }
    else
    {
        return -1;
    }
}

CEvent *CEventHandlerHistory::GetCurrentEvent() const
{
    if (m_pCurrentEventPassive)
    {
        return m_pCurrentEventPassive;
    }
    else
    {
        return m_pCurrentEventActive;
    }
}

CEvent *CEventHandlerHistory::GetStoredActiveEvent() const
{
    return m_pStoredEventActive;
}

bool CEventHandlerHistory::TakesPriorityOverCurrentEvent(const CEvent &newEvent)
{
    if (m_pCurrentEventActive)
    {
        return newEvent.TakesPriorityOver(*m_pCurrentEventActive);
    }
    else if (m_pCurrentEventPassive)
    {
        if (CEventHandler::IsTemporaryEvent(newEvent))
        {
            return newEvent.TakesPriorityOver(*m_pCurrentEventPassive);
        }
        else
        {
            if (newEvent.TakesPriorityOver(*m_pCurrentEventPassive))
            {
                if (m_pStoredEventActive)
                {
                    return newEvent.TakesPriorityOver(*m_pStoredEventActive);
                }
                return true;
            }
            return false;
        }
    }
    else
    {
        return true;
    }
}

CEventHandler::CEventHandler(CPed *pPed)
{
    m_pPed = pPed;
    ResetResponse();
}

CEventHandler::~CEventHandler()
{
}

int CEventHandler::GetCurrentEventType() const
{
    int iCurrentEvent = -1;
    const CEvent *pEvent = m_history.GetCurrentEvent();
    if (pEvent)
    {
        iCurrentEvent = pEvent->GetEventType();
    }
    return iCurrentEvent;
}

void CEventHandler::SetEventResponseTask(const CEvent &event) const
{
    CPedIntelligence *pPedIntelligence = m_pPed->GetPedIntelligence();
    if (m_pTaskPhysResponse)
    {
        pPedIntelligence->AddTaskPhysResponse(m_pTaskPhysResponse, true);
    }
    if (m_pTaskEventResponse)
    {
        if (IsTemporaryEvent(event))
        {
            pPedIntelligence->AddTaskEventResponseTemp(m_pTaskEventResponse, false);
        }
        else
        {
            pPedIntelligence->AddTaskEventResponseTemp(NULL, false);
            pPedIntelligence->AddTaskEventResponseNonTemp(m_pTaskEventResponse, false);
        }
    }
    if (m_pTaskSecondaryAim)
    {
        if (pPedIntelligence->GetTaskSecondaryAttack())
        {
            pPedIntelligence->GetTaskSecondaryAttack()->MakeAbortable(m_pPed, ABORT_PRIORITY_URGENT, NULL);
        }
        pPedIntelligence->AddTaskSecondaryAttack(m_pTaskSecondaryAim);
    }
    if (m_pTaskSecondarySay)
    {
        pPedIntelligence->AddTaskSecondarySay(m_pTaskSecondarySay);
    }
    if (m_pTaskSecondaryPartialAnim)
    {
        pPedIntelligence->AddTaskSecondaryPartialAnim(m_pTaskSecondaryPartialAnim);
    }
    if (event.HasEditableResponse())
    {
        const CEventEditableResponse &eventEditableResponse = (const CEventEditableResponse &)event;
        if (m_pPed->GetPedIntelligence()->GetTaskSecondaryFacialComplex())
        {
            const int iFacial = eventEditableResponse.GetFacialResponseTaskType();
            if (iFacial != -1)
            {
                ((CTaskComplexFacial *)m_pPed->GetPedIntelligence()->GetTaskSecondaryFacialComplex())
                    ->SetRequest(iFacial, 10000, -1, 0);
            }
        }
    }
}

void CEventHandler::HandleEvents()
{
    m_history.TickStoredEvent(m_pPed);

    CPedIntelligence *pPedIntelligence = m_pPed->GetPedIntelligence();
    CTask *pAbortedTaskEventResponse = m_history.GetAbortedTask();
    CTask *pTaskEventResponse = pPedIntelligence->GetTaskEventResponse();
    CTask *pTempTaskEventResponse = pPedIntelligence->GetTaskManager()->GetTask(TASK_PRIMARY_EVENT_RESPONSE_TEMP);
    CTask *pNonTempTaskEventResponse = pPedIntelligence->GetNonTempTaskEventResponse();
    CEvent *pHighestPriorityEvent = pPedIntelligence->GetHighestPriorityEvent();
    pPedIntelligence->TickEvents();

    if (pAbortedTaskEventResponse)
    {
        if (pTaskEventResponse == NULL)
        {
            m_history.RecordAbortedTask(NULL);
        }
        else if (pAbortedTaskEventResponse == pTaskEventResponse)
        {
            m_history.RecordAbortedTask(pAbortedTaskEventResponse);
        }
        else
        {
            m_history.RecordAbortedTask(NULL);
        }
    }

    if (pTempTaskEventResponse == NULL && pNonTempTaskEventResponse == NULL)
    {
        m_history.RecordAbortedTask(NULL);
    }
    if (pTempTaskEventResponse == NULL)
    {
        m_history.ClearTempEvent();
    }
    if (pNonTempTaskEventResponse == NULL)
    {
        m_history.ClearNonTempEvent();
    }

    if (pHighestPriorityEvent && pHighestPriorityEvent->GetEventType() == CEventTypes::EVENT_DAMAGE)
    {
        m_pPed->SetIsStatic(false);
    }

    if (pHighestPriorityEvent == NULL)
    {
        if (pTaskEventResponse == NULL)
        {
            m_history.RecordAbortedTask(NULL);
            m_history.ClearAllEvents();
        }
    }
    else if (m_history.GetCurrentEvent() && !m_history.GetCurrentEvent()->CanBeInterruptedBySameEvent() &&
             m_history.GetCurrentEvent()->GetEventType() == pHighestPriorityEvent->GetEventType())
    {
        pPedIntelligence->RemoveEvent(pHighestPriorityEvent);
        pPedIntelligence->RemoveInvalidEvents(false);
        pPedIntelligence->ReorganiseEvents();
        pHighestPriorityEvent = NULL;
        if (pTaskEventResponse == NULL)
        {
            m_history.RecordAbortedTask(NULL);
            m_history.ClearAllEvents();
        }
    }
    else
    {
        if (m_history.TakesPriorityOverCurrentEvent(*pHighestPriorityEvent))
        {
            bool bReadyForNewTask = false;
            CTask *pTaskActive = pPedIntelligence->GetTaskActive();
            if (pTaskActive == NULL ||
                pTaskActive->MakeAbortable(m_pPed, ABORT_PRIORITY_URGENT, pHighestPriorityEvent) == true)
            {
                pPedIntelligence->StopTimers(pHighestPriorityEvent);
                bReadyForNewTask = true;
            }

            if (pAbortedTaskEventResponse == NULL && pTaskEventResponse == NULL)
            {
                if (bReadyForNewTask)
                {
                    ComputeEventResponseTask(pHighestPriorityEvent, NULL);
                    if (m_pTaskEventResponse)
                    {
                        m_history.RecordCurrentEvent(m_pPed, *pHighestPriorityEvent);
                    }
                    SetEventResponseTask(*pHighestPriorityEvent);
                    pPedIntelligence->RemoveEvent(pHighestPriorityEvent);
                }
                else
                {
                    pHighestPriorityEvent->UnTick();
                }
            }
            else if (pAbortedTaskEventResponse && pTaskEventResponse == NULL)
            {
                ComputeEventResponseTask(pHighestPriorityEvent, pAbortedTaskEventResponse);
                m_history.RecordAbortedTask(NULL);
                if (m_pTaskEventResponse)
                {
                    m_history.RecordCurrentEvent(m_pPed, *pHighestPriorityEvent);
                }
                SetEventResponseTask(*pHighestPriorityEvent);
                pPedIntelligence->RemoveEvent(pHighestPriorityEvent);
            }
            else
            {
                if (bReadyForNewTask)
                {
                    ComputeEventResponseTask(pHighestPriorityEvent, pAbortedTaskEventResponse);
                    m_history.RecordAbortedTask(NULL);
                    if (m_pTaskEventResponse)
                    {
                        m_history.RecordCurrentEvent(m_pPed, *pHighestPriorityEvent);
                    }
                    SetEventResponseTask(*pHighestPriorityEvent);
                    pPedIntelligence->RemoveEvent(pHighestPriorityEvent);
                }
                else
                {
                    pHighestPriorityEvent->UnTick();
                    pTaskActive->MakeAbortable(m_pPed, ABORT_PRIORITY_LEISURE, pHighestPriorityEvent);
                    m_history.RecordAbortedTask(pTaskEventResponse);
                }
            }
        }
        pPedIntelligence->RemoveInvalidEvents(false);
        pPedIntelligence->ReorganiseEvents();
    }
}

CTask *CEventHandler::ComputeEventResponseTask(const CPed &ped, const CEvent &rEvent)
{
    CTask *p = NULL;
    CEventHandler h((CPed *)&ped);
    h.ComputeEventResponseTask((CEvent *)&rEvent, NULL);
    if (h.m_pTaskEventResponse)
    {
        p = h.m_pTaskEventResponse;
        h.m_pTaskEventResponse = NULL;
    }
    h.Flush();
    return p;
}

void CEventHandler::Flush()
{
    if (m_pTaskPhysResponse)
        delete m_pTaskPhysResponse;
    m_pTaskPhysResponse = NULL;
    if (m_pTaskEventResponse)
        delete m_pTaskEventResponse;
    m_pTaskEventResponse = NULL;
    if (m_pTaskSecondaryAim)
        delete m_pTaskSecondaryAim;
    m_pTaskSecondaryAim = NULL;
    if (m_pTaskSecondarySay)
        delete m_pTaskSecondarySay;
    m_pTaskSecondarySay = NULL;
    if (m_pTaskSecondaryPartialAnim)
        delete m_pTaskSecondaryPartialAnim;
    m_pTaskSecondaryPartialAnim = NULL;
    m_history.Flush();
}

void CEventHandler::FlushImmediately()
{
    m_history.Flush();
}

void CEventHandler::ComputeEventResponseTask(CEvent *pEvent, CTask *pAbortedTaskEventResponse)
{
    ResetResponse();

    CTask *pTaskActive = m_pPed->GetPedIntelligence()->GetTaskActive();
    CTask *pTaskActiveSimplest = pTaskActive ? m_pPed->GetPedIntelligence()->GetTaskActiveSimplest() : NULL;

    int iEventType = pEvent->GetEventType();

    switch (pEvent->GetEventType())
    {
    case CEventTypes::EVENT_VEHICLE_COLLISION:
        ComputeVehicleCollisionResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_PED_COLLISION_WITH_PED:
        ComputePedCollisionWithPedResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_PED_COLLISION_WITH_PLAYER:
        ComputePedCollisionWithPlayerResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_PLAYER_COLLISION_WITH_PED:
        ComputePlayerCollisionWithPedResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_OBJECT_COLLISION:
        ComputeObjectCollisionResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_BUILDING_COLLISION:
        ComputeBuildingCollisionResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_DRAGGED_OUT_CAR:
        ComputeDraggedOutCarResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_DAMAGE:
        ComputeDamageResponse(pEvent, pTaskActive, pTaskActiveSimplest, pAbortedTaskEventResponse);
        break;
    case CEventTypes::EVENT_DEATH:
        ComputeDeathResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_DEAD_PED:
        ComputeDeadPedResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_POTENTIAL_GET_RUN_OVER:
        ComputeVehiclePotentialCollisionResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_POTENTIAL_WALK_INTO_VEHICLE:
        ComputeVehiclePotentialPassiveCollisionResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_VEHICLE_HIT_AND_RUN:
        ComputeVehicleHitAndRunResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SHOT_FIRED:
        ComputeShotFiredResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_REVIVED:
        ComputeReviveResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_CHAT_PARTNER:
        ComputeChatPartnerResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SEXY_PED:
        ComputeSexyPedResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SEXY_VEHICLE:
        ComputeSexyVehicleResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_PED_TO_CHASE:
        ComputePedToChaseResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_PED_TO_FLEE:
        ComputePedToFleeResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_ATTRACTOR:
        ComputeAttractorResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SCRIPTED_ATTRACTOR:
        ComputeAttractorResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_VEHICLE_TO_STEAL:
        ComputeVehicleToStealResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_POTENTIAL_WALK_INTO_PED:
        ComputePotentialPedCollideResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_PED_ENTERED_MY_VEHICLE:
        ComputePedEnteredVehicleResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_COP_CAR_BEING_STOLEN:
        ComputeCopCarBeingStolenResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_KNOCK_OFF_BIKE:
        ComputeKnockOffBikeResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_GUN_AIMED_AT:
        ComputeGunAimedAtResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SCRIPT_COMMAND:
        ComputeScriptCommandResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_IN_AIR:
        if (!m_pPed->GetIsStanding())
            m_pTaskEventResponse = new CTaskComplexInAirAndLand(false, false);
        break;
    case CEventTypes::EVENT_STUCK_IN_AIR:
        m_pTaskEventResponse = new CTaskComplexStuckInAir();
        break;
    case CEventTypes::EVENT_VEHICLE_DIED:
        ComputeVehicleDiedResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_ACQUAINTANCE_PED_LIKE:
    case CEventTypes::EVENT_ACQUAINTANCE_PED_RESPECT:
        ComputePedFriendResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_ACQUAINTANCE_PED_HATE:
    case CEventTypes::EVENT_ACQUAINTANCE_PED_DISLIKE:
        ComputePedThreatResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_ACQUAINTANCE_PED_HATE_BADLY_LIT:
        ComputePedThreatBadlyLitResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SOUND_QUIET:
        ComputePedSoundQuietResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_HEALTH_LOW:
        ComputeLowHealthResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_HEALTH_REALLY_LOW:
        ComputeReallyLowHealthResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_LOW_ANGER_AT_PLAYER:
        ComputeLowAngerAtPlayerResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_HIGH_ANGER_AT_PLAYER:
        ComputeHighAngerAtPlayerResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_ON_FIRE:
        ComputeOnFireResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_POTENTIAL_WALK_INTO_BUILDING:
        ComputeBuildingCollisionPassiveResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_HIT_BY_WATER_CANNON:
        ComputeWaterCannonResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_IN_WATER:
        ComputeInWaterResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_INTERIOR_USE_INFO:
        ComputeInteriorUseInfoResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SIGNAL_AT_PED:
        ComputeSignalAtPedResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_PASS_OBJECT:
        ComputePassObjectResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_CREATE_PARTNER_TASK:
        ComputeCreatePartnerTaskResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_PLAYER_WANTED_LEVEL:
        ComputePlayerWantedLevelResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_VEHICLE_ON_FIRE:
        ComputeVehicleOnFireResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_VEHICLE_DAMAGE_WEAPON:
    case CEventTypes::EVENT_VEHICLE_DAMAGE_COLLISION:
        ComputeVehicleDamageResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SPECIAL:
        ComputeSpecialResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_GOT_KNOCKED_OVER_BY_CAR:
        ComputeGotKnockedOverByCarResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_POTENTIAL_WALK_INTO_OBJECT:
        ComputeObjectCollisionPassiveResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_CAR_UPSIDE_DOWN:
        ComputeCarUpsideDownResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_POTENTIAL_WALK_INTO_FIRE:
        ComputePotentialWalkIntoFireResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SHOT_FIRED_WHIZZED_BY:
        ComputeShotFiredWhizzedByResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SEEN_PANICKED_PED:
        ComputeSeenPanickedPedResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_AREA_CODES:
        ComputeAreaCodesResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_FIRE_NEARBY:
        ComputeFireNearbyResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_SEEN_COP:
        ComputeSeenCopResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_ON_ESCALATOR:
        ComputeOnEscalatorResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_DANGER:
        ComputeDangerResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    case CEventTypes::EVENT_DONT_JOIN_GROUP:
        ComputeDontJoinGroupResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        break;
    }
}

void CEventHandler::ComputeObjectCollisionResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    if (pTaskActiveSimplest)
    {
        if (CTask::IsGoToTask(pTaskActiveSimplest))
        {
            CEventObjectCollision *pEventObjectCollision = (CEventObjectCollision *)pEvent;
            const int iMoveState = pEventObjectCollision->GetMoveState();
            if (iMoveState != PEDMOVE_STILL)
            {
                CObject *pObject = pEventObjectCollision->GetObject();
                const bool bIsHeadOnCollision = pEventObjectCollision->IsHeadOnCollision(*m_pPed);
                if (pObject)
                {
                    CTaskSimpleGoTo *pTaskSimpleGoTo = (CTaskSimpleGoTo *)pTaskActiveSimplest;
                    const CVector &vTarget = pTaskSimpleGoTo->GetTarget();
                    m_pTaskEventResponse = new CTaskComplexWalkRoundObject(iMoveState, vTarget, pObject);
                }
            }
        }
    }
}

void CEventHandler::ComputeDeathResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventDeath *pEventDeath = (CEventDeath *)pEvent;
    const int iTimeOfDeath = pEventDeath->GetTimeOfDeath();
    const bool bHasDrowned = pEventDeath->HasDrowned();
    m_pTaskEventResponse = new CTaskSimpleDead(iTimeOfDeath, bHasDrowned);
}

void CEventHandler::ComputeChatPartnerResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventChatPartner *pEventChatPartner = (CEventChatPartner *)pEvent;
    if (pEventChatPartner)
    {
        CPed *pOtherPed = pEventChatPartner->GetOtherPed();
        const bool bIsLeader = pEventChatPartner->IsLeader();
        if (pOtherPed && m_pPed->GetPedIntelligence()->FindTaskByType(CTaskTypes::TASK_COMPLEX_PARTNER_CHAT) == NULL)
        {
            // the range is a guess: only the rand() call is left
            int numLoops = CGeneral::GetRandomNumberInRange(2, 5);
            m_pTaskEventResponse = new CTaskComplexPartnerChat("EventChatPartnerResponse", pOtherPed, bIsLeader, 0.5f,
                                                               4, true, false, CVector(0.0f, 0.0f, 0.0f));
        }
        else
        {
            m_pTaskEventResponse = NULL;
        }
    }
}

void CEventHandler::ComputeSexyPedResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventSexyPed *pEventSexyPed = (CEventSexyPed *)pEvent;
    CPed *pSexyPed = pEventSexyPed->GetSexyPed();
    if (pSexyPed)
    {
        const int iTaskType = pEventSexyPed->GetResponseTaskType();
        switch (iTaskType)
        {
        case CTaskTypes::TASK_NONE:
            m_pTaskEventResponse = NULL;
            break;
        case CTaskTypes::TASK_COMPLEX_GANG_HASSLE_PED:
            m_pTaskEventResponse = new CTaskGangHasslePed(pSexyPed, 0, 10000, 30000);
            break;
        }
    }
}

void CEventHandler::ComputePedToFleeResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventPedToFlee *pEventPedToFlee = (CEventPedToFlee *)pEvent;
    CPed *pPedToFlee = pEventPedToFlee->GetPedToFlee();
    if (pPedToFlee)
    {
        m_pPed->Say(69, 0, 1.0f, false, false, false);
        m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
            pPedToFlee, true, 100.0f, -1, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
            CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
    }
}

void CEventHandler::ComputeAttractorResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventAttractor *pEventAttractor = (CEventAttractor *)pEvent;
    // the DWARF declares pEntity before pEffect, but the effect is read first
    CEntity *pEntity;
    C2dEffect *pEffect;
    pEffect = pEventAttractor->GetEffect();
    pEntity = pEventAttractor->GetEntity();
    if (pEvent->GetEventType() == CEventTypes::EVENT_ATTRACTOR && pEntity == NULL)
    {
        return;
    }
    const int iTaskType = pEventAttractor->GetResponseTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_NONE:
        m_pTaskEventResponse = NULL;
        break;
    case CTaskTypes::TASK_COMPLEX_USE_EFFECT:
        if (GetPedAttractorManager()->HasEmptySlot(pEffect, pEntity) == true)
        {
            m_pTaskEventResponse = new CTaskComplexUseEffect(pEffect, pEntity);
        }
        else
        {
            m_pTaskEventResponse = NULL;
        }
        break;
    }
}

void CEventHandler::ComputePedThreatBadlyLitResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventAcquaintancePedHateBadlyLit *pPedAcquaintanceEvent = (CEventAcquaintancePedHateBadlyLit *)pEvent;
    CPed *pAcquaintancePed = pPedAcquaintanceEvent->GetAcquaintancePed();
    if (pAcquaintancePed)
    {
        const int iTaskType = pPedAcquaintanceEvent->GetResponseTaskType();
        switch (iTaskType)
        {
        case CTaskTypes::TASK_COMPLEX_INVESTIGATE_DISTURBANCE:
        {
            const CVector &vTargetPos = pPedAcquaintanceEvent->GetTargetPosAtSpotTime();
            m_pTaskEventResponse = new CTaskComplexInvestigateDisturbance(vTargetPos, pAcquaintancePed);
            break;
        }
        case CTaskTypes::TASK_NONE:
            m_pTaskEventResponse = NULL;
            break;
        }
    }
}

void CEventHandler::ComputePedSoundQuietResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventSoundQuiet *pEventSoundQuiet = (CEventSoundQuiet *)pEvent;
    if (pEventSoundQuiet->GetSourceEntity())
    {
        const int iTaskType = pEventSoundQuiet->GetResponseTaskType();
        switch (iTaskType)
        {
        case CTaskTypes::TASK_COMPLEX_INVESTIGATE_DISTURBANCE:
        {
            const CVector &vTargetPos = pEventSoundQuiet->GetTargetPosAtHeardTime();
            m_pTaskEventResponse =
                new CTaskComplexInvestigateDisturbance(vTargetPos, pEventSoundQuiet->GetSourceEntity());
            break;
        }
        case CTaskTypes::TASK_NONE:
            m_pTaskEventResponse = NULL;
            break;
        }
    }
}

void CEventHandler::ComputeVehicleDiedResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventVehicleDied *pEventVehicleDie = (CEventVehicleDied *)pEvent;
    CVehicle *pDeadVehicle = pEventVehicleDie->GetDeadVehicle();
    if (pDeadVehicle)
    {
        m_pPed->m_nPhysicalFlags.bRenderScorched = true;
        m_pPed->m_nHealth = 0.0f;
        if (m_pPed->m_nPedFlags.bInVehicle && m_pPed->m_pMyVehicle &&
            (m_pPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE ||
             m_pPed->m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_QUADBIKE))
        {
            ComputeKnockOffBikeResponse(pEvent, pTaskActive, pTaskActiveSimplest);
        }
        else
        {
            m_pTaskEventResponse = new CTaskComplexDie(WEAPONTYPE_EXPLOSION, ANIM_STD_PED, ANIM_STD_KO_FRONT, 4.0f,
                                                       0.0f, false, false, 0, false);
        }
    }
}

void CEventHandler::ComputeLowHealthResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventHealthLow *pEventHealthLow = (CEventHealthLow *)pEvent;
    const int iTaskType = pEventHealthLow->GetResponseTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_NONE:
        m_pTaskEventResponse = NULL;
        break;
    case CTaskTypes::TASK_COMPLEX_DIVE_FROM_ATTACHED_ENTITY_AND_GET_UP:
        m_pTaskEventResponse = new CTaskComplexDiveFromAttachedEntityAndGetUp(0);
        break;
    }
}

void CEventHandler::ComputeReallyLowHealthResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventHealthReallyLow *pEventHealthReallyLow = (CEventHealthReallyLow *)pEvent;
    const int iTaskType = pEventHealthReallyLow->GetResponseTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_NONE:
        m_pTaskEventResponse = NULL;
        break;
    case CTaskTypes::TASK_COMPLEX_DIVE_FROM_ATTACHED_ENTITY_AND_GET_UP:
        m_pTaskEventResponse = new CTaskComplexDiveFromAttachedEntityAndGetUp(0);
        break;
    }
}

void CEventHandler::ComputeOnFireResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    if (m_pPed->IsPlayer() == true)
    {
        if (m_pPed->GetPedIntelligence()->GetTaskSecondaryPartialAnim() == NULL)
        {
            m_pTaskSecondaryPartialAnim = new CTaskSimplePlayerOnFire();
        }
    }
    else
    {
        m_pTaskEventResponse = new CTaskComplexOnFire();
    }
}

void CEventHandler::ComputeInWaterResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    m_pTaskEventResponse = new CTaskComplexInWater();
}

void CEventHandler::ComputeInteriorUseInfoResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventInteriorUseInfo *pEventInteriorUseInfo = (CEventInteriorUseInfo *)pEvent;
    m_pTaskEventResponse =
        new CTaskInteriorUseInfo(pEventInteriorUseInfo->m_pInteriorInfo, pEventInteriorUseInfo->m_pInterior,
                                 pEventInteriorUseInfo->m_duration, pEventInteriorUseInfo->m_doInstantly);
}

void CEventHandler::ComputeSignalAtPedResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventSignalAtPed *pEventSignalAtPed = (CEventSignalAtPed *)pEvent;
    m_pTaskEventResponse = new CTaskComplexSignalAtPed(pEventSignalAtPed->m_pPed, pEventSignalAtPed->m_initialPause,
                                                       pEventSignalAtPed->m_playAnimAtEnd);
}

void CEventHandler::ComputePassObjectResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventPassObject *pEventPassObject = (CEventPassObject *)pEvent;
    m_pTaskEventResponse = new CTaskComplexPassObject(pEventPassObject->m_pPed, pEventPassObject->m_isPasser);
}

void CEventHandler::ComputePlayerWantedLevelResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    m_pTaskEventResponse = new CTaskComplexPolicePursuit();
}

void CEventHandler::ComputeCopCarBeingStolenResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventCopCarBeingStolen *pEventSteal = (CEventCopCarBeingStolen *)pEvent;
    CPed *pCriminal = pEventSteal->GetCriminal();
    CVehicle *pVehicle = pEventSteal->GetTargetVehicle();
    if (pCriminal && pVehicle && m_pPed->m_pMyVehicle == pVehicle && m_pPed->m_nPedFlags.bInVehicle)
    {
        m_pTaskEventResponse = new CTaskComplexLeaveCar(pVehicle, 0, 0, true, false);
        if (pCriminal->IsPlayer() == true)
        {
            CPed *pPlayerPed = pCriminal;
            pPlayerPed->GetPlayerWanted()->SetWantedLevelNoDrop(1);
        }
    }
}

void CEventHandler::ComputeCarUpsideDownResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventCarUpsideDown *pEventCarUpsideDown = (CEventCarUpsideDown *)pEvent;
    if (m_pPed->m_nPedFlags.bInVehicle && m_pPed->m_pMyVehicle)
    {
        CVehicle *pVehicle = pEventCarUpsideDown->GetVehicle();
        if (m_pPed->m_pMyVehicle == pVehicle)
        {
            m_pTaskEventResponse = new CTaskComplexLeaveCar(m_pPed->m_pMyVehicle, 0,
                                                            CGeneral::GetRandomNumberInRange(100, 400), true, false);
        }
    }
}

void CEventHandler::ComputeAreaCodesResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventAreaCodes *pEventAreaCodes = (CEventAreaCodes *)pEvent;
    CPed *pTargetPed = pEventAreaCodes->GetTargetPed();
    if (pTargetPed)
    {
        m_pTaskEventResponse = new CTaskSimpleWaitUntilAreaCodesMatch(pTargetPed);
    }
}

void CEventHandler::ComputeFireNearbyResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventFireNearby *pEventFireNearby = (CEventFireNearby *)pEvent;
    const int iTaskType = pEventFireNearby->GetResponseTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_NONE:
        m_pTaskEventResponse = NULL;
        break;
    case CTaskTypes::TASK_COMPLEX_EXTINGUISH_FIRES:
        m_pTaskEventResponse = new CTaskComplexExtinguishFires();
        break;
    }
}

void CEventHandler::ComputeOnEscalatorResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    m_pTaskEventResponse = new CTaskSimpleOnEscalator();
}

void CEventHandler::ComputeDontJoinGroupResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    m_pTaskEventResponse = new CTaskComplexGangJoinRespond(false);
}

void CEventHandler::ComputeVehicleToStealResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    if (!m_pPed->m_nPedFlags.bInVehicle)
    {
        CEventVehicleToSteal *pEventVehicleToSteal = (CEventVehicleToSteal *)pEvent;
        CVehicle *pVehicleToSteal = pEventVehicleToSteal->GetVehicle();
        if (pVehicleToSteal)
        {
            m_pTaskEventResponse = new CTaskComplexStealCar(pVehicleToSteal);
        }
    }
}

void CEventHandler::ComputeObjectCollisionPassiveResponse(CEvent *pEvent, CTask *pTaskActive,
                                                          CTask *pTaskActiveSimplest)
{
    CEventPotentialWalkIntoObject *pEventWalkIntoObject = (CEventPotentialWalkIntoObject *)pEvent;
    CObject *pObject = pEventWalkIntoObject->GetObject();
    const int iMoveState = pEventWalkIntoObject->GetMoveState();
    if (pObject)
    {
        if (!m_pPed->m_nPedFlags.bInVehicle)
        {
            if (pTaskActiveSimplest && iMoveState != PEDMOVE_STILL)
            {
                if (CTask::IsGoToTask(pTaskActiveSimplest))
                {
                    CTaskSimpleGoTo *pTaskSimpleGoTo = (CTaskSimpleGoTo *)pTaskActiveSimplest;
                    const CVector &vTargetPos = pTaskSimpleGoTo->GetTarget();
                    m_pTaskEventResponse = new CTaskComplexWalkRoundObject(iMoveState, vTargetPos, pObject);
                }
            }
        }
    }
}

void CEventHandler::ComputeVehicleHitAndRunResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
}

void CEventHandler::ComputeBuildingCollisionPassiveResponse(CEvent *pEvent, CTask *pTaskActive,
                                                            CTask *pTaskActiveSimplest)
{
}

void CEventHandler::ComputeSexyVehicleResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventSexyVehicle *pEventSexyVehicle = (CEventSexyVehicle *)pEvent;
    CVehicle *pSexyVehicle = pEventSexyVehicle->GetSexyVehicle();
    if (pSexyVehicle)
    {
        g_InterestingEvents.Add(CInterestingEvents::ESexyCar, pSexyVehicle);
        m_pTaskEventResponse = new CTaskSimpleStandStill(5000, false, false, 8.0f);
        g_ikChainMan.LookAt("CompSexyVhclResp", m_pPed, pSexyVehicle, 5000, -1, NULL, true, 0.25f, 500, 3, false);
    }
}

void CEventHandler::ComputePedToChaseResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventPedToChase *pEventPedToChase = (CEventPedToChase *)pEvent;
    CPed *pPedToChase = pEventPedToChase->GetPedToChase();
    if (pPedToChase)
    {
        m_pTaskEventResponse = new CTaskComplexSeekEntity<CEntitySeekPosCalculatorStandard>(
            pPedToChase, 30000, 1000, 1.0f, 2.0f, 2.0f, true, true);
    }
}

void CEventHandler::ComputePedFriendResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    const CEventAcquaintancePed *pPedAcquaintanceEvent = (const CEventAcquaintancePed *)pEvent;
    CPed *pAcquaintancePed = pPedAcquaintanceEvent->GetAcquaintancePed();

    const int iTaskType = pPedAcquaintanceEvent->GetResponseTaskType();
    CTaskComplexProstituteSolicit *pExistingTask;
    switch (iTaskType)
    {
    case CTaskTypes::TASK_NONE:
        m_pTaskEventResponse = NULL;
        break;
    case CTaskTypes::TASK_COMPLEX_USE_CLOSEST_FREE_SCRIPTED_ATTRACTOR:
        m_pTaskEventResponse = new CTaskComplexUseClosestFreeScriptedAttractor(false);
        break;
    case CTaskTypes::TASK_COMPLEX_USE_CLOSEST_FREE_SCRIPTED_ATTRACTOR_RUN:
        m_pTaskEventResponse = new CTaskComplexUseClosestFreeScriptedAttractorRun();
        break;
    case CTaskTypes::TASK_COMPLEX_USE_CLOSEST_FREE_SCRIPTED_ATTRACTOR_SPRINT:
        m_pTaskEventResponse = new CTaskComplexUseClosestFreeScriptedAttractorSprint();
        break;
    case CTaskTypes::TASK_COMPLEX_PROSTITUTE_SOLICIT:
        pExistingTask = (CTaskComplexProstituteSolicit *)m_pPed->GetPedIntelligence()->FindTaskByType(
            CTaskTypes::TASK_COMPLEX_PROSTITUTE_SOLICIT);
        if (pExistingTask == NULL && !m_pPed->m_nPedFlags.bInVehicle)
        {
            CPed *pPunter = pPedAcquaintanceEvent->GetAcquaintancePed();
            m_pTaskEventResponse = new CTaskComplexProstituteSolicit(pPunter);
        }
        break;
    }
}

void CEventHandler::ComputeSeenCopResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventSeenCop *pEventSeenCop = (CEventSeenCop *)pEvent;
    CPed *pThreatPed = pEventSeenCop->GetAcquaintancePed();
    if (pThreatPed)
    {
        const int iTaskType = pEventSeenCop->GetResponseTaskType();
        switch (iTaskType)
        {
        case CTaskTypes::TASK_NONE:
            m_pTaskEventResponse = NULL;
            break;
        case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
            m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
                pThreatPed, false, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
                CTaskComplexSmartFleeEntity::ms_iFleeTime, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
            break;
        case CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT:
            m_pTaskEventResponse = new CTaskComplexKillPedOnFoot(pThreatPed, -1, 0, 0, 0, true);
            break;
        }
    }
}

void CEventHandler::RegisterKill(const CPed *pPed, const CEntity *pInflictor, const eWeaponType eWeaponUsed,
                                 const bool bHeadShot)
{
    if (pPed)
    {
        if (pInflictor && pInflictor->GetIsTypePed() && ((CPed *)pInflictor)->IsPlayer() && pPed != pInflictor)
        {
            CWorld::Players[CWorld::PlayerInFocus].HavocCaused += 10;
            CWorld::Players[CWorld::PlayerInFocus].CurrentChaseValue += 5.0f;
            CDarkel::RegisterKillByPlayer(pPed, eWeaponUsed, bHeadShot, ((CPed *)pInflictor)->GetPedType());
            CPedGroups::RegisterKillByPlayer();
        }
        else if (pInflictor && pInflictor->GetIsTypeVehicle() && pInflictor == FindPlayerVehicle(-1, false))
        {
            CStats::IncrementStat(121, 1.0f);
        }
        else
        {
            CDarkel::RegisterKillNotByPlayer(pPed, eWeaponUsed);
        }
    }
}

void CEventHandler::ComputePotentialWalkIntoFireResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventPotentialWalkIntoFire *pEventFire = (CEventPotentialWalkIntoFire *)pEvent;
    const CVector &vFirePos = pEventFire->GetFirePos();
    const float fFireRadius = pEventFire->GetFireRadius();

    if (pTaskActiveSimplest && CTask::IsGoToTask(pTaskActiveSimplest))
    {
        CTaskSimpleGoToPoint *pTaskGoTo = (CTaskSimpleGoToPoint *)pTaskActiveSimplest;

        const CVector &vTarget = pTaskGoTo->GetTarget();
        const int iMoveState = pEventFire->GetMoveState();

        const int iTaskType = pEventFire->GetResponseTaskType();
        switch (iTaskType)
        {
        case CTaskTypes::TASK_NONE:
            m_pTaskEventResponse = NULL;
            break;
        case CTaskTypes::TASK_COMPLEX_WALK_ROUND_FIRE:
            m_pTaskEventResponse = new CTaskComplexWalkRoundFire(iMoveState, vFirePos, fFireRadius, vTarget);
            break;
        case CTaskTypes::TASK_COMPLEX_FLEE_POINT:
            m_pTaskEventResponse = new CTaskComplexFleePoint(vFirePos, false, CTaskComplexFleePoint::ms_fSafeDistance,
                                                             CTaskComplexFleePoint::ms_iFleeTime);
            break;
        case CTaskTypes::TASK_COMPLEX_SMART_FLEE_POINT:
            m_pTaskEventResponse =
                new CTaskComplexSmartFleePoint(vFirePos, false, CTaskComplexSmartFleePoint::ms_fSafeDistance,
                                               CTaskComplexSmartFleePoint::ms_iFleeTime);
            break;
        }
    }
}

void CEventHandler::ComputeShotFiredWhizzedByResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventGunShotWhizzedBy *pEventShot = (CEventGunShotWhizzedBy *)pEvent;
    const int iTaskType = pEventShot->GetResponseTaskType();
    CEntity *pFiringEntity = pEventShot->GetSourceEntity();
    if (pFiringEntity)
    {
        switch (iTaskType)
        {
        case CTaskTypes::TASK_NONE:
            m_pTaskEventResponse = NULL;
            break;
        case CTaskTypes::TASK_SIMPLE_DUCK_WHILE_SHOTS_WHIZZING:
            if (pTaskActiveSimplest && pTaskActiveSimplest->GetTaskType() == CTaskTypes::TASK_SIMPLE_DUCK &&
                ((CTaskSimpleDuck *)pTaskActiveSimplest)->AcceptShotsWhizzing())
            {
                ((CTaskSimpleDuck *)pTaskActiveSimplest)->RestartTask(m_pPed);
                m_pTaskEventResponse = NULL;
            }
            else if (m_pPed->GetPedIntelligence()->GetTaskDuck(true) &&
                     m_pPed->GetPedIntelligence()->GetTaskDuck(true)->AcceptShotsWhizzing())
            {
                m_pPed->GetPedIntelligence()->GetTaskDuck(true)->RestartTask(m_pPed);
                m_pTaskEventResponse = NULL;
            }
            else
            {
                m_pTaskEventResponse = new CTaskSimpleDuck(DUCK_STANDALONE_WEAPON_CROUCH,
                                                           CGeneral::GetRandomNumberInRange(3000, 5000), 1000);
            }
            break;
        }
    }
}

void CEventHandler::ComputeDangerResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventDanger *pEventDanger = (CEventDanger *)pEvent;
    CEntity *pDangerousEntity = pEventDanger->GetDangerousEntity();
    if (pDangerousEntity)
    {
        const int iTaskType = pEventDanger->GetResponseTaskType();
        switch (iTaskType)
        {
        case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
            m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
                pDangerousEntity, true, 100000.0f, CTaskComplexSmartFleeEntity::ms_iFleeTime,
                CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
            break;
        case CTaskTypes::TASK_COMPLEX_CAR_DRIVE_MISSION_FLEE_SCENE:
            if (m_pPed->m_nPedFlags.bInVehicle)
            {
                if (m_pPed->m_pMyVehicle->IsDriver(m_pPed) == true)
                {
                    m_pTaskEventResponse = new CTaskComplexCarDriveMissionFleeScene(m_pPed->m_pMyVehicle);
                }
                else
                {
                    m_pTaskEventResponse = NULL;
                }
            }
            else
            {
                m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
                    pDangerousEntity, true, 100000.0f, CTaskComplexSmartFleeEntity::ms_iFleeTime,
                    CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                    CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
            }
            break;
        }
    }
}

void CEventHandler::ComputeScriptCommandResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventScriptCommand *pEventScriptCommand = (CEventScriptCommand *)pEvent;
    const int iPriority = pEventScriptCommand->GetTaskPriority();

    if (iPriority == TASK_PRIMARY_PRIMARY)
    {
        CTask *pTaskPrimary = m_pPed->GetPedIntelligence()->GetTaskPrimary();
        if (pTaskPrimary && !pTaskPrimary->MakeAbortable(m_pPed, ABORT_PRIORITY_URGENT, pEvent))
        {
            pTaskPrimary->MakeAbortable(m_pPed, ABORT_PRIORITY_LEISURE, pEvent);
            CEventScriptCommand *pClonedEvent =
                (CEventScriptCommand *)m_pPed->GetPedIntelligence()->AddEvent(*pEvent, false);
            CPedScriptedTaskRecordData *pTaskRecordData =
                CPedScriptedTaskRecord::GetRecordAssociatedWithEvent(pEventScriptCommand);
            if (pTaskRecordData)
            {
                pTaskRecordData->AssociateWithEvent(pClonedEvent);
            }
        }
        else
        {
            CTask *pScriptTask = pEventScriptCommand->CloneScriptTask();
            m_pPed->GetPedIntelligence()->ClearTaskEventResponse();
            m_pPed->GetPedIntelligence()->AddTaskPrimary(pScriptTask, true);
            CPedScriptedTaskRecordData *pTaskRecordData =
                CPedScriptedTaskRecord::GetRecordAssociatedWithEvent(pEventScriptCommand);
            if (pTaskRecordData)
            {
                pTaskRecordData->AssociateWithTask(pScriptTask);
            }
        }
    }
    else
    {
        CTask *pTaskDefault = m_pPed->GetPedIntelligence()->GetTaskDefault();
        if (pTaskDefault && !pTaskDefault->MakeAbortable(m_pPed, ABORT_PRIORITY_URGENT, pEvent))
        {
            pTaskDefault->MakeAbortable(m_pPed, ABORT_PRIORITY_LEISURE, pEvent);
            CEventScriptCommand *pClonedEvent =
                (CEventScriptCommand *)m_pPed->GetPedIntelligence()->AddEvent(*pEvent, false);
            CPedScriptedTaskRecordData *pTaskRecordData =
                CPedScriptedTaskRecord::GetRecordAssociatedWithEvent(pEventScriptCommand);
            if (pTaskRecordData)
            {
                pTaskRecordData->AssociateWithEvent(pClonedEvent);
            }
        }
        else
        {
            CTask *pScriptTask = pEventScriptCommand->CloneScriptTask();
            m_pPed->GetPedIntelligence()->ClearTaskEventResponse();
            m_pPed->GetPedIntelligence()->AddTaskDefault(pScriptTask, true);
            CPedScriptedTaskRecordData *pTaskRecordData =
                CPedScriptedTaskRecord::GetRecordAssociatedWithEvent(pEventScriptCommand);
            if (pTaskRecordData)
            {
                pTaskRecordData->AssociateWithTask(pScriptTask);
            }
        }
    }
}

void CEventHandler::ComputeLowAngerAtPlayerResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventLowAngerAtPlayer *pEventLowAngerAtPlayer = (CEventLowAngerAtPlayer *)pEvent;
    const int iTaskType = pEventLowAngerAtPlayer->GetResponseTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_NONE:
        m_pTaskEventResponse = NULL;
        break;
    case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
        m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
            FindPlayerPed(-1), false, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
            CTaskComplexSmartFleeEntity::ms_iFleeTime, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
            CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
        break;
    case CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT:
        m_pTaskEventResponse = new CTaskComplexKillPedOnFoot(FindPlayerPed(-1), -1, 0, 0, 0, true);
        break;
    case CTaskTypes::TASK_SIMPLE_DUCK_FOREVER:
        m_pTaskEventResponse = new CTaskSimpleDuck(DUCK_STANDALONE, 0xffff, -1);
        break;
    }
}

void CEventHandler::ComputeHighAngerAtPlayerResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventHighAngerAtPlayer *pEventHighAngerAtPlayer = (CEventHighAngerAtPlayer *)pEvent;
    const int iTaskType = pEventHighAngerAtPlayer->GetResponseTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_NONE:
        m_pTaskEventResponse = NULL;
        break;
    case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
        m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
            FindPlayerPed(-1), false, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
            CTaskComplexSmartFleeEntity::ms_iFleeTime, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
            CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
        break;
    case CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT:
        m_pTaskEventResponse = new CTaskComplexKillPedOnFoot(FindPlayerPed(-1), -1, 0, 0, 0, true);
        break;
    case CTaskTypes::TASK_SIMPLE_DUCK_FOREVER:
        m_pTaskEventResponse = new CTaskSimpleDuck(DUCK_STANDALONE, 0xffff, -1);
        break;
    }
}

void CEventHandler::ComputeWaterCannonResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventHitByWaterCannon *pEventWaterCannon = (CEventHitByWaterCannon *)pEvent;
    const CVector &vPos = pEventWaterCannon->GetPosition();
    const CVector &vVel = pEventWaterCannon->GetVelocity();

    m_pPed->Say(344, 0, 1.0f, false, false, false);

    const int iPedHitDir = CPedGeometryAnalyser::ComputePedHitSide(*m_pPed, vVel);
    m_pTaskEventResponse = new CTaskComplexFallAndGetUp(iPedHitDir, 0);

    m_pPed->ApplyMoveForce(CVector(0.0f, 0.0f, CTimer::GetTimeStep() * 2.0f));

    m_pPed->m_vecMoveSpeed.x = (m_pPed->m_vecMoveSpeed.x + vVel.x * 0.6f) * 0.5f;
    m_pPed->m_vecMoveSpeed.y = (m_pPed->m_vecMoveSpeed.y + vVel.y * 0.6f) * 0.5f;

    const float fTempMag2d = m_pPed->m_vecMoveSpeed.Magnitude2D();
    if (fTempMag2d > 0.2f)
    {
        m_pPed->m_vecMoveSpeed.x *= 0.2f / fTempMag2d;
        m_pPed->m_vecMoveSpeed.y *= 0.2f / fTempMag2d;
    }
}

void CEventHandler::ComputeCreatePartnerTaskResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventCreatePartnerTask *pPartnerEvent = (CEventCreatePartnerTask *)pEvent;
    if (pPartnerEvent->m_pPartner == NULL)
    {
        m_pTaskEventResponse = NULL;
    }
    else if (pPartnerEvent->m_type == 0)
    {
        m_pTaskEventResponse =
            new CTaskComplexPartnerDeal("CompPartnerTaskResp", pPartnerEvent->m_pPartner, pPartnerEvent->m_isLeader,
                                        pPartnerEvent->m_meetDist, CVector(0.0f, 0.0f, 0.0f));
    }
    else if (pPartnerEvent->m_type >= 1 && pPartnerEvent->m_type <= 6)
    {
        m_pTaskEventResponse = new CTaskComplexPartnerGreet("CompPartnerTaskResp", pPartnerEvent->m_pPartner,
                                                            pPartnerEvent->m_isLeader, pPartnerEvent->m_meetDist,
                                                            pPartnerEvent->m_type - 1, CVector(0.0f, 0.0f, 0.0f));
    }
}

void CEventHandler::ComputeSeenPanickedPedResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventSeenPanickedPed *pEventSeenPanickedPed = (CEventSeenPanickedPed *)pEvent;
    CEntity *pSourceEntity = pEventSeenPanickedPed->GetSourceEntity();
    if (pSourceEntity)
    {
        CPed *pPanickedPed = (CPed *)pSourceEntity;
        CEvent *pSourceEvent = pPanickedPed->GetPedIntelligence()->GetCurrentEvent();
        if (pSourceEvent)
        {
            pSourceEntity = pSourceEvent->GetSourceEntity();
            if (pSourceEntity)
            {
                const int iTaskType = pEventSeenPanickedPed->GetResponseTaskType();
                switch (iTaskType)
                {
                case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
                    m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
                        pSourceEntity, true, 45.0f, CTaskComplexSmartFleeEntity::ms_iFleeTime,
                        CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                        CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
                    break;
                case CTaskTypes::TASK_COMPLEX_FLEE_ENTITY:
                    m_pTaskEventResponse =
                        new CTaskComplexFleeEntity(pSourceEntity, true, 45.0f, CTaskComplexFleeEntity::ms_iFleeTime,
                                                   CTaskComplexFleeEntity::ms_iEntityPosCheckPeriod,
                                                   CTaskComplexFleeEntity::ms_fEntityPosChangeThreshold);
                    break;
                case CTaskTypes::TASK_SIMPLE_DUCK_FOREVER:
                    m_pTaskEventResponse = new CTaskSimpleDuck(DUCK_STANDALONE, 0xffff, -1);
                    break;
                }
            }
        }
    }
}

void CEventHandler::ComputeVehiclePotentialPassiveCollisionResponse(CEvent *pEvent, CTask *pTaskActive,
                                                                    CTask *pTaskActiveSimplest)
{
    CEventPotentialWalkIntoVehicle *pEventWalkIntoVehicle = (CEventPotentialWalkIntoVehicle *)pEvent;
    CVehicle *pVehicle = pEventWalkIntoVehicle->GetThreatVehicle();
    if (pVehicle)
    {
        if (pTaskActiveSimplest && !m_pPed->m_nPedFlags.bInVehicle)
        {
            if (CTask::IsGoToTask(pTaskActiveSimplest))
            {
                CTaskSimpleGoTo *pTaskSimpleGoTo = (CTaskSimpleGoTo *)pTaskActiveSimplest;
                const CVector &vTargetPos = pTaskSimpleGoTo->GetTarget();
                int iMoveState = pEventWalkIntoVehicle->GetMoveState();
                if (iMoveState != PEDMOVE_STILL)
                {
                    if (CPedGroups::GetPedsGroup(m_pPed))
                    {
                        iMoveState = PEDMOVE_RUN;
                    }
                    bool bGoForDoor = m_pPed->GetPedIntelligence()->IsPedGoingForCarDoor();
                    m_pTaskEventResponse =
                        new CTaskComplexWalkRoundCar(iMoveState, vTargetPos, pVehicle, bGoForDoor, 0);
                }
            }
        }
    }
}

void CEventHandler::ComputeReviveResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    m_pPed->m_nHealth = 100.0f;
    m_pPed->SetUsesCollision(true);
    m_pPed->m_nPedFlags.bKnockedUpIntoAir = false;
    m_pPed->m_nPedFlags.bKnockedOffBike = false;
    m_pPed->m_nPedFlags.bKilledByStealth = false;
    m_pPed->SetPedState(PED_IDLE);
    m_pPed->m_nPhysicalFlags.bRenderScorched = false;
    m_pPed->RestartNonPartialAnims();

    m_pTaskEventResponse = new CTaskComplexGetUpAndStandStill();

    m_pTaskSecondarySay = new CTaskSimpleSay(179, -1);

    if (m_pPed->GetPedIntelligence()->GetTaskPrimary() == NULL &&
        m_pPed->GetPedIntelligence()->GetTaskDefault() == NULL)
    {
        m_pPed->GetPedIntelligence()->AddTaskDefault(CTaskComplexWander::GetWanderTaskByPedType(*m_pPed), false);
    }
}

void CEventHandler::ComputePotentialPedCollideResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    const CEventPotentialWalkIntoPed *pEventWalkIntoPed = (const CEventPotentialWalkIntoPed *)pEvent;
    CPed *pOtherPed = pEventWalkIntoPed->GetOtherPed();
    if (pOtherPed)
    {
        int iMoveState = PEDMOVE_WALK;
        if (CTask::IsGoToTask(pTaskActiveSimplest))
        {
            iMoveState = pEventWalkIntoPed->GetMoveState();
        }

        const int iTaskType = pEventWalkIntoPed->GetResponseTaskType();
        switch (iTaskType)
        {
        case CTaskTypes::TASK_NONE:
            m_pTaskEventResponse = NULL;
            break;
        case CTaskTypes::TASK_COMPLEX_AVOID_OTHER_PED_WHILE_WANDERING:
        {
            CTaskComplexGangFollower *pTaskGangFollower =
                (CTaskComplexGangFollower *)m_pPed->GetPedIntelligence()->FindTaskActiveByType(
                    CTaskTypes::TASK_COMPLEX_GANG_FOLLOWER);
            bool bMovingTarget = (pTaskGangFollower != NULL);
            if (iMoveState >= PEDMOVE_JOG && pTaskGangFollower)
            {
                CPed *pGangLeader = pTaskGangFollower->GetLeader();
                if (pGangLeader)
                {
                    int iLeaderMoveState;
                    if (pGangLeader->GetPlayerData())
                    {
                        iLeaderMoveState = pGangLeader->GetMoveState();
                    }
                    else
                    {
                        iLeaderMoveState = pGangLeader->GetPedIntelligence()->GetMoveStateFromGoToTask();
                    }
                    TTaskComplexSeekEntityBase *pTaskSeekEntity =
                        (TTaskComplexSeekEntityBase *)m_pPed->GetPedIntelligence()->FindTaskActiveByType(
                            CTaskTypes::TASK_COMPLEX_SEEK_ENTITY);
                    if (iLeaderMoveState <= PEDMOVE_JOG && pTaskSeekEntity)
                    {
                        CVector vDiff = pGangLeader->GetPosition() - m_pPed->GetPosition();
                        vDiff.z = 0.0f;
                        float fDistSqr = vDiff.MagnitudeSqr();
                        float fSeekSlowDownDistSqr =
                            pTaskSeekEntity->GetSlowDownDistance() * pTaskSeekEntity->GetSlowDownDistance();
                        if (fDistSqr - fSeekSlowDownDistSqr < fSeekSlowDownDistSqr)
                        {
                            iMoveState = PEDMOVE_WALK;
                        }
                    }
                }
            }
            const CVector &vTarget = pEventWalkIntoPed->GetTarget();
            m_pTaskEventResponse = new CTaskComplexAvoidOtherPedWhileWandering(pOtherPed, vTarget, iMoveState);
            if (bMovingTarget)
            {
                ((CTaskComplexAvoidOtherPedWhileWandering *)m_pTaskEventResponse)->SetMovingTarget();
            }
            break;
        }
        case CTaskTypes::TASK_COMPLEX_PARTNER_SHOVE:
            m_pTaskEventResponse =
                new CTaskComplexPartnerShove("CompPotPedCollResp", pOtherPed, true, 0.5f, 1, CVector(0.0f, 0.0f, 0.0f));
            break;
        }
    }
}

void CEventHandler::ComputeDeadPedResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventDeadPed *pEventDeadPed = (CEventDeadPed *)pEvent;
    CPed *pDeadPed = pEventDeadPed->GetDeadPed();
    if (pDeadPed)
    {
        const bool bHasDeadPedDrowned = pEventDeadPed->HasDrowned();

        CVector vDiff;
        vDiff.FromSubtract(m_pPed->GetPosition(), pDeadPed->GetPosition());
        vDiff.z = 0.0f;
        // the range is a guess: only its square is left, one float above 0.75 * 0.75
        const float fRangeSqr = 0.5625001f;

        if (m_pPed->IsPlayer() == true)
        {
            if (vDiff.MagnitudeSqr() < fRangeSqr && m_pPed->GetPedIntelligence()->GetTaskFighting() == NULL &&
                !g_ikChainMan.IsLooking(m_pPed))
            {
                if (TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_SNIPER &&
                    TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_ROCKETLAUNCHER &&
                    TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_ROCKETLAUNCHER_HS &&
                    TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_M16_1STPERSON &&
                    TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_1STPERSON &&
                    TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_HELICANNON_1STPERSON &&
                    TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_CAMERA &&
                    !TheCamera.Cams[TheCamera.ActiveCam].GetWeaponFirstPersonOn())
                {
                    g_ikChainMan.LookAt("CompDeadPedResp", m_pPed, pDeadPed, 500, 5, NULL, true, 0.25f, 500, 3, false);
                }
            }
        }
        else
        {
            const int iTaskType = pEventDeadPed->GetResponseTaskType();
            switch (iTaskType)
            {
            case CTaskTypes::TASK_NONE:
                m_pTaskEventResponse = NULL;
                break;
            case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
                m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
                    pDeadPed, true, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
                    CTaskComplexSmartFleeEntity::ms_iFleeTime, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                    CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
                break;
            case CTaskTypes::TASK_COMPLEX_INVESTIGATE_DEAD_PED:
                m_pTaskEventResponse = new CTaskComplexInvestigateDeadPed(pDeadPed);
                break;
            case CTaskTypes::TASK_SIMPLE_DUCK_FOREVER:
                m_pTaskEventResponse = new CTaskSimpleDuck(DUCK_STANDALONE, 0xffff, -1);
                break;
            }
        }
    }
}

void CEventHandler::ComputeGotKnockedOverByCarResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventGotKnockedOverByCar *pEventKnockedOver = (CEventGotKnockedOverByCar *)pEvent;
    if (pEventKnockedOver->GetVehicle())
    {
        CVehicle *pVehicle = pEventKnockedOver->GetVehicle();
        CPed *pDriver = pVehicle->pDriver;
        const int iTaskType = pEventKnockedOver->GetResponseTaskType();
        switch (iTaskType)
        {
        case CTaskTypes::TASK_NONE:
            m_pTaskEventResponse = NULL;
            break;
        case CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT:
            if (pDriver)
            {
                if (IsKillTaskAppropriate(m_pPed, pDriver, *pEvent))
                {
                    m_pTaskEventResponse = new CTaskComplexKillPedOnFoot(pDriver, -1, 0, 0, 0, true);
                }
                else
                {
                    m_pTaskEventResponse =
                        new CTaskComplexSmartFleeEntity(pDriver, false, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
                                                        CTaskComplexSmartFleeEntity::ms_iFleeTime,
                                                        CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                                                        CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
                }
            }
            break;
        case CTaskTypes::TASK_COMPLEX_KILL_CRIMINAL:
            if (pDriver)
            {
                if (pDriver->IsPlayer())
                {
                    m_pTaskEventResponse = NULL;
                }
                else
                {
                    m_pTaskEventResponse = new CTaskComplexKillCriminal(pDriver, false);
                }
            }
            break;
        case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
            if (pDriver)
            {
                m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
                    pDriver, false, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
                    CTaskComplexSmartFleeEntity::ms_iFleeTime, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                    CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
            }
            else
            {
                m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
                    pVehicle, false, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
                    CTaskComplexSmartFleeEntity::ms_iFleeTime, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                    CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
            }
            break;
        }
    }
}

void CEventHandler::ComputePedEnteredVehicleResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventPedEnteredMyVehicle *pEventPedEnteredVehicle = (CEventPedEnteredMyVehicle *)pEvent;

    CVehicle *pVehicle = pEventPedEnteredVehicle->GetVehicle();
    if (pVehicle == NULL)
    {
        return;
    }

    CPed *pPedThatEnteredVehicle = pEventPedEnteredVehicle->GetPedThatEnteredVehicle();
    if (pPedThatEnteredVehicle == NULL)
    {
        return;
    }

    if (!m_pPed->m_nPedFlags.bInVehicle)
    {
        return;
    }

    m_pPed->m_pMyVehicle->IsDriver(m_pPed);

    // the vehicle anim group (15): no name in the DWARF
    if (pVehicle->pHandling->AnimGroup == 15)
    {
        m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
            pPedThatEnteredVehicle, false, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
            CTaskComplexSmartFleeEntity::ms_iFleeTime, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
            CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
        return;
    }

    g_InterestingEvents.Add(CInterestingEvents::ECarJacking, pVehicle);

    const int iTargetDoor = pEventPedEnteredVehicle->GetTargetDoor();
    const int iDelayTime = CGeneral::GetRandomNumberInRange(300, 600);

    const int iTaskType = pEventPedEnteredVehicle->GetResponseTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_NONE:
        m_pTaskEventResponse = NULL;
        break;
    case CTaskTypes::TASK_COMPLEX_LEAVE_CAR:
        m_pTaskEventResponse = new CTaskComplexLeaveCar(pVehicle, iTargetDoor, iDelayTime, false, true);
        break;
    case CTaskTypes::TASK_COMPLEX_LEAVE_CAR_AND_FLEE:
        m_pTaskEventResponse =
            new CTaskComplexLeaveCarAndFlee(pVehicle, pVehicle->GetPosition(), iTargetDoor, iDelayTime, false);
        break;
    case CTaskTypes::TASK_COMPLEX_LEAVE_CAR_AND_WANDER:
        m_pTaskEventResponse = new CTaskComplexLeaveCarAndWander(pVehicle, iTargetDoor, iDelayTime, false);
        break;
    case CTaskTypes::TASK_COMPLEX_SCREAM_IN_CAR_THEN_LEAVE:
        if (pPedThatEnteredVehicle->IsPlayer() == true && CTheScripts::IsPlayerOnAMission())
        {
            m_pTaskEventResponse =
                new CTaskComplexLeaveCarAndFlee(pVehicle, pVehicle->GetPosition(), iTargetDoor, iDelayTime, false);
        }
        else
        {
            m_pTaskEventResponse = new CTaskComplexScreamInCarThenLeave(pVehicle, iTargetDoor);
        }
        break;
    case CTaskTypes::TASK_COMPLEX_DESTROY_CAR:
        m_pTaskEventResponse = new CTaskComplexDestroyCar(pVehicle, 0, 0, 0);
        break;
    case CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT:
        if (IsKillTaskAppropriate(m_pPed, pPedThatEnteredVehicle, *pEvent))
        {
            m_pTaskEventResponse = new CTaskComplexKillPedOnFoot(pPedThatEnteredVehicle, -1, 0, 0, 0, true);
        }
        else
        {
            m_pTaskEventResponse =
                new CTaskComplexLeaveCarAndFlee(pVehicle, pVehicle->GetPosition(), iTargetDoor, iDelayTime, false);
        }
        break;
    case CTaskTypes::TASK_COMPLEX_KILL_CRIMINAL:
        if (pPedThatEnteredVehicle->IsPlayer())
        {
            m_pTaskEventResponse = NULL;
        }
        else
        {
            m_pTaskEventResponse = new CTaskComplexKillCriminal(pPedThatEnteredVehicle, false);
        }
        break;
    }
}

void CEventHandler::ComputeSpecialResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventSpecial *pEventSpecial = (CEventSpecial *)pEvent;
    const int iTaskType = pEventSpecial->GetResponseTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_NONE:
        m_pTaskEventResponse = NULL;
        break;
    case CTaskTypes::TASK_COMPLEX_KILL_PED_ON_FOOT:
        m_pTaskEventResponse = new CTaskComplexKillPedOnFoot(FindPlayerPed(-1), -1, 0, 0, 0, true);
        break;
    case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
        m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
            FindPlayerPed(-1), false, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
            CTaskComplexSmartFleeEntity::ms_iFleeTime, CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
            CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
        break;
    case CTaskTypes::TASK_COMPLEX_SMART_FLEE_POINT:
        m_pTaskEventResponse = new CTaskComplexSmartFleePoint(FindPlayerPed(-1)->GetPosition(), false, 1000.0f, 100000);
        break;
    case CTaskTypes::TASK_COMPLEX_LEAVE_CAR:
        if (m_pPed->m_pMyVehicle)
        {
            m_pTaskEventResponse = new CTaskComplexLeaveCar(m_pPed->m_pMyVehicle, 0, 0, true, false);
        }
        break;
    case CTaskTypes::TASK_COMPLEX_LEAVE_CAR_AND_FLEE:
        if (m_pPed->m_pMyVehicle)
        {
            m_pTaskEventResponse =
                new CTaskComplexLeaveCarAndFlee(m_pPed->m_pMyVehicle, FindPlayerPed(-1)->GetPosition(), 0, 0, false);
        }
        break;
    case CTaskTypes::TASK_COMPLEX_LEAVE_CAR_AND_WANDER:
        if (m_pPed->m_pMyVehicle)
        {
            m_pTaskEventResponse = new CTaskComplexLeaveCarAndWander(m_pPed->m_pMyVehicle, 0, 0, true);
        }
        break;
    case CTaskTypes::TASK_COMPLEX_ARREST_PED:
        m_pTaskEventResponse = new CTaskComplexArrestPed(FindPlayerPed(-1));
        break;
    case CTaskTypes::TASK_COMPLEX_USE_CLOSEST_FREE_SCRIPTED_ATTRACTOR:
        m_pTaskEventResponse = new CTaskComplexUseClosestFreeScriptedAttractor(false);
        break;
    case CTaskTypes::TASK_COMPLEX_USE_CLOSEST_FREE_SCRIPTED_ATTRACTOR_RUN:
        m_pTaskEventResponse = new CTaskComplexUseClosestFreeScriptedAttractorRun();
        break;
    case CTaskTypes::TASK_COMPLEX_USE_CLOSEST_FREE_SCRIPTED_ATTRACTOR_SPRINT:
        m_pTaskEventResponse = new CTaskComplexUseClosestFreeScriptedAttractorSprint();
        break;
    case CTaskTypes::TASK_COMPLEX_CAR_DRIVE_MISSION_FLEE_SCENE:
        m_pTaskEventResponse = new CTaskComplexCarDriveMissionFleeScene(NULL);
        break;
    case CTaskTypes::TASK_COMPLEX_KILL_CRIMINAL:
        m_pTaskEventResponse = NULL;
        break;
    }
}

void CEventHandler::ComputeVehicleOnFireResponse(CEvent *pEvent, CTask *pTaskActive, CTask *pTaskActiveSimplest)
{
    CEventVehicleOnFire *pEventVehicleOnFire = (CEventVehicleOnFire *)pEvent;
    CVehicle *pVehicleOnFire = pEventVehicleOnFire->GetVehicleOnFire();
    if (pVehicleOnFire)
    {
        if ((pVehicleOnFire->GetStatus() == STATUS_WRECKED || pVehicleOnFire->m_nHealth <= 0.0f) &&
            m_pPed->m_nPedFlags.bInVehicle && m_pPed->m_pMyVehicle == pVehicleOnFire)
        {
            if (pVehicleOnFire->GetBaseVehicleType() == VEHICLE_TYPE_BIKE ||
                pVehicleOnFire->GetVehicleType() == VEHICLE_TYPE_QUADBIKE)
            {
                ComputeKnockOffBikeResponse(pEvent, pTaskActive, pTaskActiveSimplest);
            }
            else
            {
                m_pTaskEventResponse = new CTaskComplexDie(WEAPONTYPE_UNARMED, ANIM_STD_PED, ANIM_STD_KO_FRONT, 4.0f,
                                                           0.0f, false, false, 0, false);
            }
        }
        else
        {
            const int iTaskType = pEventVehicleOnFire->GetResponseTaskType();
            switch (iTaskType)
            {
            case CTaskTypes::TASK_COMPLEX_LEAVE_CAR:
                m_pTaskEventResponse = new CTaskComplexLeaveAnyCar(0, false, true);
                break;
            case CTaskTypes::TASK_COMPLEX_LEAVE_CAR_AND_FLEE:
            {
                CTaskComplexSequence *pSequence = new CTaskComplexSequence();
                pSequence->AddTask(new CTaskComplexLeaveAnyCar(0, false, true));
                pSequence->AddTask(new CTaskComplexSmartFleeEntity(
                    pVehicleOnFire, false, 15.0f, CTaskComplexSmartFleeEntity::ms_iFleeTime,
                    CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                    CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold));
                m_pTaskEventResponse = pSequence;
                break;
            }
            case CTaskTypes::TASK_COMPLEX_LEAVE_CAR_AND_WANDER:
            {
                CTaskComplexSequence *pSequence = new CTaskComplexSequence();
                pSequence->AddTask(new CTaskComplexLeaveAnyCar(0, false, true));
                m_pTaskEventResponse = pSequence;
                break;
            }
            case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
                m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
                    pVehicleOnFire, false, 15.0f, CTaskComplexSmartFleeEntity::ms_iFleeTime,
                    CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                    CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
                break;
            case CTaskTypes::TASK_COMPLEX_FLEE_ENTITY:
                m_pTaskEventResponse =
                    new CTaskComplexFleeEntity(pVehicleOnFire, false, 15.0f, CTaskComplexFleeEntity::ms_iFleeTime,
                                               CTaskComplexFleeEntity::ms_iEntityPosCheckPeriod,
                                               CTaskComplexFleeEntity::ms_fEntityPosChangeThreshold);
                break;
            case CTaskTypes::TASK_COMPLEX_CAR_DRIVE_MISSION_FLEE_SCENE:
                if (m_pPed->m_pMyVehicle && m_pPed->m_pMyVehicle->IsDriver(m_pPed) == true)
                {
                    m_pTaskEventResponse = new CTaskComplexCarDriveMissionFleeScene(m_pPed->m_pMyVehicle);
                }
                else
                {
                    m_pTaskEventResponse = new CTaskComplexSmartFleeEntity(
                        m_pPed->m_pMyVehicle, false, CTaskComplexSmartFleeEntity::ms_fSafeDistance,
                        CTaskComplexSmartFleeEntity::ms_iFleeTime,
                        CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                        CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
                }
                break;
            }
        }
    }
}

bool CEventHandler::IsTemporaryEvent(const CEvent &event)
{
    const int iEventType = event.GetEventType();
    return iEventType == CEventTypes::EVENT_VEHICLE_COLLISION ||
           iEventType == CEventTypes::EVENT_PED_COLLISION_WITH_PED ||
           iEventType == CEventTypes::EVENT_PED_COLLISION_WITH_PLAYER ||
           iEventType == CEventTypes::EVENT_PLAYER_COLLISION_WITH_PED ||
           iEventType == CEventTypes::EVENT_OBJECT_COLLISION || iEventType == CEventTypes::EVENT_BUILDING_COLLISION ||
           iEventType == CEventTypes::EVENT_POTENTIAL_GET_RUN_OVER ||
           iEventType == CEventTypes::EVENT_POTENTIAL_WALK_INTO_PED || iEventType == CEventTypes::EVENT_IN_AIR ||
           iEventType == CEventTypes::EVENT_POTENTIAL_WALK_INTO_OBJECT ||
           iEventType == CEventTypes::EVENT_POTENTIAL_WALK_INTO_FIRE ||
           iEventType == CEventTypes::EVENT_POTENTIAL_WALK_INTO_VEHICLE ||
           iEventType == CEventTypes::EVENT_FIRE_NEARBY ||
           iEventType == CEventTypes::EVENT_POTENTIAL_WALK_INTO_BUILDING ||
           iEventType == CEventTypes::EVENT_AREA_CODES || iEventType == CEventTypes::EVENT_ON_ESCALATOR ||
           iEventType == CEventTypes::EVENT_STUCK_IN_AIR;
}

bool CEventHandler::IsKillTaskAppropriate(CPed *pPed, CPed *pOtherPed, const CEvent &event)
{
    if (pPed->GetCharCreatedBy() == MISSION_CHAR)
    {
        return true;
    }
    CWeapon *pWeapon = pOtherPed->GetWeapon();
    if (pPed->GetWeapon()->IsTypeMelee() == true && pWeapon->IsTypeMelee() != true)
    {
        return false;
    }
    return true;
}

void CEventHandler::RecordPassiveEvent(const CEvent &event)
{
}

void CEventHandler::RecordActiveEvent(const CEvent &event)
{
}
