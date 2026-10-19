#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "../../OSWrapper/arch64define.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"
#include "../../RWMBR/SDK/src/plcore/batype.h"

class C2dEffect;
class CAtomicModelInfo;
class CBoundingBox;
class CColModel;
class CDamageAtomicModelInfo;
class CLodAtomicModelInfo;
class CTimeInfo;

enum ModelInfoType
{
    MI_TYPE_NONE,
    MI_TYPE_ATOMIC,
    MI_TYPE_MLO,
    MI_TYPE_TIME,
    MI_TYPE_WEAPON,
    MI_TYPE_CLUMP,
    MI_TYPE_VEHICLE,
    MI_TYPE_PED,
    MI_TYPE_LOD,
    MI_TYPE_XTRACOMPS,
};

class CBaseModelInfo
{
protected:
    uint32 m_hashKey;
    char m_modelName[21];
    int16 m_numRefs;
    int16 m_txdIndex;
    uint8 m_alpha;
    uint8 m_num2dEffects;
    int16 m_n2dEffects;
    int16 m_dynamicIndex;
    uint16 m_flags;
    CColModel *m_pColModel;
    float m_lodDistance;
    RwObject *m_pRwObject;
public:
    CBaseModelInfo();
    virtual ~CBaseModelInfo();  // vtable 0
    virtual CAtomicModelInfo *AsAtomicModelInfoPtr();  // vtable 2
    virtual CDamageAtomicModelInfo *AsDamageAtomicModelInfoPtr();  // vtable 3
    virtual CLodAtomicModelInfo *AsLodAtomicModelInfoPtr();  // vtable 4
    virtual uint8 GetModelType() = 0;  // vtable 5
    void SetModelName(const char *pName);
    uint32 GetHashKey();
    const char *GetModelName();
    float GetLodDistance();
    float GetLodDistanceUnscaled();
    void SetLodDistance(float dist);
    bool IsVisibleFromDistance(float dist);
    void SetAlpha(uint8 alpha);
    uint8 GetAlpha();
    void IncreaseAlpha();
    uint16 GetFlags();
    uint32 GetHasBeenPreRendered();
    void SetHasBeenPreRendered(uint32 preRender);
    uint32 GetDrawLast();
    void SetDrawLast(uint32 drawLast);
    uint32 GetDrawAdditive();
    void SetDrawAdditive(uint32 additive);
    uint32 GetDontWriteZBuffer();
    void SetDontWriteZBuffer(uint32 dontWrite);
    uint32 GetDontCastShadowsOn();
    void SetDontCastShadowsOn(uint32 dontWrite);
    uint32 GetIsLod();
    void SetIsLod(uint32 lod);
    uint32 GetIsBackFaceCulled();
    void SetIsBackFaceCulled(uint32 coll);
    uint32 GetOwnsColModel();
    void SetOwnsColModel(uint32 coll);
    bool HasColModel();
    bool DoesItOwnTheColModel();
    CColModel &GetColModel() { return *m_pColModel; }
    CBoundingBox &GetBoundingBox();
    void SetColModel(CColModel *pColModel, bool bOwnColModel);
    void DeleteCollisionModel();
    bool IsDynamic();
    int32 GetDynamicIndex();
    void SetDynamicIndex(int32 index);
    int32 GetNum2dEffects();
    C2dEffect *Get2dEffect(int32 i);
    void Add2dEffect(C2dEffect *pEffect);
    void Init2dEffects();
    void AddRef();
    void RemoveRef();
    int32 GetNumRefs();
    void SetTexDictionary(const char *pName, const char *dbName);
    int32 GetTexDictionary();
    void ClearTexDictionary();
    void AddTexDictionaryRef();
    void RemoveTexDictionaryRef();
    virtual CTimeInfo *GetTimeInfo();  // vtable 6
    virtual void Init();  // vtable 7
    virtual void Shutdown();  // vtable 8
    virtual void DeleteRwObject() = 0;  // vtable 9
    virtual int32 GetRwModelType() = 0;  // vtable 10
    virtual RwObject *CreateInstance() = 0;  // vtable 11
    virtual RwObject *CreateInstance(RwMatrix *) = 0;  // vtable 12
    RwObject *GetRwObject();
    virtual void SetAnimFile(const char *pName);  // vtable 13
    virtual void ConvertAnimFileIndex();  // vtable 14
    virtual u_native GetAnimFileIndex();  // vtable 15
};
