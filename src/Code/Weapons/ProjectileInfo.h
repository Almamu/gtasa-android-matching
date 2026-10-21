// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "WeaponInfo.h"

class CEntity;
class CObject;
class FxSystem_c;

class CProjectileInfo
{
public:
    eWeaponType m_eProjectileType;
    CEntity *m_pEntProjectileOwner;
    CEntity *m_pTargetEntity;
    UInt32 m_fTimeExpires;
    bool m_bProjectileActive;
    CVector OldCoors;
    FxSystem_c *m_fxSystem;
    static bool AddProjectile(CEntity *pEntProjOwner, eWeaponType ProjType, CVector vecInitialPosition,
                              float ThrowForce, CVector *pFireDirn, CEntity *pTargetEntity);
    static bool RemoveIfThisIsAProjectile(CObject *pObject);
};
