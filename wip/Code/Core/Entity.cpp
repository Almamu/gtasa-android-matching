// Draft: 6/6 implemented functions match (262 bytes); Entity.o has 16,264 bytes in all. Reconstruct the remaining
// functions in original source order, then verify the whole linked library before moving this unit to src/.
#include "Code/Core/Entity.h"
#include "Code/ModelInfo/AtomicModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/RwStuff/handy.h"

void CEntity::SetModelIndex(uint32 index)
{
    SetModelIndexNoCreate(index);
    CreateRwObject();
}

void CEntity::UpdateRwFrame()
{
    if (m_pRwObject)
        RwFrameUpdateObjects((RwFrame *)m_pRwObject->parent);
}

void CEntity::UpdateRpHAnim()
{
    if (IsClumpSkinned((RpClump *)m_pRwObject) && !m_nFlags.bDontUpdateHierarchy)
        RpHAnimHierarchyUpdateMatrices(GETANIMHIERARCHYFROMSKINCLUMP((RpClump *)m_pRwObject));
}

bool CEntity::DoesNotCollideWithFlyers()
{
    CAtomicModelInfo *model = (CAtomicModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
    if (model->GetIsAnyTree())
        return true;
    return model->GetDontCollideWithFlyer();
}

void CEntity::SetupBigBuilding()
{
    m_nFlags.bUsesCollision = false;
    m_nFlags.bIsBIGBuilding = true;
    m_nFlags.bDontCastShadowsOn = true;
    CModelInfo::GetModelInfo(GetModelIndex())->SetIsLod(true);
}

class CBuilding;
class CVehicle;
class CPed;
class CObject;
class CDummy;
bool IsBuildingPointerValid(CBuilding *pBuilding);
bool IsVehiclePointerValid(CVehicle *pVehicle);
bool IsPedPointerValid(CPed *pPed);
bool IsObjectPointerValid(CObject *pObject);
bool IsDummyPointerValid(CDummy *pDummy);

bool IsEntityPointerValid(CEntity *pEntity)
{
    if (!pEntity)
        return false;

    switch (pEntity->GetType())
    {
    case ENTITY_TYPE_BUILDING:
        return IsBuildingPointerValid((CBuilding *)pEntity);
    case ENTITY_TYPE_VEHICLE:
        return IsVehiclePointerValid((CVehicle *)pEntity);
    case ENTITY_TYPE_PED:
        return IsPedPointerValid((CPed *)pEntity);
    case ENTITY_TYPE_OBJECT:
        return IsObjectPointerValid((CObject *)pEntity);
    case ENTITY_TYPE_DUMMY:
        return IsDummyPointerValid((CDummy *)pEntity);
    case 6:
        break;
    default:
        return false;
    }
    return true;
}
