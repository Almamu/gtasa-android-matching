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
public:
    CPointRoute()
        : m_iRouteSize(0)
    {
    }
    CPointRoute(const CPointRoute &route) { From(route); }
    CPointRoute &operator=(const CPointRoute &route)
    {
        From(route);
        return *this;
    }
    // the body is a guess from the code its users left: only the used points are copied
    void From(const CPointRoute &route)
    {
        m_iRouteSize = route.m_iRouteSize;
        for (int i = 0; i < m_iRouteSize; i++)
            m_routePoints[i] = route.m_routePoints[i];
    }
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
    void Clear() { m_iRouteSize = 0; }
    void Add(const CVector &routeElement)
    {
        if (m_iRouteSize < 8)
        {
            m_routePoints[m_iRouteSize] = routeElement;
            m_iRouteSize++;
        }
    }
    const CVector &Get(const int i) const { return m_routePoints[i]; }
    int GetSize() const { return m_iRouteSize; }
    void Remove(const int index)
    {
        for (int i = index; i < m_iRouteSize - 1; i++)
            m_routePoints[i] = m_routePoints[i + 1];
        m_iRouteSize--;
    }
};

class CPatrolRoute
{
    int m_iRouteSize;
    CAnimNameDescriptor m_anims[8];
    CVector m_routePoints[8];
public:
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
    void Clear() { m_iRouteSize = 0; }
    bool Add(const CVector &routeElement, const CAnimNameDescriptor &animNameDescriptor)
    {
        if (m_iRouteSize >= 8)
            return false;
        m_routePoints[m_iRouteSize] = routeElement;
        m_anims[m_iRouteSize] = animNameDescriptor;
        m_iRouteSize++;
        return true;
    }
};

class CNodeRoute
{
    int m_iRouteSize;
    CNodeAddress m_routePoints[8];
public:
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
    void Clear() { m_iRouteSize = 0; }
    void Add(const CNodeAddress &node)
    {
        if (m_iRouteSize < 8)
        {
            m_routePoints[m_iRouteSize] = node;
            m_iRouteSize++;
        }
    }
};
