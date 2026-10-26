// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../../RWMBR/SDK/driver/mbr/drvmodel.h"
#include "../../RWMBR/SDK/os/mbr/ostypes.h"
#include "../../RWMBR/SDK/src/baraster.h"
#include "../../RWMBR/SDK/src/plcore/baimmedi.h"
#include "../../RWMBR/SDK/src/plcore/bacolor.h"

class CPostEffects
{
public:
    static RwRGBAReal m_fInfraredVisionHeatObjectCol;
    static bool m_bHeatHazeFX;
    static bool m_bSavePhotoFromScript;
    static bool m_waterEnable;
    static void ScriptResetForEffects();
    static void EffectsOff() { ScriptResetForEffects(); }
    static Int32 m_HeatHazeFXHourOfDayStart;
    static Int32 m_HeatHazeFXHourOfDayEnd;
    static float m_fHeatHazeFXFadeSpeed;
    static float m_fHeatHazeFXInsideBuildingFadeSpeed;
    static float m_fWaterFXStartUnderWaterness;
    static void ImmediateModeRenderStatesStore();
    static void ImmediateModeRenderStatesSet();
    static void ImmediateModeRenderStatesReStore();
    static void ScriptNightVisionSwitch(bool n);
    static void ScriptInfraredVisionSwitch(bool n);
    static void ScriptHeatHazeFXSwitch(bool n);
    static void ScriptDarknessFilterSwitch(bool n, Int32 alpha);
    static float GetWaterFXStartUnderWaterness() { return m_fWaterFXStartUnderWaterness; }

    struct imf
    {
        RwReal screenZ;
        RwReal recipCameraZ;
        RwRaster *pRasterDrawBuffer;
        Int32 sizeDrawBufferX;
        Int32 sizeDrawBufferY;
        RwReal fFrontBufferU1;
        RwReal fFrontBufferV1;
        RwReal fFrontBufferU2;
        RwReal fFrontBufferV2;
        RwIm2DVertex triangle[3];
        RwReal uMinTri;
        RwReal uMaxTri;
        RwReal vMinTri;
        RwReal vMaxTri;
        RwIm2DVertex quad[6];
        RwBlendFunction blendSrc;
        RwBlendFunction blendDst;
        RwBool bFog;
        RwCullMode cullMode;
        RwBool bZTest;
        RwBool bZWrite;
        RwShadeMode shadeMode;
        RwBool bVertexAlpha;
        RwTextureAddressMode textureAddress;
        RwTextureFilterMode textureFilter;
    };
    static void Save();
    static void Load();
    static bool IsVisionFXActive();
    static void NightVisionSetLights();
    static void InfraredVisionSetLightsForDefaultObjects();
    static void FilterFX_StoreAndSetDayNightBalance();
    static void FilterFX_RestoreDayNightBalance();
    static bool m_bNightVision;
    static bool m_bInfraredVision;
};
