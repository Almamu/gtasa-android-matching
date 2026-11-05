#include "TaskTypes.h"
#include "../Peds/Ped.h"
#include "Task.h"
#include "TaskFlee.h"

uint8 CTaskCategories::ComputeTaskCategory(const CTask *pTask)
{
    uint8 iTaskCategory = 1;

    bool bIsKillPedTask;
    bool bIsKillPlayerTask;
    IsKillPedTask(pTask, bIsKillPedTask, bIsKillPlayerTask);
    if (bIsKillPedTask)
        iTaskCategory = 4;

    // original bug: this and the flee test below call IsKillPedTask, not IsFollowPedTask and IsFleePedTask, so a
    // kill task ends up in category 4 after passing through 2, and follow and flee tasks stay in 1
    bool bIsFollowPedTask;
    bool bIsFollowPlayerTask;
    IsKillPedTask(pTask, bIsFollowPedTask, bIsFollowPlayerTask);
    if (bIsFollowPedTask)
        iTaskCategory = 2;

    bool bIsFleePedTask;
    bool bIsFleePlayerTask;
    IsKillPedTask(pTask, bIsFleePedTask, bIsFleePlayerTask);
    if (bIsFleePedTask)
        iTaskCategory = 4;

    return iTaskCategory;
}

// sets only bIsKillPedTask: CPlayerRelationshipRecorder::RecordRelationshipWithPlayer's kill test never passes
void CTaskCategories::IsKillPedTask(const CTask *pTask, bool &bIsKillPedTask, bool &bIsKillPlayerTask)
{
    bIsKillPedTask = false;
    bIsKillPlayerTask = false;

    const int iTaskType = pTask->GetTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_SIMPLE_FIGHT_CTRL:
    case CTaskTypes::TASK_SIMPLE_GUN_CTRL:
    case CTaskTypes::TASK_SIMPLE_THROW_CTRL:
        bIsKillPedTask = true;
        break;
    }
}

void CTaskCategories::IsFollowPedTask(const CTask *pTask, bool &bIsFollowPedTask, bool &bIsFollowPlayerTask)
{
    bIsFollowPedTask = false;
    bIsFollowPlayerTask = false;
}

void CTaskCategories::IsFleePedTask(const CTask *pTask, bool &bIsFleePedTask, bool &bIsFleePlayerTask)
{
    const CEntity *pFleeEntity = NULL;
    bIsFleePedTask = false;
    bIsFleePlayerTask = false;

    const int iTaskType = pTask->GetTaskType();
    switch (iTaskType)
    {
    case CTaskTypes::TASK_COMPLEX_FLEE_ENTITY:
    {
        const CTaskComplexFleeEntity *pTaskFlee = (const CTaskComplexFleeEntity *)pTask;
        pFleeEntity = pTaskFlee->GetFleeEntity();
        if (pFleeEntity && pFleeEntity->GetType() == ENTITY_TYPE_PED)
        {
            bIsFleePedTask = true;
            if (((const CPed *)pFleeEntity)->IsPlayer())
                bIsFleePlayerTask = true;
        }
        break;
    }
    case CTaskTypes::TASK_COMPLEX_SMART_FLEE_ENTITY:
    {
        const CTaskComplexSmartFleeEntity *pTaskSmartFlee = (const CTaskComplexSmartFleeEntity *)pTask;
        pFleeEntity = pTaskSmartFlee->GetFleeEntity();
        if (pFleeEntity && pFleeEntity->GetType() == ENTITY_TYPE_PED)
        {
            bIsFleePedTask = true;
            if (((const CPed *)pFleeEntity)->IsPlayer())
                bIsFleePlayerTask = true;
        }
        break;
    }
    default:
        break;
    }
}
