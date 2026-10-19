#pragma once

#include "../Core/Endianness.h"
#include "../Core/dma.h"
#include "BaseModelInfo.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"
#include "../../RWMBR/SDK/src/plcore/batype.h"
#include "../../RWMBR/SDK/world/baclump.h"

class CAtomicModelInfo;
class CDamageAtomicModelInfo;

class CAtomicModelInfo : public CBaseModelInfo
{
public:
    CAtomicModelInfo();
    virtual CAtomicModelInfo *AsAtomicModelInfoPtr();  // vtable 2
    virtual void Init();  // vtable 7
    virtual RwObject *CreateInstance();  // vtable 11
    virtual RwObject *CreateInstance(RwMatrix *pMatrix);  // vtable 12
    virtual void DeleteRwObject();  // vtable 9
    virtual uint8 GetModelType();  // vtable 5
    virtual int32 GetRwModelType();  // vtable 10
    virtual void SetAtomic(RpAtomic *pAtomic);  // vtable 16
    RpAtomic *GetAtomic();
    RpAtomic *GetAtomicFromDistance(float dist);
    uint32 GetWetRoadReflection() const;
    void SetWetRoadReflection(uint32 useWetRoadReflection);
    uint32 GetIsCodeGlass() const;
    void SetIsCodeGlass(uint32 isGeneric);
    uint32 GetIsArtistGlass() const;
    void SetIsArtistGlass(uint32 isGeneric);
    uint32 GetIsPlantFriendly() const;
    void SetIsPlantFriendly(uint32 isPFriendly);
    uint32 GetIsTag() const;
    void SetIsTag(uint32 isGeneric);
    uint32 GetIsGarageDoor() const;
    void SetIsGarageDoor(uint32 isGarageDoor);
    uint32 GetIsTree() const;
    void SetIsTree(uint32 isGeneric);
    uint32 GetIsPalmTree() const;
    void SetIsPalmTree(uint32 isGeneric);
    uint32 GetDontCollideWithFlyer() const;
    void SetDontCollideWithFlyer(uint32 isGeneric);
    uint32 GetIsAnyTree() const;
    uint32 GetIsCrane() const;
    void SetIsCrane(uint32);
    uint32 GetIsDisplayInWetOnly() const;
    void SetIsDisplayInWetOnly(uint32 isDisplayWet);
    uint32 GetDoesNotProvideCover() const;
    void SetDoesNotProvideCover(uint32 Arg);
    uint32 GetIsUpgrade() const;
    uint32 GetIsReplacementUpgrade() const;
    uint32 GetUpgradeId() const;
    void SetupVehicleUpgradeFlags(const char *pName);
};

class CDamageAtomicModelInfo : public CAtomicModelInfo
{
protected:
    RpAtomic *m_pDamageAtomic;
    static bool m_bCreateDamagedVersion;
public:
    CDamageAtomicModelInfo();
    virtual CDamageAtomicModelInfo *AsDamageAtomicModelInfoPtr();  // vtable 3
    virtual void Init();  // vtable 7
    void SetDamagedAtomic(RpAtomic *pAtomic);
    RpAtomic *GetDamagedAtomic();
    virtual RwObject *CreateInstance();  // vtable 11
    virtual RwObject *CreateInstance(RwMatrix *pMatrix);  // vtable 12
    virtual void DeleteRwObject();  // vtable 9
    static void SetCreateDamagedVersion(bool bDamaged);
};
