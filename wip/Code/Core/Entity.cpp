// Draft: 3/3 implemented functions match (92 bytes); Entity.o has 16,264 bytes in all. Reconstruct the remaining
// functions in original source order, then verify the whole linked library before moving this unit to src/.
#include "Code/Core/Entity.h"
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
