// Partial: declarations are added as decompiled units need them.
#pragma once

#include "../Core/Endianness.h"
#include "../Core/controllerconfig.h"
#include "../Core/dma.h"
#include "../Renderer/sprite2d.h"
#include "../../RWMBR/SDK/os/mbr/ostypes.h"
#include "../../RWMBR/SDK/src/baraster.h"

enum LANGUAGE
{
    LANGUAGE_ENGLISH,
    LANGUAGE_FRENCH,
    LANGUAGE_GERMAN,
    LANGUAGE_ITALIAN,
    LANGUAGE_SPANISH,
    LANGUAGE_RUSSIAN,
    LANGUAGE_JAPANESE,
    LANGUAGE_KOREAN,
};

class CMenuManager
{
public:
    uint8 BriefDisplay;
    int32 CurrentGallerySelected;
    int32 CurrentMaxGalleryImages;
    int32 CurrentMaxRealPhotos;
    int32 CurrentSelectedRealPhoto;
    UInt32 ReloadImageTime;
    bool8 m_PrefsUseVibration;
    bool8 m_PrefsDisplayHud;
    int32 waypoint_blip;
    bool8 m_DisplayControllerOnFoot;
    bool8 bPauseWhenInWidescreen;
    bool8 m_bEnteredViaGallery;
    bool8 m_bFakeEnteredViaGallery;
    RwInt32 m_KeyPressedCode;
    float m_PrefsLOD;
    bool8 m_PrefsShowSubtitles;
    bool8 m_PrefsShowLegend;
    bool8 m_PrefsUseWideScreen;
    bool8 m_PrefsFrameLimiter;
    bool8 m_PrefsAutoRetune;
    Int8 m_PrefsAudioOutputMode;
    int8 m_PrefsSfxVolume;
    int8 m_PrefsMusicVolume;
    bool8 m_PrefsUseBass;
    Int8 m_PrefsRadioStation;
    bool8 recheckNumPhotos;
    Int32 CurrentOption;
    bool8 ExitToOS;
    bool8 InOptionsMenu;
    Int32 OS_Language;
    LANGUAGE m_PrefsKeyboardLanguage;
    int8 m_PrefsLanguage;
    int8 m_previousLanguage;
    LANGUAGE m_SystemLanguage;
    bool8 LoadedLanguage;
    Int32 ListSelection;
    Int32 RenderScreenOnce;
    char *gallery_image_buffer;
    RwRaster *gpJpgTex;
    bool8 m_bStartUpFrontEndRequestedForPads;
    int32 ScreenXOffset;
    int32 ScreenYOffset;
    uint32 m_PrefsLastUserTrackID;
    int8 m_PrefsPlayMode;
    bool m_PrefsJoyLeftXInvert;
    bool m_PrefsJoyLeftYInvert;
    bool m_PrefsJoyRightXInvert;
    bool m_PrefsJoyRightYInvert;
    bool m_PrefsJoyLeftAxisInvert;
    bool m_PrefsJoyRightAxisInvert;
    uint8 RedefiningControls;
    bool8 DisplayTheMouse;
    Int32 MousePosX;
    Int32 MousePosY;
    bool m_PrefsMipMap;
    bool m_PrefsAutoMediaScan;
    RwInt32 m_PrefsAntiAliasing;
    RwInt32 m_PrefsAntiAliasingDisp;
    Int8 m_ControlMethod;
    RwInt32 m_PrefsResolution;
    RwInt32 m_PrefsResolutionDisp;
    int32 m_PrefsSubSystem;
    Int32 WinMousePosX;
    Int32 WinMousePosY;
    bool m_PrefsSavePhotosToGallery;
    bool8 m_MainMenu;
    bool8 m_PrefsMarketing;
    Int32 m_PrefsMobileEffects;
    bool8 m_UseDebugScripts;
    bool8 m_PrefsShowFPS;
private:
    uint8 CurrentPadInUse;
    bool8 bFrontEnd_ReloadObrTxtGxt;
    RwInt32 *pControlEdit;
    CSprite2d FrontEndSprites[25];
    bool8 TexturesLoaded;
    Int8 CurrentScreen;
    Int8 PreviousScreen;
    uint8 CurrentSelectedMissionPack;
public:
    struct MissionPackStruct
    {
        uint8 id;
        char name[260];
    };
private:
    CMenuManager::MissionPackStruct MissionPack[25];
    eMouseButtons MouseButtonJustClicked;
    eJOY_BUTTONS JoyButtonJustClicked;
    bool8 MenuIsAbleToQuit;
    int8 DisplayWarningScreenForUnboundControls;
    bool DisplayWarningScreenForUserTrackScanning;
    Int32 DefaultsFadeCounter;
    bool8 key_pressed[5];
    Int32 oldMousePosX;
    Int32 oldMousePosY;
    Int32 MouseInBounds;
    Int32 CurrentMouseOption;
    bool m_bJustEnteredOption;
    bool8 m_EditingControlOptions;
    bool8 m_DeleteAllBoundControls;
    bool8 m_DeleteAllNextDefine;
    Int32 OptionToChange;
    Int32 OptionProcessing;
    bool8 CanBeDefined;
    bool8 JustExitedRedefine;
    int CurrentHelperMessage;
    uint32 TimeToStopPadShaking;
public:
    void MessageScreen(char *pMsg, bool bClearScreen, bool bLoadingScreen);
    void UnloadTextures();
};

// defined in Frontend.cpp
extern CMenuManager FrontEndMenuManager;
