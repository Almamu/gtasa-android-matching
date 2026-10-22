// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "Task.h"
#include "TaskGoTo.h"

class CPed;
class CTask;
class InteriorGroup_c;
struct InteriorInfo_t;
class Interior_c;

class CTaskInteriorBeInHouse : public CTaskComplex
{
    InteriorGroup_c *m_pInteriorGroup;
    Interior_c *m_pCurrInterior;
    InteriorInfo_t *m_pCurrInteriorInfo;
public:
    CTaskInteriorBeInHouse(InteriorGroup_c *);
    virtual ~CTaskInteriorBeInHouse();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
private:
    void GetInfoForPedToUse(CPed *pPed, int32 *pTime);
};

class CTaskInteriorBeInOffice : public CTaskComplex
{
    InteriorGroup_c *m_pInteriorGroup;
    Interior_c *m_pCurrInterior;
    InteriorInfo_t *m_pCurrInteriorInfo;
public:
    CTaskInteriorBeInOffice(InteriorGroup_c *);
    virtual ~CTaskInteriorBeInOffice();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
private:
    void GetInfoForPedToUse(int32 *pTime);
};

class CTaskInteriorBeInShop : public CTaskComplexWander
{
    InteriorGroup_c *m_pInteriorGroup;
    InteriorInfo_t *m_currInteriorInfo;
    bool8 m_scanForStuff;
public:
    CTaskInteriorBeInShop(InteriorGroup_c *);
    virtual ~CTaskInteriorBeInShop();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetWanderType() const;  // vtable 13
    virtual int GetTaskType() const;  // vtable 5
    virtual void ScanForStuff(CPed *pPed);  // vtable 14
};

class CTaskInteriorShopKeeper : public CTaskComplex
{
public:
    bool8 m_startServeAnim;
private:
    InteriorGroup_c *m_pInteriorGroup;
    bool8 m_isSetup;
    InteriorInfo_t *m_pInteriorInfo;
    Interior_c *m_pInterior;
public:
    CTaskInteriorShopKeeper(InteriorGroup_c *, bool8);
    virtual ~CTaskInteriorShopKeeper();  // vtable 0
    virtual CTask *Clone() const;  // vtable 2
    virtual int GetTaskType() const;  // vtable 5
    virtual CTask *CreateNextSubTask(CPed *pPed);  // vtable 10
    virtual CTask *CreateFirstSubTask(CPed *pPed);  // vtable 11
    virtual CTask *ControlSubTask(CPed *pPed);  // vtable 12
};
