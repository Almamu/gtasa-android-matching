#include "Projectile.h"

CProjectile::CProjectile(int32 nModelIndex)
{
    SetMass(1.0f);
    SetTurnMass(1.0f);
    SetAirResistance(0.99999f);
    SetElasticity(0.75f);
    // 0.0008f is one bit off: the original's constant is a product or quotient (0.8f / 1000.0f and the like)
    SetBuoyancyConstant(0.8f / 1000.0f);

    m_nFlags.bTunnelTransition = true;

    SetIsStatic(false);
    SetIgnoresExplosions(true);

    SetModelIndex(nModelIndex);

    // the same value as CHandObject's
    ObjectCreatedBy = GAME_OBJECT;
}

CProjectile::~CProjectile()
{
}
