#pragma once

#include "../Core/dma.h"
#include "../../RWMBR/SDK/src/batextur.h"
#include "../../RWMBR/SDK/world/baclump.h"
#include "../../RWMBR/SDK/world/bamateri.h"

// The plate designs (plateback1-3), by the region whose plates they are. Names ours, not the original's (unconfirmed)
enum
{
    CARPLATE_DESIGN_SF,
    CARPLATE_DESIGN_VEGAS,
    CARPLATE_DESIGN_LA,
    NUM_CARPLATE_DESIGNS,

    CARPLATE_DESIGN_MAPREGION = 0xff,  // the current map region's (GetMapRegionPlateDesign)
};

class CCustomCarPlateMgr
{
    static RwTexture *pCharsetTex;
    static RwTexture *pPlatebackTexTab[NUM_CARPLATE_DESIGNS];
    static uint16 *pPalette1555Tab[NUM_CARPLATE_DESIGNS];
public:
    CCustomCarPlateMgr();
    ~CCustomCarPlateMgr();
    static bool8 Initialise();
    static void Shutdown();
private:
    static bool8 LoadPlatecharsetDat(const char *pFilename, uint8 *pDstPal, int32 maxNumPalettes,
                                     int32 maxNumPalColors);
    static uint8 GetMapRegionPlateDesign();
public:
    static RpMaterial *SetupClump(RpClump *pClump, char *pText, uint8 plateDesign);
    static bool8 SetupClumpAfterVehicleUpgrade(RpClump *pClump, RpMaterial *pCarPlateMaterial, uint8 plateDesign);
    static RpMaterial *SetupMaterialPlateTexture(RpMaterial *pMaterial, char *PlateText, uint8 plateDesign);
    static RwTexture *CreatePlateTexture(char *PlateText, uint8 plateDesign);
    static RpMaterial *SetupMaterialPlatebackTexture(RpMaterial *pMaterial, uint8 plateDesign);
    static bool8 GeneratePlateText(char *pDestBuf, int32 maxNumChars);
    static void DebugDrawInternalCamTexture();
private:
    static bool8 DrawPlate(char *);
};
