#pragma once

#include <stddef.h>
#include "dma.h"

class CPtrListDoubleLink;
class CPtrListSingleLink;
class CPtrNode;
class CPtrNodeDoubleLink;
class CPtrNodeSingleLink;

class CPtrNode
{
protected:
    void *m_pVoid;
    CPtrNode *m_pNext;
    CPtrNode();
    CPtrNode(void *);
public:
    void *GetPtr() const;
    CPtrNode *GetNextPtr();
};

class CPtrNodeSingleLink : public CPtrNode
{
public:
    CPtrNodeSingleLink(void *);
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
    void Add(CPtrListSingleLink &list);
    void Remove(CPtrListSingleLink &list);
    void Remove(CPtrListSingleLink &list, CPtrNodeSingleLink *pPrev);
};

class CPtrNodeDoubleLink : public CPtrNode
{
protected:
    CPtrNodeDoubleLink *m_pPrevious;
public:
    CPtrNodeDoubleLink(void *);
    static void *operator new(size_t nSize);
    static void operator delete(void *pVoid);
    const CPtrNode *GetPreviousPtr() const;
    void Add(CPtrListDoubleLink &list);
    void Remove(CPtrListDoubleLink &list);
};

class CPtrList
{
protected:
    CPtrNode *m_pHead;
    CPtrList();
public:
    CPtrNode *GetHeadPtr();
    Int32 CountElements();
    bool IsMemberOfList(void *pMember);
};

class CPtrListSingleLink : public CPtrList
{
public:
    ~CPtrListSingleLink();
    void Flush();
    CPtrNodeSingleLink *GetHeadPtr();
    void SetHeadPtr(CPtrNodeSingleLink *);
    CPtrNodeSingleLink *Add(void *pPtr);
    void Remove(void *pPtr);
};

class CPtrListDoubleLink : public CPtrList
{
public:
    ~CPtrListDoubleLink();
    void Flush();
    CPtrNodeDoubleLink *GetHeadPtr();
    void SetHeadPtr(CPtrNodeDoubleLink *);
    CPtrNodeDoubleLink *Add(void *pPtr);
    void Remove(void *pPtr);
};
