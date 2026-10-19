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

class CClumpModelInfo : public CBaseModelInfo
{
protected:
    u_native m_animFileIndex;
public:
    CClumpModelInfo();
    virtual void Init();  // vtable 7
    virtual void Shutdown();  // vtable 8
    virtual CBoundingBox &GetBoundingBox();  // vtable 16
    virtual uint8 GetModelType();  // vtable 5
    virtual int32 GetRwModelType();  // vtable 10
    virtual RwObject *CreateInstance();  // vtable 11
    virtual RwObject *CreateInstance(RwMatrix *pMatrix);  // vtable 12
    virtual void DeleteRwObject();  // vtable 9
    virtual void SetClump(RpClump *pClump);  // vtable 17
    RpClump *GetClump();
    virtual void SetAnimFile(const char *pName);  // vtable 13
    virtual void ConvertAnimFileIndex();  // vtable 14
    virtual u_native GetAnimFileIndex();  // vtable 15
    uint32 GetIsAnimated() const;
    void SetIsAnimated(uint32 bIsAnimated);
    uint32 GetHasComplexHierarchy() const;
    void SetHasComplexHierarchy(uint32 bIsComplex);
    uint32 GetIsDoor() const;
    void SetIsDoor(uint32 isDoor);
    uint32 GetWasCollisionStreamedWithModel();
    void SetCollisionWasStreamedWithModel(uint32 coll);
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
