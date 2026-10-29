// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../Core/fileMgr.h"
#include "../Maths/Vector2D.h"
#include "../../OSWrapper/OS_BASE/LIB/LIBArray.h"
#include "../../OSWrapper/OS_BASE/OS/OSPointer.h"
#include "../../RWMBR/SDK/src/batextur.h"

class MenuScreen;

class MobileMenu
{
    CVector2D bgUVSize;
    CVector2D bgTargetCoords;
    CVector2D bgCurCoords;
    CVector2D bgStartCoords;

protected:
    OSArray<MenuScreen *> screenStack;
    MenuScreen *pendingScreen;
    RwTexture *bgTex;
    RwTexture *sliderEmpty;
    RwTexture *sliderFull;
    RwTexture *sliderNub;
    RwTexture *controlsBack;
    RwTexture *controlsBack2;

public:
    int32 waypoint_blip;
    bool8 m_WantsToRestartGame;
    bool WantsToLoad;
    int SelectedSlot;
    bool CurrentGameNotResumable;
    bool InitializedForSignOut;
    float NEW_MAP_SCALE;
    float MAP_OFFSET_X;
    float MAP_OFFSET_Y;
    float MAP_AREA_X;
    float MAP_AREA_Y;
    bool DisplayingMap;
    bool isMapMode;
    bool pointerMode;
    bool isMouse;
    CVector2D pointerCoords[4];
    OSPointerState pointerState[4];
    unsigned int pointerPress[4];

    void Initialize();
    void InitForTitle();
    void InitForDownload();
    void InitForRetry();
    void InitForNag();
    void InitForSave();
    void SaveFailed();
    void InitGameVars();
    void LoadFailed();
    void InitForPause();
    void Render();
    void Update();
    bool IsActive() { return screenStack.n() != 0 || pendingScreen != NULL; }
};

// defined in MobileMenu.cpp
extern "C" MobileMenu gMobileMenu;

template <typename T>
inline void Menu_ReadSetting(u_native fid, T *pSetting, int count)
{
    CFileMgr::ReadNoEndian(fid, pSetting, count);
}

template <typename T>
inline void Menu_WriteSetting(u_native fid, T *pSetting, int count)
{
    CFileMgr::Write(fid, (char *)pSetting, sizeof(T) * count);
}

// defined in MobileMenu.cpp; that this header declares it is unconfirmed
bool IsCloudSlot(int slotNum);
