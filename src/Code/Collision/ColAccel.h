// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Buildings/IplStore.h"
#include "ColModel.h"
#include "ColStore.h"
#include "../Core/Endianness.h"
#include "../Maths/Rect.h"

class CEntity;

struct CColAccelItem
{
    CBoundingBox m_bounds;
    int32 m_iModelIndex;
    uint16 m_level : 8;
    uint16 m_hasCollisionVols : 8;
};

struct CIplAccelItem
{
    int32 m_iIndex;
    int32 m_iLodIndex;
    int32 m_iModelIndex;
    int32 m_iLodModelIndex;
    int32 m_iActions;
};

struct CColDefAccelItem
{
    CRect bb;
    int16 firstModel;
    int16 lastModel;
    bool inMemoryAlways;
    bool interior;
};

class CColAccel
{
public:
    enum CacheState
    {
        STATE_NONE,
        STATE_SAVING,
        STATE_LOADING,
    };
protected:
    static CColAccel::CacheState m_iCacheState;
    static char *mp_cCacheName;
    static CColAccelItem *mp_caccColItems;
    static int32 m_iNumColItems;
    static int32 m_iCachingColSize;
    static CIplAccelItem *mp_caccIPLItems;
    static int32 m_iNumIPLItems;
    static int32 m_iCachingIPLSize;
    static int32 *m_iSectionSize;
    static int32 m_iNumSections;
    static IplDef *m_iplDefs;
    static CColDefAccelItem *m_colBounds;
    static int32 m_iNumColBounds;
public:
    static bool isCacheLoading();
    static void startCache();
    static void endCache();
    static void cacheLoadCol();
    static void addCacheCol(int32 iModelIndex, const CColModel &r_colModel);
    static void cacheIPLSection(CEntity **ppListIn, int32 iListSize);
    static void addIPLEntity(CEntity **ppListIn, int32 iListSize, int32 iEntityIndex);
    static void setIplDef(int32 index, IplDef rect);
    static IplDef getIplDef(int32 index);
    static void addColDef(ColDef colDef);
    static void getColDef(ColDef &colDef);
};
