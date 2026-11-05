#pragma once

#include <stddef.h>
#include "../Core/Endianness.h"
#include "../Core/dma.h"

class COctTree
{
    // name ours, not the original's (unconfirmed): one child per combination of the three RGB bits
    enum
    {
        NUM_CHILDREN = 8
    };

    // Name ours, not the original's (unconfirmed): each UInt8 RGB channel supplies one bit per level.
    enum
    {
        COLOUR_BITS = 8
    };

    Int32 cc;
    bool leaf;
    int16 nextIndex[NUM_CHILDREN];
    UInt32 red;
    UInt32 green;
    UInt32 blue;

protected:
    static Int32 ms_level;
    static bool ms_bFailed;

public:
    COctTree();
    ~COctTree();
    static void *operator new(size_t nSize);
    static void operator delete(void *pMem);
    Int32 ColourCount();
    Int32 NoOfChildren();
    virtual bool InsertTree(UInt8 r, UInt8 g, UInt8 b);
    void empty();
    void RemoveChildren();
    void ReduceTree();
    void Chop()
    {
        leaf = true;
        RemoveChildren();
    }
    virtual void FillPalette(UInt8 *pPalette);
    int32 FindNearestColour(UInt8 r, UInt8 g, UInt8 b);
    static void InitPool(void *pMem, int32 size);
    static void ShutdownPool();
};

class COctTreeBase : public COctTree
{
    Int32 noOfColsLeft;
    int32 includeAlpha;

public:
    COctTreeBase();
    void Init(int32 numColours);
    void IncludeAlpha() { includeAlpha = true; }
    virtual bool InsertTree(UInt8 r, UInt8 g, UInt8 b);
    bool Insert(UInt8 r, UInt8 g, UInt8 b);
    virtual void FillPalette(UInt8 *pPalette);
    void ReduceBranches(Int32 num);
};
