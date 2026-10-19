// Partial: declarations are added as decompiled units need them.
#pragma once

#include <stddef.h>
#include "pathfind.h"
#include "../Maths/Vector.h"
#include "../Task/TaskAnims.h"

class CPointRoute
{
    int m_iRouteSize;
    CVector m_routePoints[8];
};

class CPatrolRoute
{
    int m_iRouteSize;
    CAnimNameDescriptor m_anims[8];
    CVector m_routePoints[8];
};

class CNodeRoute
{
    int m_iRouteSize;
    CNodeAddress m_routePoints[8];
};
