// Partial: declarations are added as decompiled units need them.
#pragma once

#include <stddef.h>
#include "../../Core/dma.h"
#include "../TaskTimer.h"

class CPed;
class CPedGroupIntelligence;

class CTaskAllocator
{
public:
    CTaskAllocator();
    virtual ~CTaskAllocator();
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
    virtual void AllocateTasks(CPedGroupIntelligence *) = 0;
    virtual CTaskAllocator *ProcessGroup(CPedGroupIntelligence *pGroupIntelligence);
    virtual bool IsFinished(CPedGroupIntelligence *pGroupIntelligence);
    virtual void Abort();
    virtual int GetType() const = 0;
};

class CTaskAllocatorAttack : public CTaskAllocator
{
protected:
    CPed *m_pTarget;
    Int32 m_GroupTargetID;
    CPed *m_pOriginator;
    CTaskTimer m_NextUpdateTimer;
public:
    CTaskAllocatorAttack(CPed *, int, CPed *);
    virtual ~CTaskAllocatorAttack();
    virtual void AllocateTasks(CPedGroupIntelligence *pGroupIntelligence);
    virtual int GetType() const;
    virtual CTaskAllocator *ProcessGroup(CPedGroupIntelligence *pGroupIntelligence);
};

class CTaskAllocatorPlayerCommandAttack : public CTaskAllocatorAttack
{
public:
    Int32 m_PedTypeToAttack;
    CTaskAllocatorPlayerCommandAttack(CPed *, Int32, Int32);
    virtual ~CTaskAllocatorPlayerCommandAttack();
    virtual void AllocateTasks(CPedGroupIntelligence *pGroupIntelligence);
    virtual int GetType() const;
    virtual CTaskAllocator *ProcessGroup(CPedGroupIntelligence *pGroupIntelligence);
};
