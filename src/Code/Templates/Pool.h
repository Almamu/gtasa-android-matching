#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"

template <typename T, typename S> class CPool
{
public:
    typedef T ReturnType;
    typedef uint8 StorageType[sizeof(S)];
protected:
    StorageType *m_aStorage;
    uint8 *m_aFlags;
    int32 m_nSize;
    int32 m_nFreeIndex;
    bool m_bOwnsArrays;
    bool m_bDealWithNoMemory;
public:
    CPool(const char *);
    CPool(int32, const char *);
    CPool(int32, ReturnType *, uint8 *, const char *);
    ~CPool();
    void SavePool();
    void LoadPool();
    static int32 GetStorageSize();
    int32 GetSize();
    int32 GetFreeIndex();
    int32 GetNoOfUsedSpaces();
    int32 GetNoOfFreeSpaces();
    void Init(int32, ReturnType *, uint8 *);
    void Flush();
    void Empty();
    T *New();
    T *New(int32 index);
    void Delete(T *pT);
    T *GetAt(int32 index);
    void SetNotFreeAt(int32 index);
    int32 GetIndex(T *pT);
    int32 GetJustIndex(T *);
    int32 GetJustIndex_NoFreeAssert(T *pT);
    void SetFlagsValue(Int32, UInt8);
    void StoreInMem(UInt8 **, UInt8 **);
    void CopyBackFromMem(UInt8 **, UInt8 **);
    void RemoveTempMem(UInt8 **, UInt8 **);
    T *GetSlot(int32 index);
    bool GetIsFree(int32 index);
    int32 GetReference(int32 index);
    UInt8 GetFlags(int32);
    bool IsValidPtr(T *pPtr);
    void SetCanDealWithNoMemory(bool b);
protected:
    void SetIsFree(int32 index, bool bIsFree);
    void SetReference(int32 index, int32 nReference);
};
