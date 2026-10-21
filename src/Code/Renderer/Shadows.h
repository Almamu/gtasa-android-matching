// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "../../OSWrapper/arch64define.h"
#include "../../RWMBR/SDK/src/batextur.h"

class CEntity;
class CPhysical;
class CRealTimeShadow;

class CShadows
{
public:
    static bool StoreRealTimeShadow(CPhysical *pPhysical, float ShadowDisplacementX, float ShadowDisplacementY,
                                    float ShadowFrontX, float ShadowFrontY, float ShadowSideX, float ShadowSideY);
    static bool StoreStaticShadow(u_native ID, UInt8 Type, RwTexture *pTexture, CVector *pCoors, float ForwardX,
                                  float ForwardY, float SideX, float SideY, Int16 Brightness, UInt8 Red, UInt8 Green,
                                  UInt8 Blue, float ShadowDepth, float TextureScale, float MaxDist, bool bFromTree,
                                  float Margin);
    static void AddPermanentShadow(UInt8 Type, RwTexture *pTexture, CVector *pCoors, float ForwardX, float ForwardY,
                                   float SideX, float SideY, Int16 Brightness, UInt8 Red, UInt8 Green, UInt8 Blue,
                                   float ShadowDepth, UInt32 Duration, float TextureScale);
    static void StoreShadowToBeRendered(UInt8 Type, RwTexture *pTexture, CVector *pCoors, float ForwardX,
                                        float ForwardY, float SideX, float SideY, Int16 Brightness, UInt8 Red,
                                        UInt8 Green, UInt8 Blue, float ShadowDepth, bool OnWater, float TextureScale,
                                        CRealTimeShadow *pRealTimeShadow, bool bIsPlayer);
    static void StoreShadowForPedObject(CEntity *pPed, float ShadowDisplacementX, float ShadowDisplacementY,
                                        float ShadowFrontX, float ShadowFrontY, float ShadowSideX, float ShadowSideY);
};

extern RwTexture *gpShadowPedTex;
extern RwTexture *gpShadowHeliTex;
extern RwTexture *gpShadowExplosionTex;
extern RwTexture *gpBloodPoolTex;
