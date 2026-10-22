// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Maths/Vector.h"
#include "color.h"
#include "../../RWMBR/SDK/os/mbr/ostypes.h"
#include "../../RWMBR/SDK/src/batextur.h"

// defined in clouds.cpp; that this header declares them is unconfirmed
extern RwTexture *gpCloudTex[2];
extern RwTexture *gpMoonMask;

class CClouds
{
public:
    static float CloudRotation;
    static UInt32 IndividualRotation;
    static CRGBA ms_colourTop;
    static CRGBA ms_colourBottom;
    static float ms_horizonZ;
    static float ms_cameraRoll;
    static float ms_HorizonTilt;
    static float m_fFrothIntensity;
    static CVector m_FrothCoors;
    static void Init();
    static void Shutdown();
    static void Update();
    static void Render();
    static void SetUpOneSkyPoly(CVector Coors1, CVector Coors2, CVector Coors3, CVector Coors4, UInt8 R_1and2,
                                UInt8 G_1and2, UInt8 B_1and2, UInt8 R_3and4, UInt8 G_3and4, UInt8 B_3and4);
    static void RenderSkyPolys();
    static void RenderBottomFromHeight();
    static float m_fVolumetricCloudDensity;
    static Int32 m_VolumetricCloudsUsedNum;
    static bool m_bVolumetricCloudHeightSwitch;
    static float m_fVolumetricCloudMaxDistance;
    static float m_fVolumetricCloudWindMoveFactor;
    struct volumeClouds
    {
        bool bUsed[180];
        bool bJustCreated[180];
        CVector pos[180];
        CVector size[180];
        Int32 alpha[180];
        RwTexture *pTexture[1];
        CVector quadNormal[3];
        RwReal modelX[18];
        RwReal modelY[18];
        RwReal modelZ[18];
        RwReal modelU[18];
        RwReal modelV[18];
    };
    static CClouds::volumeClouds ms_vc;
    static void VolumetricCloudsInit();
    static Int32 VolumetricClouds_GetFirstFreeSlot();
    static void VolumetricClouds_Delete(Int32 id);
    static Int32 VolumetricClouds_Create(CVector *pPos);
    static float VolumetricCloudsGetMaxDistance();
    static void VolumetricCloudsRender();
    struct movingFog
    {
        bool bUsed[50];
        CVector pos[50];
        RwReal fSize[50];
        float fAlpha[50];
        float fAlphaMax[50];
        CVector windVector;
        float fSpeedFactor[50];
        RwReal modelU[6];
        RwReal modelV[6];
        Int32 quadVT[6];
    };
    static CClouds::movingFog ms_mf;
    static void MovingFogInit();
    static float MovingFog_GetFXIntensity();
    static CVector MovingFog_GetWind();
    static Int32 MovingFog_GetFirstFreeSlot();
    static void MovingFog_Delete(Int32 id);
    static void MovingFog_Create(CVector *pPos);
    static void MovingFog_Update();
    static void MovingFogRender();
};
