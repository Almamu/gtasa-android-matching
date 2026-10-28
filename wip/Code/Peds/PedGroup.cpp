// Not matching yet (chunk #157). Left:
// - not drafted: CPedGroupDefaultTaskAllocatorChat::AllocateDefaultTasks (864 bytes); CGroupEventHandler's
//   ComputeResponse* handlers (LeaderEnteredCar, LeaderExitedCar, LeaderQuitEnteringCar, LeaderEnterExit, PedThreat,
//   PedFriend, SeenCop, Damage, SexyPed, GunAimedAt, ShotFired, DraggedOutCar, VehicleDamage, NewGangMember,
//   PlayerCommand, Gather, MemberResponses), its Stare/HassleThreat/DoDeal/Greet/HandSignal/HassleSexyPed/
//   WalkAlongside responses and IsKillTaskAppropriate; CPedGroupPlacer's four Place*Group functions. The handlers'
//   callers (ComputeEventResponseTasks x2) only match once those are defined: clang drops the unused arguments of a
//   function defined in the unit (ComputeFleePedResponse's pOriginatorPed).
// - drafted, not matching: the default allocators' leader test (FollowAnyMeans, FollowLimited: the original keeps
//   cbz; orrs; cmp #1; bne, ours folds it with orrsne); Random (induction variable increment order); SitInLeaderCar
//   (2 bytes long); CPedGroupMembership::AddFollower (40 bytes long), AppointNewLeader and RemoveNFollowers (2 bytes
//   short); CPedGroupIntelligence's constructor (register choice); ProcessIgnorePlayerGroup (register choice in the
//   inlined GetPedsGroup); CPedGroup's constructor (the m_lastPedRespondedTo store comes before m_iGroupCreatedBy's);
//   PlayerGaveCommand_Attack (the original tests AddEvent's result with cmp #1 and a branch, ours with cmp #0 and an
//   IT block); IsAnyoneUsingCar (the original loads the whole flags word for bInVehicle); CPedGroups::IsGroupLeader
//   and IsInPlayersGroup (the original evaluates IsMember without branches; neither has DWARF); the static
//   initialiser (where the statics are defined is unconfirmed: the original initialises the allocators before
//   ms_groups, yet puts ms_groups first in .bss). CPedGroup::Process, RemoveAllFollowers and CPedGroups::RemoveAllFollowersFromGroup
//   only differ in their tail calls, which the assembler resolves inside this draft's .text.
// - CPedGroups::Process's iDecisionMakerType sentinel (-2) is unconfirmed: the compiler threads it away.
#include "PedGroup.h"
#include "../Core/General.h"
#include "../Core/player.h"
#include "../Control/script.h"
#include "../Event/Events.h"
#include "../Event/EventTypes.h"
#include "../Core/ModelIndices.h"
#include "../Core/Pools.h"
#include "../FrontEnd/Radar.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/copped.h"
#include "../Weapons/Weapon.h"
#include "../Task/TaskAllocator/formation.h"
#include "../Task/TaskAllocator/taskallocator.h"
#include "../Task/TaskBasic.h"
#include "../Task/TaskCarAccessories.h"
#include "../Task/TaskCar.h"
#include "../Task/TaskCarUtils.h"
#include "../Task/TaskAttack.h"
#include "../Task/TaskFlee.h"
#include "../Task/TaskGangs.h"
#include "../Task/TaskGoTo.h"
#include "../Task/TaskSeekEntity.h"
#include "../Vehicles/Vehicle.h"

const float CPedGroupMembership::ms_fMaxSeparation = 60.0f;
const float CPedGroupMembership::ms_fPlayerGroupMaxSeparation = 120.0f;
const int CPedGroupPlacer::ms_minGangSize = 1;
const int CPedGroupPlacer::ms_maxGangSize = 5;

CPedGroupDefaultTaskAllocatorFollowAnyMeans CPedGroupDefaultTaskAllocators::ms_followAnyMeansAllocator;
CPedGroupDefaultTaskAllocatorFollowLimited CPedGroupDefaultTaskAllocators::ms_followLimitedAllocator;
CPedGroupDefaultTaskAllocatorStandStill CPedGroupDefaultTaskAllocators::ms_standStillAllocator;
CPedGroupDefaultTaskAllocatorChat CPedGroupDefaultTaskAllocators::ms_chatAllocator;
CPedGroupDefaultTaskAllocatorRandom CPedGroupDefaultTaskAllocators::ms_randomAllocator;
CPedGroupDefaultTaskAllocatorSitInLeaderCar CPedGroupDefaultTaskAllocators::ms_sitInLeaderCarAllocator;
CPedGroup CPedGroups::ms_groups[8];
bool CPedGroups::ms_activeGroups[8];
UInt16 CPedGroups::ScriptReferenceIndex[8];
bool CPedGroups::ms_bIsPlayerOnAMission;
int CPedGroups::ms_iNoOfPlayerKills;

CPedGroupMembership::CPedGroupMembership()
{
    for (int i = 0; i < 8; i++)
    {
        m_pMembers[i] = NULL;
    }
    m_fMaxSeparation = ms_fMaxSeparation;
}

CPedGroupMembership::CPedGroupMembership(const CPedGroupMembership &src)
{
    From(src);
}

CPedGroupMembership::~CPedGroupMembership()
{
    Flush();
}

void CPedGroupMembership::Flush()
{
    for (int i = 0; i < 8; i++)
    {
        if (m_pMembers[i])
        {
            RemoveMember(i);
        }
    }
}

void CPedGroupMembership::RemoveAllFollowers(bool bLeaveMissionPeds)
{
    for (int i = 0; i < 7; i++)
    {
        if (m_pMembers[i])
        {
            if (bLeaveMissionPeds == true && m_pMembers[i]->GetCharCreatedBy() == 2)
                continue;
            RemoveMember(i);
        }
    }
}

void CPedGroupMembership::RemoveNFollowers(Int32 N)
{
    for (int i = 0; i < 7; i++)
    {
        if (N > 0 && m_pMembers[i] && m_pMembers[i]->GetCharCreatedBy() != 2)
        {
            RemoveMember(i);
            N--;
        }
    }
}

void CPedGroupMembership::From(const CPedGroupMembership &src)
{
    for (int i = 0; i < 8; i++)
    {
        AddMember(src.m_pMembers[i], i);
    }
    m_pPedGroup = src.m_pPedGroup;
    m_fMaxSeparation = src.m_fMaxSeparation;
}

int32 CPedGroupMembership::GetObjectForPedToHold()
{
    int32 randomNumber = CGeneral::GetRandomNumberInRange(0, 100);

    if (randomNumber <= 32)
    {
        return MI_GANG_SMOKE;
    }
    else if (randomNumber <= 65)
    {
        return MI_GANG_DRINK;
    }

    return -1;
}

void CPedGroupMembership::SetLeader(CPed *pLeader)
{
    if (IsFollower(pLeader))
    {
        RemoveMember(pLeader);
    }

    if (m_pMembers[7])
    {
        RemoveMember(7);
    }

    AddMember(pLeader, 7);

    if (m_pPedGroup->GetGroupCreatedBy() == 0 && pLeader->GetWeapon()->GetWeaponType() == WEAPONTYPE_UNARMED)
    {
        int32 objectModel = GetObjectForPedToHold();
        if (objectModel != -1)
        {
            pLeader->GiveObjectToPedToHold(objectModel, true);
        }
    }
}

void CPedGroupMembership::AddFollower(CPed *pFollower)
{
    pFollower->m_nPedFlags.bHasGroupDriveTask = false;

    if (GetLeader() && GetLeader()->GetPlayerData())
    {
        pFollower->m_nPedFlags.bDrownsInWater = false;
    }

    if (IsMember(pFollower))
    {
        return;
    }

    for (int i = 0; i < 7; i++)
    {
        if (m_pMembers[i] == NULL)
        {
            AddMember(pFollower, i);

            if (m_pPedGroup->GetGroupCreatedBy() == 0 && pFollower->GetWeapon()->GetWeaponType() == WEAPONTYPE_UNARMED)
            {
                int32 objectModel = GetObjectForPedToHold();
                if (objectModel != -1)
                {
                    pFollower->GiveObjectToPedToHold(objectModel, true);
                }
            }
            return;
        }
    }
}

void CPedGroupMembership::RemoveMember(CPed *pMember)
{
    for (int i = 0; i < 8; i++)
    {
        if (m_pMembers[i] == pMember)
        {
            RemoveMember(i);
            return;
        }
    }
}

CPed *CPedGroupMembership::GetLeader() const
{
    return m_pMembers[7];
}

CPed *CPedGroupMembership::GetMember(const int i) const
{
    return m_pMembers[i];
}

bool CPedGroupMembership::IsLeader(const CPed *pLeader) const
{
    return pLeader && m_pMembers[7] == pLeader;
}

bool CPedGroupMembership::IsFollower(const CPed *pFollower) const
{
    if (pFollower == NULL)
        return false;

    for (int i = 0; i < 7; i++)
    {
        if (m_pMembers[i] == pFollower)
            return true;
    }
    return false;
}

bool CPedGroupMembership::IsMember(const CPed *pMember) const
{
    return IsFollower(pMember) || IsLeader(pMember);
}

int CPedGroupMembership::CountMembers() const
{
    int count = 0;
    for (int i = 0; i < 8; i++)
    {
        if (m_pMembers[i])
            count++;
    }
    return count;
}

int CPedGroupMembership::CountMembersExcludingLeader() const
{
    int count = 0;
    for (int i = 0; i < 7; i++)
    {
        if (m_pMembers[i])
            count++;
    }
    return count;
}

void CPedGroupMembership::Process()
{
    for (int i = 0; i < 8; i++)
    {
        if (m_pMembers[i] && !m_pMembers[i]->IsAlive())
        {
            if (i == 7 && m_pMembers[i]->IsPlayer())
            {
            }
            else
            {
                RemoveMember(i);
            }
        }
    }

    if (GetLeader() == NULL)
    {
        AppointNewLeader();
    }

    if (GetLeader())
    {
        for (int i = 0; i < 7; i++)
        {
            CPed *pMember = m_pMembers[i];
            if (pMember && !pMember->m_nPedFlags.bNeverLeavesGroup)
            {
                CVector vDiff = pMember->GetPosition() - GetLeader()->GetPosition();
                if (vDiff.MagnitudeSqr() > m_fMaxSeparation * m_fMaxSeparation &&
                    pMember->GetAreaCode() == GetLeader()->GetAreaCode())
                {
                    RemoveMember(i);
                }
            }
        }
    }
}

void CPedGroupMembership::AppointNewLeader()
{
    if (m_pMembers[7])
        return;

    for (int i = 0; i < 7; i++)
    {
        CPed *pPed = m_pMembers[i];
        if (pPed)
        {
            RemoveMember(i);
            AddMember(pPed, 7);
            return;
        }
    }
}

void CPedGroupMembership::RemoveMember(const int iSlot)
{
    CPed *pPed = m_pMembers[iSlot];
    if (pPed)
        pPed->CleanUpOldReference((CEntity **)&m_pMembers[iSlot]);

    if (!m_pMembers[iSlot]->IsPlayer())
    {
        if (m_pMembers[iSlot]->m_nPedFlags.bClearRadarBlipOnDeath)
        {
            CRadar::ClearBlipForEntity(BLIPTYPE_CHAR, CPools::GetPedPool().GetIndex(m_pMembers[iSlot]));
            m_pMembers[iSlot]->m_nPedFlags.bClearRadarBlipOnDeath = false;
        }
        m_pMembers[iSlot]->GetPedIntelligence()->RestorePedDecisionMakerType();

        if (GetLeader() && GetLeader()->GetPlayerData())
        {
            m_pMembers[iSlot]->m_nPedFlags.bDrownsInWater = true;
        }
    }
    m_pMembers[iSlot] = NULL;
}

void CPedGroupMembership::AddMember(CPed *pPed, const int iSlot)
{
    m_pMembers[iSlot] = pPed;
    pPed->RegisterReference((CEntity **)&m_pMembers[iSlot]);

    if (!m_pMembers[iSlot]->IsPlayer())
    {
        m_pMembers[iSlot]->GetPedIntelligence()->SetPedDecisionMakerType(0);
    }
}

void CPedGroupDefaultTaskAllocatorFollowAnyMeans::AllocateDefaultTasks(CPedGroup *pPedGroup, CPed *pPed) const
{
    for (int i = 0; i < 7; i++)
    {
        CPedTaskPair &pair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[i];
        if (pair.m_pPed && (pair.m_pPed == pPed || pPed == NULL))
        {
            pair.m_pTask = new CTaskComplexFollowLeaderAnyMeans(
                pPedGroup, pPedGroup->GetGroupMembership()->GetLeader(),
                CVector(CTaskComplexFollowLeaderInFormation::ms_offsets.GetOffSet(i).x,
                        CTaskComplexFollowLeaderInFormation::ms_offsets.GetOffSet(i).y, 0.0f));
        }
    }

    CPedTaskPair &pair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[7];
    if (pair.m_pPed)
    {
        if (pair.m_pPed == pPed || pPed == NULL)
            pair.m_pTask = new CTaskComplexWanderGang(PEDMOVE_WALK, CGeneral::GetRandomNumberInRange(0, 8), 5000, true,
                                                      CTaskComplexWander::ms_fTargetRadius);
    }
}

void CPedGroupDefaultTaskAllocatorFollowLimited::AllocateDefaultTasks(CPedGroup *pPedGroup, CPed *pPed) const
{
    for (int i = 0; i < 7; i++)
    {
        CPedTaskPair &pair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[i];
        if (pair.m_pPed && (pair.m_pPed == pPed || pPed == NULL))
        {
            pair.m_pTask = new CTaskComplexFollowLeaderInFormation(
                pPedGroup, pPedGroup->GetGroupMembership()->GetLeader(),
                CVector(CTaskComplexFollowLeaderInFormation::ms_offsets.GetOffSet(i).x,
                        CTaskComplexFollowLeaderInFormation::ms_offsets.GetOffSet(i).y, 0.0f),
                10.0f);
        }
    }

    CPedTaskPair &pair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[7];
    if (pair.m_pPed)
    {
        if (pair.m_pPed == pPed || pPed == NULL)
            pair.m_pTask = new CTaskComplexWanderGang(PEDMOVE_WALK, CGeneral::GetRandomNumberInRange(0, 8), 5000, true,
                                                      CTaskComplexWander::ms_fTargetRadius);
    }
}

void CPedGroupDefaultTaskAllocatorStandStill::AllocateDefaultTasks(CPedGroup *pPedGroup, CPed *pPed) const
{
    for (int i = 0; i < 7; i++)
    {
        CPedTaskPair &pair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[i];
        if (pair.m_pPed && (pair.m_pPed == pPed || pPed == NULL))
        {
            pair.m_pTask = new CTaskComplexBeStill;
        }
    }

    CPedTaskPair &pair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[7];
    if (pair.m_pPed && (pair.m_pPed == pPed || pPed == NULL))
    {
        pair.m_pTask = new CTaskComplexBeStill;
    }
}

void CPedGroupDefaultTaskAllocatorRandom::AllocateDefaultTasks(CPedGroup *pPedGroup, CPed *pPed) const
{
    for (int i = 0; i < 7; i++)
    {
        CPedTaskPair &pair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[i];
        if (pair.m_pPed && (pair.m_pPed == pPed || pPed == NULL))
        {
            CTaskComplexGangFollower *pTask = new CTaskComplexGangFollower(
                pPedGroup, pPedGroup->GetGroupMembership()->GetLeader(), i,
                CVector(CTaskComplexFollowLeaderInFormation::ms_offsets.GetOffSet(i).x,
                        CTaskComplexFollowLeaderInFormation::ms_offsets.GetOffSet(i).y, 0.0f),
                10.0f);
            pair.m_pTask = pTask;
            if (pPedGroup->m_followLeader)
            {
                pTask->SetFollowLeader(true);
            }
            else
            {
                pTask->SetFollowLeader(false);
            }
        }
    }

    CPedTaskPair &pair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[7];
    if (pair.m_pPed && (pair.m_pPed == pPed || pPed == NULL))
    {
        pair.m_pTask = new CTaskComplexGangLeader(pPedGroup);
    }
}

void CPedGroupDefaultTaskAllocatorSitInLeaderCar::AllocateDefaultTasks(CPedGroup *pPedGroup, CPed *pPed) const
{
    CPed *pLeader = pPedGroup->GetGroupMembership()->GetLeader();
    if (pLeader)
    {
        CVehicle *pVehicle = pLeader->m_pMyVehicle;
        if (pVehicle)
        {
            CTaskComplexSequence *pSequence = new CTaskComplexSequence;
            pSequence->AddTask(new CTaskComplexEnterCarAsDriver(pVehicle));
            pSequence->AddTask(new CTaskSimpleCarDrive(pVehicle, NULL, false));
            CPedTaskPair &leaderPair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[7];
            if (leaderPair.m_pPed && (pPed == NULL || leaderPair.m_pPed == pPed))
            {
                leaderPair.m_pTask = pSequence;
            }
            else
            {
                delete pSequence;
            }

            int iMaxPassengers = pVehicle->m_nMaxPassengers;
            int iPassenger = 0;
            for (int i = 0; i < 7; i++)
            {
                if (iPassenger < iMaxPassengers && pPedGroup->GetGroupMembership()->GetMember(i))
                {
                    int iDoor = CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(*pVehicle, iPassenger);
                    pSequence = new CTaskComplexSequence;
                    pSequence->AddTask(new CTaskComplexEnterCarAsPassenger(pVehicle, iDoor, false));
                    pSequence->AddTask(new CTaskSimpleCarDrive(pVehicle, NULL, false));
                    CPedTaskPair &pair = pPedGroup->GetGroupIntelligence()->m_defaultPedTaskPairs[i];
                    if (pair.m_pPed && (pair.m_pPed == pPed || pPed == NULL))
                    {
                        pair.m_pTask = pSequence;
                    }
                    else
                    {
                        delete pSequence;
                    }
                    iPassenger++;
                }
            }
        }
    }
}

const CPedGroupDefaultTaskAllocator *CPedGroupDefaultTaskAllocators::Get(const int iType)
{
    const CPedGroupDefaultTaskAllocator *p = NULL;
    switch (iType)
    {
    case 0:
        p = &ms_followAnyMeansAllocator;
        break;
    case 1:
        p = &ms_followLimitedAllocator;
        break;
    case 2:
        p = &ms_standStillAllocator;
        break;
    case 3:
        p = &ms_chatAllocator;
        break;
    case 4:
        p = &ms_sitInLeaderCarAllocator;
        break;
    case 5:
        p = &ms_randomAllocator;
        break;
    }
    return p;
}

CPedGroupIntelligence::CPedGroupIntelligence()
{
    m_iSequenceTaskID = -1;
    for (int i = 0; i < 8; i++)
    {
        m_pedTaskPairs[i].m_pPed = NULL;
        m_pedTaskPairs[i].m_pTask = NULL;

        m_secondaryPedTaskPairs[i].m_pPed = NULL;
        m_secondaryPedTaskPairs[i].m_pTask = NULL;

        m_scriptCommandPedTaskPairs[i].m_pPed = NULL;
        m_scriptCommandPedTaskPairs[i].m_pTask = NULL;

        m_defaultPedTaskPairs[i].m_pPed = NULL;
        m_defaultPedTaskPairs[i].m_pTask = NULL;
    }
    m_pDefaultTaskAllocator = &CPedGroupDefaultTaskAllocators::ms_standStillAllocator;
    m_pPrimaryTaskAllocator = NULL;
    m_pEventResponseTaskAllocator = NULL;
    m_iDecisionMaker = -1;
}

CPedGroupIntelligence::~CPedGroupIntelligence()
{
    Flush();
}

void CPedGroupIntelligence::SetGroupDecisionMakerType(const int iDecisionMaker)
{
    m_iDecisionMaker = iDecisionMaker;
}

void CPedGroupIntelligence::Flush()
{
    for (int i = 0; i < 8; i++)
    {
        m_pedTaskPairs[i].Flush();
        m_secondaryPedTaskPairs[i].Flush();
        m_defaultPedTaskPairs[i].Flush();
        m_scriptCommandPedTaskPairs[i].Flush();
    }

    if (m_pHighestPriorityEvent == m_pCurrentEvent)
    {
        delete m_pHighestPriorityEvent;
        m_pCurrentEvent = m_pHighestPriorityEvent = NULL;
    }
    else
    {
        delete m_pCurrentEvent;
        m_pCurrentEvent = NULL;
        delete m_pHighestPriorityEvent;
        m_pHighestPriorityEvent = NULL;
    }

    delete m_pPrimaryTaskAllocator;
    m_pPrimaryTaskAllocator = NULL;
    delete m_pEventResponseTaskAllocator;
    m_pEventResponseTaskAllocator = NULL;
    m_iDecisionMaker = -1;
    m_iSequenceTaskID = -1;
}

void CPedGroupIntelligence::SetDefaultTaskAllocatorType(const int iType)
{
    SetDefaultTaskAllocator(CPedGroupDefaultTaskAllocators::Get(iType));
}

void CPedGroupIntelligence::SetDefaultTaskAllocator(const CPedGroupDefaultTaskAllocator *p)
{
    m_pDefaultTaskAllocator = p;
    ComputeDefaultTasks(NULL);
}

void CPedGroupIntelligence::SetPrimaryTaskAllocator(CTaskAllocator *p)
{
    delete m_pPrimaryTaskAllocator;
    m_pPrimaryTaskAllocator = p;
}

void CPedGroupIntelligence::SetEventResponseTaskAllocator(CTaskAllocator *p)
{
    delete m_pEventResponseTaskAllocator;
    m_pEventResponseTaskAllocator = p;
}

bool CPedGroupIntelligence::AddEvent(CEvent &rEvent)
{
    if (rEvent.GetEventType() == CEventTypes::EVENT_GROUP_EVENT)
    {
        CEventGroupEvent &rEventGroupEvent = (CEventGroupEvent &)rEvent;
        if (rEventGroupEvent.AffectsPedGroup(m_pPedGroup) == true)
        {
            if (rEventGroupEvent.GetBaseEvent()->AffectsPedGroup(m_pPedGroup) == true)
            {
                CEntity *pSourceEntity = rEventGroupEvent.GetBaseEvent()->GetSourceEntity();
                if (pSourceEntity && pSourceEntity->GetType() == ENTITY_TYPE_PED)
                {
                    CPed *pSourcePed = (CPed *)pSourceEntity;
                    if (m_pPedGroup->GetGroupMembership()->IsMember(pSourcePed))
                    {
                        return false;
                    }
                }

                CEvent *pBaseEvent = rEventGroupEvent.GetBaseEvent();
                if (pBaseEvent->HasEditableResponse() == true)
                {
                    CEventEditableResponse *pEventEditableResponse = (CEventEditableResponse *)pBaseEvent;
                    pEventEditableResponse->ComputeResponseTaskType(m_pPedGroup);
                    if (pEventEditableResponse->WillRespond() != true)
                    {
                        return false;
                    }
                }

                if (m_pHighestPriorityEvent == NULL ||
                    rEventGroupEvent.BaseEventTakesPriorityOverBaseEvent(*m_pHighestPriorityEvent) == true)
                {
                    delete m_pHighestPriorityEvent;
                    m_pHighestPriorityEvent = (CEventGroupEvent *)rEvent.Clone();
                    return true;
                }
            }
        }
    }
    return false;
}

void CPedGroupIntelligence::SetEventResponseTask(CPed *pPed, const bool bMain, const CTask &TaskMain,
                                                 const bool bSecondary, const CTask &TaskSecondary, const int iSlot)
{
    if (bMain == true)
    {
        SetTask(pPed, TaskMain, m_pedTaskPairs, -1, false);
    }
    if (bSecondary == true)
    {
        SetTask(pPed, TaskSecondary, m_secondaryPedTaskPairs, iSlot, false);
    }
}

void CPedGroupIntelligence::SetScriptCommandTask(CPed *pPed, const CTask &Task)
{
    SetTask(pPed, Task, m_scriptCommandPedTaskPairs, -1, true);
}

void CPedGroupIntelligence::SetDefaultTask(CPed *pPed, const CTask &Task)
{
    SetTask(pPed, Task, m_defaultPedTaskPairs, -1, false);
}

void CPedGroupIntelligence::SetTask(CPed *pPed, const CTask &Task, CPedTaskPair *p, const int iSlot, const bool bForce)
{
    int i;
    for (i = 0; i < 8; i++)
    {
        if (p[i].m_pPed == pPed)
        {
            break;
        }
    }
    if (i == 8)
        return;

    if (p[i].m_pTask && (bForce || p[i].m_pTask->GetTaskType() != Task.GetTaskType()))
    {
        CTask *pTask = p[i].m_pTask;
        p[i].m_pTask = Task.Clone();
        p[i].m_iSlot = iSlot;
        delete pTask;
    }
    else if (p[i].m_pTask == NULL)
    {
        p[i].m_pTask = Task.Clone();
        p[i].m_iSlot = iSlot;
    }
}

void CPedGroupIntelligence::SetTask(Int32 Index, const CTask &Task, CPedTaskPair *p, const int iSlot, const bool bForce)
{
    if (p[Index].m_pTask && (bForce || p[Index].m_pTask->GetTaskType() != Task.GetTaskType()))
    {
        CTask *pTask = p[Index].m_pTask;
        p[Index].m_pTask = Task.Clone();
        p[Index].m_iSlot = iSlot;
        delete pTask;
    }
    else if (p[Index].m_pTask == NULL)
    {
        p[Index].m_pTask = Task.Clone();
        p[Index].m_iSlot = iSlot;
    }
}

void CPedGroupIntelligence::ComputeDefaultTasks(CPed *pPed)
{
    FlushTasks(m_defaultPedTaskPairs, pPed);
    if (m_pDefaultTaskAllocator)
    {
        m_pDefaultTaskAllocator->AllocateDefaultTasks(m_pPedGroup, pPed);
    }
}

const CTask *CPedGroupIntelligence::GetTaskMain(CPed *pPed) const
{
    const CTask *pTask = GetTask(pPed, m_scriptCommandPedTaskPairs);
    if (pTask == NULL)
    {
        pTask = GetTask(pPed, m_pedTaskPairs);
        if (pTask == NULL)
        {
            pTask = GetTask(pPed, m_defaultPedTaskPairs);
        }
    }
    return pTask;
}

const CTask *CPedGroupIntelligence::GetTaskSecondary(CPed *pPed) const
{
    return GetTask(pPed, m_secondaryPedTaskPairs);
}

int CPedGroupIntelligence::GetTaskSecondarySlot(CPed *pPed) const
{
    return GetTaskSlot(pPed, m_secondaryPedTaskPairs);
}

const CTask *CPedGroupIntelligence::GetTaskScriptCommand(CPed *pPed) const
{
    return GetTask(pPed, m_scriptCommandPedTaskPairs);
}

const CTask *CPedGroupIntelligence::GetTaskDefault(CPed *pPed) const
{
    return GetTask(pPed, m_defaultPedTaskPairs);
}

CTask *CPedGroupIntelligence::GetTask(CPed *pPed, const CPedTaskPair *p) const
{
    for (int i = 0; i < 8; i++)
    {
        if (p[i].m_pPed == pPed)
        {
            return p[i].m_pTask;
        }
    }
    return NULL;
}

int CPedGroupIntelligence::GetTaskSlot(CPed *pPed, const CPedTaskPair *p) const
{
    for (int i = 0; i < 8; i++)
    {
        if (p[i].m_pPed == pPed)
        {
            return p[i].m_iSlot;
        }
    }
    return -1;
}

bool CPedGroupIntelligence::ReportFinishedTask(const CPed *pPed, const CTask &finishedTask)
{
    bool b = ReportFinishedTask(pPed, finishedTask, m_scriptCommandPedTaskPairs);
    if (!b)
    {
        b = ReportFinishedTask(pPed, finishedTask, m_pedTaskPairs);
    }
    if (!b)
    {
        ReportFinishedTask(pPed, finishedTask, m_secondaryPedTaskPairs);
        ReportFinishedTask(pPed, finishedTask, m_defaultPedTaskPairs);
    }
    return b;
}

bool CPedGroupIntelligence::ReportFinishedTask(const CPed *pPed, const CTask &finishedTask, CPedTaskPair *pPedTaskPairs)
{
    bool bFoundTask = false;
    for (int i = 0; i < 8; i++)
    {
        if (pPedTaskPairs[i].m_pPed == pPed && pPedTaskPairs[i].m_pTask &&
            finishedTask.GetTaskType() == pPedTaskPairs[i].m_pTask->GetTaskType())
        {
            delete pPedTaskPairs[i].m_pTask;
            pPedTaskPairs[i].m_pTask = NULL;
            bFoundTask = true;
            break;
        }
    }
    return bFoundTask;
}

void CPedGroupIntelligence::ReportAllTasksFinished()
{
    ReportAllTasksFinished(m_pedTaskPairs);
    ReportAllTasksFinished(m_scriptCommandPedTaskPairs);
    ReportAllTasksFinished(m_secondaryPedTaskPairs);
}

void CPedGroupIntelligence::ReportAllBarScriptTasksFinished()
{
    ReportAllTasksFinished(m_pedTaskPairs);
    ReportAllTasksFinished(m_secondaryPedTaskPairs);
}

void CPedGroupIntelligence::ReportAllTasksFinished(CPedTaskPair *pPedTaskPairs)
{
    for (int i = 0; i < 8; i++)
    {
        if (pPedTaskPairs[i].m_pTask)
        {
            delete pPedTaskPairs[i].m_pTask;
            pPedTaskPairs[i].m_pTask = NULL;
        }
    }
}

bool CPedGroupIntelligence::IsGroupResponding() const
{
    for (int i = 0; i < 8; i++)
    {
        if (m_pedTaskPairs[i].m_pPed && m_pedTaskPairs[i].m_pTask)
        {
            return true;
        }
        if (m_secondaryPedTaskPairs[i].m_pPed && m_secondaryPedTaskPairs[i].m_pTask)
        {
            return true;
        }
    }
    return false;
}

bool CPedGroupIntelligence::IsCurrentEventValid() const
{
    if (m_pCurrentEvent &&
        m_pCurrentEvent->GetBaseEvent()->GetEventType() == CEventTypes::EVENT_PLAYER_COMMAND_TO_GROUP)
    {
        CEventPlayerCommandToGroupAttack *p = (CEventPlayerCommandToGroupAttack *)m_pCurrentEvent->GetBaseEvent();
        if (p->GetSourceEntity() && p->GetSourceEntity()->GetIsTypePed())
        {
            CPed *pTarget = (CPed *)p->GetSourceEntity();
            if (m_pPedGroup->GetGroupMembership()->IsMember(pTarget))
            {
                return false;
            }
        }
    }
    return true;
}

void CPedGroupIntelligence::ComputeScriptCommandTasks()
{
    const CPedGroupMembership &membership = *m_pPedGroup->GetGroupMembership();

    CPedTaskPair scriptCommandPedTaskPairs[8];
    int i;
    for (i = 0; i < 8; i++)
    {
        scriptCommandPedTaskPairs[i].m_pPed = m_scriptCommandPedTaskPairs[i].m_pPed;
        scriptCommandPedTaskPairs[i].m_pTask = m_scriptCommandPedTaskPairs[i].m_pTask;

        if (membership.GetMember(i) != scriptCommandPedTaskPairs[i].m_pPed)
        {
            scriptCommandPedTaskPairs[i].m_pPed = membership.GetMember(i);

            scriptCommandPedTaskPairs[i].m_pTask = GetTask(membership.GetMember(i), m_scriptCommandPedTaskPairs);
        }
    }

    for (i = 0; i < 8; i++)
    {
        if (m_scriptCommandPedTaskPairs[i].m_pTask)
        {
            if (GetTask(m_scriptCommandPedTaskPairs[i].m_pPed, scriptCommandPedTaskPairs) == NULL)
            {
                delete m_scriptCommandPedTaskPairs[i].m_pTask;
                m_scriptCommandPedTaskPairs[i].m_pTask = NULL;
                m_scriptCommandPedTaskPairs[i].m_pPed = NULL;
            }
        }
    }

    for (i = 0; i < 8; i++)
    {
        m_scriptCommandPedTaskPairs[i].m_pPed = scriptCommandPedTaskPairs[i].m_pPed;
        m_scriptCommandPedTaskPairs[i].m_pTask = scriptCommandPedTaskPairs[i].m_pTask;
    }
}

void CPedGroupIntelligence::ProcessIgnorePlayerGroup()
{
    if (FindPlayerWanted(-1)->m_EverybodyBackOff)
    {
        const CPedGroupMembership &membership = *m_pPedGroup->GetGroupMembership();

        bool bInvolvesPlayer = false;

        if (m_pCurrentEvent && m_pCurrentEvent->GetBaseEvent()->GetEventType() == CEventTypes::EVENT_LEADER_ENTRY_EXIT)
        {
            return;
        }
        if (m_pCurrentEvent &&
            m_pCurrentEvent->GetBaseEvent()->GetEventType() == CEventTypes::EVENT_LEADER_ENTERED_CAR_AS_DRIVER)
        {
            return;
        }

        if (FindPlayerPed(-1) == membership.GetLeader())
        {
            bInvolvesPlayer = true;
        }
        else if (m_pCurrentEvent)
        {
            CEntity *pSource = m_pCurrentEvent->GetBaseEvent()->GetSourceEntity();
            if (pSource && pSource->GetIsTypePed())
            {
                CPed *pSourcePed = (CPed *)pSource;
                CPedGroup *pSourcePedGroup = CPedGroups::GetPedsGroup(pSourcePed);
                if (pSourcePedGroup && FindPlayerPed(-1) == pSourcePedGroup->GetGroupMembership()->GetLeader())
                {
                    bInvolvesPlayer = true;
                }
            }
        }

        if (bInvolvesPlayer && m_pCurrentEvent)
        {
            delete m_pCurrentEvent;
            m_pCurrentEvent = NULL;
            delete m_pEventResponseTaskAllocator;
            m_pEventResponseTaskAllocator = NULL;
            FlushTasks(m_pedTaskPairs, NULL);
            FlushTasks(m_secondaryPedTaskPairs, NULL);
        }
    }
}

void CPedGroupIntelligence::Process()
{
    ProcessIgnorePlayerGroup();

    const CPedGroupMembership &membership = *m_pPedGroup->GetGroupMembership();

    if (m_pCurrentEvent && m_pPrimaryTaskAllocator == NULL && (!IsGroupResponding() || !IsCurrentEventValid()))
    {
        delete m_pCurrentEvent;
        m_pCurrentEvent = NULL;
        delete m_pEventResponseTaskAllocator;
        m_pEventResponseTaskAllocator = NULL;
    }

    bool bResync = false;
    int i;
    for (i = 0; i < 8; i++)
    {
        if (membership.GetMember(i) != m_pedTaskPairs[i].m_pPed)
        {
            m_pedTaskPairs[i].m_pPed = membership.GetMember(i);
            m_secondaryPedTaskPairs[i].m_pPed = membership.GetMember(i);
            m_defaultPedTaskPairs[i].m_pPed = membership.GetMember(i);
            bResync = true;
        }
    }

    if (bResync)
    {
        if (m_pPrimaryTaskAllocator)
        {
            m_pPrimaryTaskAllocator->AllocateTasks(this);
        }
        else
        {
            ComputeDefaultTasks(NULL);
            ComputeScriptCommandTasks();
            if (m_pCurrentEvent)
            {
                if (m_pEventResponseTaskAllocator)
                {
                    FlushTasks(m_pedTaskPairs, NULL);
                    m_pEventResponseTaskAllocator->AllocateTasks(this);
                }
                else
                {
                    m_pEventResponseTaskAllocator = ComputeEventResponseTasks();
                }
            }
        }
    }

    CEvent *pNewEvent = NULL;
    if (m_pHighestPriorityEvent)
    {
        if (m_pCurrentEvent == NULL ||
            ((m_pHighestPriorityEvent->GetBaseEvent()->GetEventType() !=
                  m_pCurrentEvent->GetBaseEvent()->GetEventType() ||
              m_pHighestPriorityEvent->GetBaseEvent()->CanBeInterruptedBySameEvent() == true) &&
             m_pHighestPriorityEvent->BaseEventTakesPriorityOverBaseEvent(*m_pCurrentEvent) == true))
        {
            delete m_pCurrentEvent;
            m_pCurrentEvent = m_pHighestPriorityEvent;
            m_pHighestPriorityEvent = NULL;
            delete m_pEventResponseTaskAllocator;
            m_pEventResponseTaskAllocator = NULL;
            m_pEventResponseTaskAllocator = ComputeEventResponseTasks();
        }
        else if (m_pHighestPriorityEvent->GetBaseEvent()->GetEventType() ==
                     m_pCurrentEvent->GetBaseEvent()->GetEventType() &&
                 m_pHighestPriorityEvent->GetBaseEvent()->CanBeInterruptedBySameEvent() == true)
        {
            pNewEvent = m_pHighestPriorityEvent->Clone();
        }
    }

    if (m_pPrimaryTaskAllocator && m_pPrimaryTaskAllocator->ProcessGroup(this) == NULL)
    {
        delete m_pPrimaryTaskAllocator;
        m_pPrimaryTaskAllocator = NULL;
    }

    if (m_pHighestPriorityEvent && m_pCurrentEvent != m_pHighestPriorityEvent)
    {
        delete m_pHighestPriorityEvent;
        m_pHighestPriorityEvent = NULL;
    }

    if (m_pPrimaryTaskAllocator == NULL && m_pCurrentEvent && m_pEventResponseTaskAllocator)
    {
        m_pEventResponseTaskAllocator->ProcessGroup(this);
    }

    if (pNewEvent)
    {
        AddEvent(*pNewEvent);
        delete pNewEvent;
    }
}

CTaskAllocator *CPedGroupIntelligence::ComputeEventResponseTasks()
{
    FlushTasks(m_pedTaskPairs, NULL);
    FlushTasks(m_secondaryPedTaskPairs, NULL);

    return CGroupEventHandler::ComputeEventResponseTasks(*m_pCurrentEvent, m_pPedGroup);
}

void CPedGroupIntelligence::FlushTasks(CPedTaskPair *a, CPed *pPed)
{
    for (int i = 0; i < 8; i++)
    {
        if (pPed == NULL || a[i].m_pPed == pPed)
        {
            if (a[i].m_pTask)
            {
                delete a[i].m_pTask;
            }
            a[i].m_pTask = NULL;
        }
    }
}

CTaskAllocator *CGroupEventHandler::ComputeEventResponseTasks(const CEventGroupEvent &rEventGroupEvent,
                                                              CPedGroup *pPedGroup)
{
    CTaskAllocator *pAllocator = NULL;
    const CEvent &rEvent = *rEventGroupEvent.GetBaseEvent();
    CPed *pOriginatorPed = rEventGroupEvent.GetDistressedPed();
    switch (rEvent.GetEventType())
    {
    case CEventTypes::EVENT_LEADER_ENTERED_CAR_AS_DRIVER:
        ComputeResponseLeaderEnteredCar(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_LEADER_EXITED_CAR_AS_DRIVER:
        ComputeResponseLeaderExitedCar(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_LEADER_QUIT_ENTERING_CAR_AS_DRIVER:
        ComputeResponsLeaderQuitEnteringCar(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_LEADER_ENTRY_EXIT:
        ComputeResponseLeaderEnterExit(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_DANGER:
        ComputeResponseDanger(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_ACQUAINTANCE_PED_HATE:
    case CEventTypes::EVENT_ACQUAINTANCE_PED_DISLIKE:
        pAllocator = ComputeResponsePedThreat(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_ACQUAINTANCE_PED_LIKE:
    case CEventTypes::EVENT_ACQUAINTANCE_PED_RESPECT:
        ComputeResponsePedFriend(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_SEEN_COP:
        pAllocator = ComputeResponseSeenCop(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_DAMAGE:
        pAllocator = ComputeResponseDamage(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_SEXY_PED:
        ComputeResponseSexyPed(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_GUN_AIMED_AT:
        pAllocator = ComputeResponseGunAimedAt(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_SHOT_FIRED:
        pAllocator = ComputeResponseShotFired(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_DRAGGED_OUT_CAR:
        pAllocator = ComputeResponseDraggedOutCar(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_VEHICLE_DAMAGE_WEAPON:
    case CEventTypes::EVENT_VEHICLE_DAMAGE_COLLISION:
        pAllocator = ComputeResponseVehicleDamage(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_NEW_GANG_MEMBER:
        ComputeResponseNewGangMember(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_PLAYER_COMMAND_TO_GROUP:
    case CEventTypes::EVENT_PLAYER_COMMAND_TO_GROUP_GATHER:
        pAllocator = ComputeResponsePlayerCommand(rEvent, pPedGroup, pOriginatorPed);
        break;
    case CEventTypes::EVENT_LEAN_ON_CAR:
        ComputeLeanOnVehicleResponse(rEvent, pPedGroup, pOriginatorPed);
        break;
    default:
        break;
    }
    return pAllocator;
}

CTaskAllocator *CGroupEventHandler::ComputeResponseDanger(const CEvent &rEvent, CPedGroup *pPedGroup,
                                                          CPed *pOriginatorPed)
{
    const CEventDanger &eventDanger = (const CEventDanger &)rEvent;
    CEntity *pSourceEntity = eventDanger.GetSourceEntity();
    if (pSourceEntity && pSourceEntity->GetIsTypePed())
    {
        switch (eventDanger.GetResponseTaskType())
        {
        case CTaskTypes::TASK_GROUP_FLEE_THREAT:
            ComputeFleePedResponse(pPedGroup, (CPed *)pSourceEntity, pOriginatorPed, false);
            break;
        default:
            break;
        }
    }
    return NULL;
}

CTaskAllocator *CGroupEventHandler::ComputeLeanOnVehicleResponse(const CEvent &rEvent, CPedGroup *pPedGroup,
                                                                 CPed *pOriginatorPed)
{
    CPed *pLeader = pPedGroup->GetGroupMembership()->GetLeader();
    if (pLeader)
    {
        CTaskGoToVehicleAndLean task(((const CEventLeanOnVehicle &)rEvent).m_pVehicle,
                                     ((const CEventLeanOnVehicle &)rEvent).m_time);
        pPedGroup->GetGroupIntelligence()->SetEventResponseTask(pLeader, true, task, false, CTaskSimpleNone(), -1);
    }
    return NULL;
}

CTaskAllocator *CGroupEventHandler::ComputeKillThreatsBasicResponse(CPedGroup *pPedGroup, CPed *pThreatPed,
                                                                    CPed *pOriginatorPed, bool8 bDamageOriginator)
{
    if (IsKillTaskAppropriate(pPedGroup, pThreatPed) == true)
    {
        if (pPedGroup->GetGroupCreatedBy() == 0)
        {
            return new CTaskAllocatorKillThreatsBasicRandomGroup(pThreatPed);
        }
        else
        {
            return new CTaskAllocatorKillThreatsBasic(pThreatPed);
        }
    }
    else
    {
        ComputeFleePedResponse(pPedGroup, pThreatPed, pOriginatorPed, false);
        return NULL;
    }
}

CTaskAllocator *CGroupEventHandler::ComputeDrivebyResponse(CPedGroup *pPedGroup, CPed *pThreatPed, CPed *pOriginatorPed)
{
    return new CTaskAllocatorKillThreatsDriveby(pThreatPed);
}

CTaskAllocator *CGroupEventHandler::ComputeKillPlayerBasicResponse(CPedGroup *pPedGroup, CPed *pThreatPed,
                                                                   CPed *pOriginatorPed, bool8 bDamageOriginator)
{
    if (pThreatPed)
    {
        if (IsKillTaskAppropriate(pPedGroup, pThreatPed) != true)
        {
            ComputeFleePedResponse(pPedGroup, pThreatPed, pOriginatorPed, false);
        }
        else
        {
            const CPedGroupMembership &membership = *pPedGroup->GetGroupMembership();
            CPedGroupIntelligence *pIntelligence = pPedGroup->GetGroupIntelligence();
            int i;
            for (i = 0; i < 8; i++)
            {
                CPed *pMember = membership.GetMember(i);
                if (pMember)
                {
                    CTaskComplexKillPedOnFoot task(pThreatPed, -1, 0, 0, 0, 1);
                    pIntelligence->SetEventResponseTask(pMember, true, task, false, CTaskSimpleNone(), -1);
                }
            }
        }
    }
    return NULL;
}

CTaskAllocator *CGroupEventHandler::ComputeFleePedResponse(CPedGroup *pPedGroup, CPed *pThreatPed, CPed *pOriginatorPed,
                                                           bool8 bDamageOriginator)
{
    if (pThreatPed == NULL)
    {
        return NULL;
    }

    const CPedGroupMembership &membership = *pPedGroup->GetGroupMembership();
    CPedGroupIntelligence *pIntelligence = pPedGroup->GetGroupIntelligence();

    if (membership.GetLeader() == NULL ||
        (pThreatPed->GetPosition() - membership.GetLeader()->GetPosition()).MagnitudeSqr() > 64.0f)
    {
        return NULL;
    }

    for (int i = 0; i < 8; i++)
    {
        CPed *pMember = membership.GetMember(i);
        if (pMember)
        {
            // the range is unconfirmed: the result isn't used
            const int32 time = CGeneral::GetRandomNumberInRange(0, 1000);
            CTaskComplexSmartFleeEntity task(pThreatPed, false, 60.0f, 10000,
                                             CTaskComplexSmartFleeEntity::ms_iEntityPosCheckPeriod,
                                             CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold);
            pIntelligence->SetEventResponseTask(pMember, true, task, false, CTaskSimpleNone(), -1);
        }
    }
    return NULL;
}

CPedGroup::CPedGroup()
    : m_iGroupCreatedBy(0)
{
    m_lastPedRespondedTo = NULL;
    m_followLeader = true;
    m_membership.SetPedGroup(this);
    m_intelligence.SetPedGroup(this);
}

CPedGroup::~CPedGroup()
{
}

void CPedGroup::Process()
{
    m_membership.Process();
    m_intelligence.Process();
}

void CPedGroup::Flush()
{
    m_membership.Flush();
    m_intelligence.Flush();
    SetGroupCreatedBy(0);
}

void CPedGroup::RemoveAllFollowers()
{
    m_membership.RemoveAllFollowers(false);
}

void CPedGroup::Teleport(const CVector &vNewPos)
{
    CPed *pLeader = m_membership.GetLeader();
    if (pLeader)
    {
        if (pLeader->IsAlive() == true)
        {
            pLeader->Teleport(vNewPos, false);
        }
    }

    if (m_intelligence.GetCurrentEvent() &&
        m_intelligence.GetCurrentEvent()->GetBaseEvent()->GetEventType() == CEventTypes::EVENT_LEADER_ENTRY_EXIT)
    {
        return;
    }

    if (pLeader && !pLeader->m_nPedFlags.bInVehicle)
    {
        for (int i = 0; i < 7; i++)
        {
            CPed *pFollower = m_membership.GetMember(i);
            if (pFollower && pFollower->m_nPedFlags.bInVehicle && pFollower->GetCharCreatedBy() != MISSION_CHAR)
            {
                if (pFollower->IsAlive() == true)
                {
                    CTaskSimpleCarSetPedOut task(
                        pFollower->m_pMyVehicle,
                        CCarEnterExit::ComputeTargetDoorToExit(*pFollower->m_pMyVehicle, *pFollower), false);
                    task.SetIsWarpingPedOutOfCar();
                    task.ProcessPed(pFollower);
                }
            }
        }
    }

    int i;
    for (i = 0; i < 7; i++)
    {
        CPed *pFollower = m_membership.GetMember(i);
        if (pFollower && pFollower->IsAlive() == true)
        {
            CVector2D vOffset2D = CTaskComplexFollowLeaderInFormation::ms_offsets.GetOffSet(i);
            CVector vNewFollowerPos = vNewPos;
            vNewFollowerPos += CVector(vOffset2D.x, vOffset2D.y, 0.0f);
            pFollower->Teleport(vNewFollowerPos, false);
            pFollower->PositionAnyPedOutOfCollision();
            if (pFollower->GetPedIntelligence()->GetTaskEventResponse())
            {
                pFollower->GetPedIntelligence()->GetTaskEventResponse()->MakeAbortable(pFollower,
                                                                                       ABORT_PRIORITY_LEISURE, NULL);
            }
        }
    }
}

void CPedGroup::PlayerGaveCommand_Attack(CPed *pOriginatorPed, CPed *pAttackedPed)
{
    CEventPlayerCommandToGroup *pEventCommand = new CEventPlayerCommandToGroupAttack(pAttackedPed);
    CEventGroupEvent groupEvent(pOriginatorPed, pEventCommand);
    const bool b = m_intelligence.AddEvent(groupEvent);
    if (pAttackedPed && b == true && pAttackedPed->GetPedType() != PEDTYPE_GANG2)
    {
        if (pAttackedPed->GetPedType() >= PEDTYPE_GANG1 && pAttackedPed->GetPedType() <= PEDTYPE_GANG10)
        {
            pOriginatorPed->Say(147, 0, 1.0f, false, false, false);
        }
        else
        {
            pOriginatorPed->Say(148, 0, 1.0f, false, false, false);
        }
    }
}

void CPedGroup::PlayerGaveCommand_Gather(CPed *pOriginatorPed)
{
    CPedGroupMembership &membership = *GetGroupMembership();
    CPedGroupIntelligence *pGroupIntelligence = GetGroupIntelligence();
    CPed *pMember;
    CVector TargetCrs;
    CPedList TempPedList;

    TempPedList.BuildListFromGroup_NotInCar_NoLeader(&membership);
    if (pOriginatorPed->GetPedIntelligence()->IsInACarOrEnteringOne() && pOriginatorPed->m_pMyVehicle)
    {
        CFormation::GenerateGatherDestinations_AroundCar(&TempPedList, pOriginatorPed->m_pMyVehicle);
    }
    else
    {
        CFormation::GenerateGatherDestinations(&TempPedList, pOriginatorPed);
    }
    CFormation::DistributeDestinations(&TempPedList);

    for (Int32 i = 0; i < TempPedList.m_nMembers; i++)
    {
        pMember = TempPedList.m_aMembers[i];
        if (CFormation::ReturnDestinationForPed(pMember, TargetCrs) == true)
        {
            CTaskSimpleGoToPoint task(PEDMOVE_SPRINT, TargetCrs, 2.0f, true, false);
            pGroupIntelligence->SetEventResponseTask(pMember, true, task, false, CTaskSimpleNone(), -1);
        }
    }
}

CPed *CPedGroup::GetClosestGroupPed(CPed *pPed, float *retDistSqr)
{
    CPed *pClosestPed = NULL;
    float closestDistSqr = 100000000.0f;
    for (int32 i = 0; i < 8; i++)
    {
        CPed *pPedThis = m_membership.GetMember(i);
        if (pPedThis && pPedThis != pPed)
        {
            CVector vec = pPed->GetPosition() - pPedThis->GetPosition();
            float distSqr = vec.MagnitudeSqr();
            if (distSqr < closestDistSqr)
            {
                closestDistSqr = distSqr;
                pClosestPed = pPedThis;
            }
        }
    }
    if (retDistSqr)
    {
        *retDistSqr = closestDistSqr;
    }
    return pClosestPed;
}

bool CPedGroup::IsAnyoneUsingCar(const CVehicle &vehicle) const
{
    for (int i = 0; i < 8; i++)
    {
        CPed *pMember = m_membership.GetMember(i);
        if (pMember)
        {
            if (pMember->m_pMyVehicle && pMember->m_pMyVehicle == &vehicle && pMember->m_nPedFlags.bInVehicle)
            {
                return true;
            }

            CTaskComplexEnterCarAsDriver *pDriverTask =
                (CTaskComplexEnterCarAsDriver *)pMember->GetPedIntelligence()->FindTaskByType(
                    CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER);
            if (pDriverTask && pDriverTask->GetTargetVehicle() == &vehicle)
            {
                return true;
            }

            CTaskComplexEnterCarAsPassenger *pPassengerTask =
                (CTaskComplexEnterCarAsPassenger *)pMember->GetPedIntelligence()->FindTaskByType(
                    CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER);
            if (pPassengerTask && pPassengerTask->GetTargetVehicle() == &vehicle)
            {
                return true;
            }
        }
    }
    return false;
}

float CPedGroup::FindDistanceToFurthestMember()
{
    float GreatestDistance = 0.0f;
    CPed *pLeader = m_membership.GetLeader();
    if (pLeader)
    {
        for (Int32 M = 0; M < 7; M++)
        {
            CPed *pPed = m_membership.GetMember(M);
            if (pPed)
            {
                GreatestDistance =
                    CMaths::Max(GreatestDistance, (pPed->GetPosition() - pLeader->GetPosition()).Magnitude());
            }
        }
    }
    return GreatestDistance;
}

float CPedGroup::FindDistanceToNearestMember(CPed **ppNearestPed)
{
    float SmallestDistance = 10000000000.0f;
    CPed *pLeader = m_membership.GetLeader();
    if (pLeader)
    {
        for (Int32 M = 0; M < 7; M++)
        {
            CPed *pPed = m_membership.GetMember(M);
            if (pPed)
            {
                SmallestDistance =
                    CMaths::Min(SmallestDistance, (pPed->GetPosition() - pLeader->GetPosition()).Magnitude());
                if (ppNearestPed)
                {
                    *ppNearestPed = pPed;
                }
            }
        }
    }
    return SmallestDistance;
}

int32 CPedGroups::AddGroup()
{
    int iGroupID = -1;
    int i;
    for (i = 0; i < 8; i++)
    {
        if (!ms_activeGroups[i])
        {
            iGroupID = i;
            ms_activeGroups[i] = true;
            ms_groups[i].Flush();
            break;
        }
    }
    return iGroupID;
}

void CPedGroups::RemoveGroup(const int iGroupID)
{
    if (ms_activeGroups[iGroupID])
    {
        ms_activeGroups[iGroupID] = false;
        ms_groups[iGroupID].Flush();
    }
}

void CPedGroups::RemoveAllFollowersFromGroup(const int iGroupID)
{
    if (ms_activeGroups[iGroupID])
    {
        ms_groups[iGroupID].RemoveAllFollowers();
    }
}

void CPedGroups::Init()
{
    for (int i = 0; i < 8; i++)
    {
        RemoveGroup(i);
        ScriptReferenceIndex[i] = 1;
    }
}

void CPedGroups::Process()
{
    int i;
    for (i = 0; i < 8; i++)
    {
        if (ms_activeGroups[i])
        {
            CPedGroup &r = ms_groups[i];
            r.Process();
            if (r.GetGroupMembership()->CountMembers() == 0)
            {
                RemoveGroup(i);
            }
        }
    }

    // the sentinel is unconfirmed: the compiler threads it away
    int iDecisionMakerType = -2;
    if (CTheScripts::IsPlayerOnAMission() && !ms_bIsPlayerOnAMission)
    {
        ms_iNoOfPlayerKills = 0;
        iDecisionMakerType = 9;
    }
    else if (!CTheScripts::IsPlayerOnAMission() && ms_bIsPlayerOnAMission)
    {
        ms_iNoOfPlayerKills = 0;
        iDecisionMakerType = -1;
    }
    else if (CTheScripts::IsPlayerOnAMission() && ms_iNoOfPlayerKills == 8)
    {
        iDecisionMakerType = -1;
    }
    else if (CTheScripts::IsPlayerOnAMission())
    {
        iDecisionMakerType = 9;
    }

    if (iDecisionMakerType != -2)
    {
        for (i = 0; i < 8; i++)
        {
            if (ms_activeGroups[i] && ms_groups[i].GetGroupCreatedBy() == 0)
            {
                CPedGroup &r = ms_groups[i];
                r.GetGroupIntelligence()->SetGroupDecisionMakerType(iDecisionMakerType);
            }
        }
    }

    ms_bIsPlayerOnAMission = CTheScripts::IsPlayerOnAMission();
    if (!ms_bIsPlayerOnAMission)
    {
        ms_iNoOfPlayerKills = 0;
    }
}

void CPedGroups::RegisterKillByPlayer()
{
    if (ms_bIsPlayerOnAMission)
    {
        ms_iNoOfPlayerKills++;
    }
}

void CPedGroups::CleanUpForShutDown()
{
    for (UInt32 i = 0; i < 8; i++)
    {
        ms_groups[i].Flush();
    }
}

bool CPedGroups::IsGroupLeader(CPed *pPed)
{
    for (int i = 0; i < 8; i++)
    {
        if (ms_groups[i].GetGroupMembership()->IsLeader(pPed) && ms_activeGroups[i])
        {
            return true;
        }
    }
    return false;
}

CPedGroup *CPedGroups::GetPedsGroup(const CPed *pPed)
{
    for (int i = 0; i < 8; i++)
    {
        if (ms_activeGroups[i])
        {
            CPedGroupMembership *pGroupMembership = ms_groups[i].GetGroupMembership();
            if (pGroupMembership->IsMember(pPed))
            {
                return &ms_groups[i];
            }
        }
    }
    return NULL;
}

int32 CPedGroups::GetGroupId(CPedGroup *pPedGroup)
{
    for (int i = 0; i < 8; i++)
    {
        if (pPedGroup == &ms_groups[i])
        {
            return i;
        }
    }
    return -1;
}

bool CPedGroups::IsInPlayersGroup(const CPed *pPed)
{
    if (pPed->GetPlayerData())
    {
        return false;
    }
    return ms_groups[0].GetGroupMembership()->IsMember(pPed);
}

bool CPedGroups::AreInSameGroup(const CPed *pPed1, const CPed *pPed2)
{
    if (pPed1 == NULL || pPed2 == NULL)
    {
        return false;
    }

    int i;
    for (i = 0; i < 8; i++)
    {
        if (ms_activeGroups[i])
        {
            CPedGroup &r = ms_groups[i];
            if (r.GetGroupMembership()->IsMember(pPed1) && r.GetGroupMembership()->IsMember(pPed2))
            {
                return true;
            }
        }
    }
    return false;
}
