#pragma once

#include "../Core/dma.h"

template <typename T> class CLink
{
public:
    void Insert(CLink<T> *pLink);
    void Remove();
    CLink<T> *GetPrevious() const;
    CLink<T> *GetNext() const;
    T item;
private:
    CLink<T> *m_pPrev;
    CLink<T> *m_pNext;
};

template <typename T> class CLinkList
{
public:
    CLinkList();
    void Init(int32 size);
    void Shutdown();
    void Clear();
    CLink<T> *Insert(const T &item);
    CLink<T> *InsertSorted(const T &item);
    void Remove(CLink<T> *pLink);
    CLink<T> *GetFirst();
    CLink<T> *GetLast();
    int32 GetNumFree();
    int32 GetNumUsed();
private:
    CLink<T> m_firstLink;
    CLink<T> m_lastLink;
    CLink<T> m_firstFreeLink;
    CLink<T> m_lastFreeLink;
    CLink<T> *m_pStore;
};
