#pragma once

#include "Endianness.h"
#include "Placeable.h"
#include "dma.h"
#include "../Templates/LinkList.h"
#include "../../OSWrapper/arch64define.h"
#include "../../RWMBR/SDK/src/plcore/bamatrix.h"
#include "../../RWMBR/SDK/src/plcore/batype.h"

class C2dEffect;
class CColModel;
class CEntity;
class CPhysical;
class CRect;
class CReference;
class CVector;

typedef const float TweakFloat;

typedef const uint32 TweakUInt32;

typedef const int32 TweakInt32;

class CEntity : public CPlaceable
{
public:
    RwObject *m_pRwObject;
    struct CFlags
    {
        uint32 bUsesCollision : 1;
        uint32 bCollisionProcessed : 1;
        uint32 bIsStatic : 1;
        uint32 bHasContacted : 1;
        uint32 bIsStuck : 1;
        uint32 bIsInSafePosition : 1;
        uint32 bWasPostponed : 1;
        uint32 bIsVisible : 1;
        uint32 bIsBIGBuilding : 1;
        uint32 bRenderDamaged : 1;
        uint32 bStreamingDontDelete : 1;
        uint32 bRemoveFromWorld : 1;
        uint32 bHasHitWall : 1;
        uint32 bImBeingRendered : 1;
        uint32 bDrawLast : 1;
        uint32 bDistanceFade : 1;
        uint32 bDontCastShadowsOn : 1;
        uint32 bOffscreen : 1;
        uint32 bIsStaticWaitingForCollision : 1;
        uint32 bDontStream : 1;
        uint32 bUnderwater : 1;
        uint32 bHasPreRenderEffects : 1;
        uint32 bIsTempBuilding : 1;
        uint32 bDontUpdateHierarchy : 1;
        uint32 bHasRoadsignText : 1;
        uint32 bDisplayedSuperLowLOD : 1;
        uint32 bIsProcObject : 1;
        uint32 bBackfaceCulled : 1;
        uint32 bLightObject : 1;
        uint32 bUnimportantStream : 1;
        uint32 bTunnel : 1;
        uint32 bTunnelTransition : 1;
        uint32 bdummy;
    };
    CEntity::CFlags m_nFlags;
    uint16 RandomSeed;
    int16 m_nModelIndex;
    CReference *pReferences;
protected:
    CLink<CEntity *> *m_pLastRenderedLink;
    uint16 m_nScanCode;
    uint8 m_iplIndex;
    uint8 m_areaCode;
    CEntity *m_pLod;
    uint8 numLodChildren;
    int8 numLodChildrenRendered;
public:
    struct CEntityInfo
    {
        uint8 nType : 3;
        uint8 nStatus : 5;
    };
protected:
    CEntity::CEntityInfo m_info;
public:
    CEntity();
    virtual ~CEntity();  // vtable 0
    virtual void Add();  // vtable 2
    virtual void Add(const CRect &unclippedRect);  // vtable 3
    virtual void Remove();  // vtable 4
    void SetTypeBuilding();
    void SetTypeVehicle();
    void SetTypePed();
    void SetTypeObject();
    void SetTypeDummy();
    bool GetIsTypeBuilding() const;
    bool GetIsTypeVehicle() const;
    bool GetIsTypePed() const;
    bool GetIsTypeObject() const;
    bool GetIsTypeDummy() const;
    bool GetIsPhysical() const;
    void SetType(int32 nType);
    int32 GetType() const;
    void SetStatus(int32 nStatus);
    int32 GetStatus() const;
    bool TreatAsPlayerForCollisions();
    void SetUsesCollision(bool bUsesCollision);
    bool GetUsesCollision() const;
    void SetCollisionProcessed(bool bCollisionProcessed);
    bool GetCollisionProcessed() const;
    virtual void SetIsStatic(bool bIsStatic);  // vtable 5
    bool GetIsStatic() const;
    void SetHasContacted(bool bHasContacted);
    bool GetHasContacted() const;
    void SetIsStuck(bool bIsStuck);
    bool GetIsStuck() const;
    void SetIsInSafePosition(bool bIsInSafePosition);
    bool GetIsInSafePosition() const;
    void SetWasPostponed(bool bWasPostponed);
    bool GetWasPostponed() const;
    void SetIsVisible(bool bIsVisible);
    bool GetIsVisible() const;
    void SetHasHitWall(bool bHitWall);
    bool GetHasHitWall() const;
    void SetIsBackfaceCulled(bool bBackfaceCulled);
    bool GetIsBackfaceCulled() const;
    void SetIsUnimportantStream(bool bUnimportantStream);
    void SetScanCode(uint16 nScanCode);
    uint16 GetScanCode() const;
    void SetAreaCode(uint8 areaCode);
    uint8 GetAreaCode() const;
    void SetIplIndex(uint8 index);
    uint8 GetIplIndex();
    virtual void SetModelIndex(uint32 index);  // vtable 6
    virtual void SetModelIndexNoCreate(uint32 index);  // vtable 7
    uint32 GetModelIndex() const;
    RwObject *GetRwObject() const;
    virtual void CreateRwObject();  // vtable 8
    void AttachToRwObject(RwObject *pObj, bool bUpdateMatrix);
    void DetachFromRwObject();
    virtual void DeleteRwObject();  // vtable 9
    RwMatrix *GetRwMatrix();
    void UpdateRwMatrix();
    CVector GetBoundCentre() const;
    void GetBoundCentre(CVector &centre) const;
    float GetBoundRadius() const;
    virtual CRect GetBoundRect() const;  // vtable 10
    CColModel &GetColModel();
    bool GetIsTouching(CEntity *pEntity) const;
    bool GetIsTouching(const CVector &centre, float radius) const;
    bool GetIsOnScreen();
    bool GetIsBoundingBoxOnScreen();
    bool IsEntityOccluded();
    bool IsInCurrentArea();
    bool IsInArea(int32 area);
    bool IsVisible();
    bool IsVisibleComplex();
    virtual void ProcessControl();  // vtable 11
    virtual void ProcessCollision();  // vtable 12
    virtual void ProcessShift();  // vtable 13
    virtual bool TestCollision(bool bApplySpeed);  // vtable 14
    virtual void Teleport(CVector NewCoors, Bool8 bClearOrientation);  // vtable 15
    virtual void SpecialEntityPreCollisionStuff(CPhysical *pPhysical, bool bDoingShift, bool &bSkipTestEntirely, bool &bSkipCol, bool &bForceBuildingCol, bool &bForceSoftCol);  // vtable 16
    virtual uint8 SpecialEntityCalcCollisionSteps(bool &bDoPreCheckAtFullSpeed, bool &bDoPreCheckAtHalfSpeed);  // vtable 17
    void UpdateRwFrame();
    void UpdateRpHAnim();
    bool HasPreRenderEffects();
    bool DoesNotCollideWithFlyers();
    virtual void PreRender();  // vtable 18
    virtual void Render();  // vtable 19
    void UpdateAnim();
    void BuildWindSockMatrix();
    bool LivesInThisNonOverlapSector(Int32 x, Int32 y);
    float GetDistanceFromCentreOfMassToBaseOfModel();
    void ProcessLightsForEntity();
    void RemoveEscalatorsForEntity();
    virtual bool SetupLighting();  // vtable 20
    virtual void RemoveLighting(bool reset);  // vtable 21
    void SetupBigBuilding();
    void RegisterReference(CEntity **ppAddress);
    void CleanUpOldReference(CEntity **ppAddress);
    void ResolveReferences();
    void PruneReferences();
    void ModifyMatrixForTreeInWind();
    void ModifyMatrixForBannerInWind();
    void ModifyMatrixForCrane();
    void PreRenderForGlassWindow();
    virtual void FlagToDestroyWhenNextProcessed();  // vtable 22
    void SetRwObjectAlpha(int32 nAlpha);
    void CreateEffects();
    void DestroyEffects();
    void RenderEffects();
    void SetLodIndex(u_native index);
    u_native GetLodIndex();
    void SetLod(CEntity *pEntity);
    CEntity *GetLod();
    void AddLodChild();
    void RemoveLodChild();
    int32 GetNumLodChildren();
    void AddLodChildRendered();
    void ResetLodRenderedCounter();
    bool HasLodChildBeenRendered();
    int32 GetNumLodChildrenRendered();
    void SetLodChildCannotRender();
    bool CanLodChildRender();
    CVector FindTriggerPointCoors(Int32 ArgIndex);
    void CalculateBBProjection(CVector *pPoint1, CVector *pPoint2, CVector *pPoint3, CVector *pPoint4);
    C2dEffect *GetRandom2dEffect(int32 effectType, bool8 mustBeFree);
};
