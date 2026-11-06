#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "BaseModelInfo.h"
#include "../../OSWrapper/arch64define.h"
#include "../../RWMBR/SDK/src/baframe.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"
#include "../../RWMBR/SDK/src/plcore/batype.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CBoundingBox;

typedef struct
{
    char *pName;
    int32 hierId;
    uint32 flags;
} RwObjectNameIdAssocation;

typedef struct
{
    const char *pName;
    RwObject *pObject;
} RwObjectNameAssoc;

typedef struct
{
    int32 id;
    RwObject *pObject;
} RwObjectIdAssoc;

// CBaseModelInfo::m_flags above the base bits, for clumps: not in the DWARF; values from SetClumpModelInfoFlags,
// CFileLoader::LoadAnimatedClumpObject, CClothesBuilder::RequestGeometry and ClumpCollisionStreamRead
#define MI_CLUMP_IS_ANIMATED 0x100
#define MI_CLUMP_HAS_COMPLEX_HIERARCHY 0x200
#define MI_CLUMP_IS_DOOR 0x400
#define MI_CLUMP_COLLISION_STREAMED_WITH_MODEL 0x800

class CClumpModelInfo : public CBaseModelInfo
{
protected:
    u_native m_animFileIndex;
public:
    CClumpModelInfo() {}
    virtual void Init();  // vtable 7
    virtual void Shutdown();  // vtable 8
    virtual CBoundingBox &GetBoundingBox() { return GetColModel(); }  // vtable 16
    virtual uint8 GetModelType() { return MI_TYPE_CLUMP; }  // vtable 5
    virtual int32 GetRwModelType() { return rpCLUMP; }  // vtable 10
    virtual RwObject *CreateInstance();  // vtable 11
    virtual RwObject *CreateInstance(RwMatrix *pMatrix);  // vtable 12
    virtual void DeleteRwObject();  // vtable 9
    virtual void SetClump(RpClump *pClump);  // vtable 17
    RpClump *GetClump() { return (RpClump *)m_pRwObject; }
    virtual void SetAnimFile(const char *pName);  // vtable 13
    virtual void ConvertAnimFileIndex();  // vtable 14
    virtual u_native GetAnimFileIndex() { return m_animFileIndex; }  // vtable 15
    uint32 GetIsAnimated() const { return m_flags & MI_CLUMP_IS_ANIMATED; }
    void SetIsAnimated(uint32 bIsAnimated)
    {
        if (bIsAnimated)
            m_flags |= MI_CLUMP_IS_ANIMATED;
        else
            m_flags &= ~MI_CLUMP_IS_ANIMATED;
    }
    uint32 GetHasComplexHierarchy() const { return m_flags & MI_CLUMP_HAS_COMPLEX_HIERARCHY; }
    void SetHasComplexHierarchy(uint32 bIsComplex)
    {
        if (bIsComplex)
            m_flags |= MI_CLUMP_HAS_COMPLEX_HIERARCHY;
        else
            m_flags &= ~MI_CLUMP_HAS_COMPLEX_HIERARCHY;
    }
    uint32 GetIsDoor() const { return m_flags & MI_CLUMP_IS_DOOR; }
    void SetIsDoor(uint32 isDoor)
    {
        if (isDoor)
            m_flags |= MI_CLUMP_IS_DOOR;
        else
            m_flags &= ~MI_CLUMP_IS_DOOR;
    }
    uint32 GetWasCollisionStreamedWithModel() { return m_flags & MI_CLUMP_COLLISION_STREAMED_WITH_MODEL; }
    void SetCollisionWasStreamedWithModel(uint32 coll)
    {
        if (coll)
            m_flags |= MI_CLUMP_COLLISION_STREAMED_WITH_MODEL;
        else
            m_flags &= ~MI_CLUMP_COLLISION_STREAMED_WITH_MODEL;
    }
    static RwFrame *GetFrameFromId(RpClump *pClump, int32 id);
    static RwFrame *GetFrameFromName(RpClump *pClump, const char *pName);
    static void FillFrameArray(RpClump *pClump, RwFrame **ppFrame);
    static RpAtomic *SetAtomicRendererCB(RpAtomic *pAtomic, void *pData);
protected:
    void SetFrameIds(RwObjectNameIdAssocation *pAssocArray);
    static RwFrame *FindFrameFromNameCB(RwFrame *pFrame, void *pData);
    static RwFrame *FindFrameFromNameWithoutIdCB(RwFrame *pFrame, void *pData);
    static RwFrame *FindFrameFromIdCB(RwFrame *pFrame, void *pData);
    static RwFrame *FillFrameArrayCB(RwFrame *pFrame, void *pData);
};
