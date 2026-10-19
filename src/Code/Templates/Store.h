#pragma once

#include "../Core/dma.h"

template <typename T, int SIZE> class CStore
{
public:
    CStore();
    void Init();
    T *GetNextItem();
    T &operator[](int32);
    int32 GetItemsUsed();
    void SetItemsUsed(int32 num);
    void ForAllItemsUsed(void (T::*func)(T *));
    void ForAllItems(void (T::*)(T *));
    T *FirstElement();
private:
    int32 m_nextItem;
    T m_storeArray[SIZE];
};
