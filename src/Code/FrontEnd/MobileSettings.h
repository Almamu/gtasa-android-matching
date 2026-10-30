// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "../Core/dma.h"
#include "../../OSWrapper/arch64define.h"

enum MobileSetting
{
    MS_Visuals,
    MS_Resolution,
    MS_DrawDistance,
    MS_SteerType,
    MS_Traffic,
    MS_Shadows,
    MS_Targeting,
    MS_CarReflections,
    MS_Accelerometer,
    MS_TouchLayout,
    MS_CamHeight,
    MS_SFXVolume,
    MS_MusicVolume,
    MS_Autotune,
    MS_DefaultStation,
    MS_InvertLook,
    MS_Brightness,
    MS_Language,
    MS_BikeControl,
    MS_HUD,
    MS_SimulationSpeed,
    MS_CinematicCam,
    MS_DebugCam,
    MS_SteerAnalogScale,
    MS_Subtitles,
    MS_JoypadLookX,
    MS_JoypadLookY,
    MS_TweakAnalogLow,
    MS_TweakAnalogLowMax,
    MS_VibrationFeedback,
    MS_FrameLimiter,
    MS_MouseSensitivityX,
    MS_MouseSensitivityY,
    MS_HRTF,
    MS_XBOXControlScheme,
    MS_AutoClimb,
    MS_ReplayKit,
    MS_MAX,
};

enum MobileSettingType
{
    MST_Toggle,
    MST_Range,
};

class MobileSettings
{
public:
    enum SteeringMode
    {
        SM_ANALOG,
        SM_DIGITAL,
        SM_FLICK,
        SM_MAX,
    };
    enum TargetingMode
    {
        TM_LOCK_ON,
        TM_FREE_AIM,
        TM_MAX,
    };
    enum TouchLayout
    {
        TL_CLASSIC,
        TL_ADAPTED,
        TL_MAX,
    };
    struct Setting
    {
        const char *name;
        const char **values;
        int32 value;
        int32 defaultValue;
        int32 min;
        int32 max;
        bool visible;
        MobileSettingType type;
        void Toggle();
        void Set(int32 with) { value = with; }
        const char *GetValueName() const { return values[value - min]; }
    };
private:
    static MobileSettings::Setting settings[37];
    static bool loaded;
public:
    static void Initialize();
    static int32 Get(MobileSetting setting) { return settings[setting].value; }
    static bool IsFreeAimMode();
    static bool IsLockOnMode();
    static int32 GetMin(MobileSetting setting);
    static int32 GetMax(MobileSetting setting);
    static void SetDefault(MobileSetting setting);
    static int32 GetNumSettings();
    static bool IsVisible(MobileSetting);
    static void Toggle(MobileSetting setting);
    static void Set(MobileSetting setting, int32 with);
    static const char *GetName(MobileSetting setting);
    static const char *GetValueName(MobileSetting setting);
    static bool IsValid(MobileSetting setting);
    static MobileSettingType GetType(MobileSetting setting);
    static void SaveToFile(u_native fid);
    static void LoadFromFile(u_native fid);
    static int GetMaxResWidth();
    static void SetRendererDefaults();
};

inline void MobileSettings::Setting::Toggle()
{
    value++;

    if (value > max)
        value = min;
}

inline void MobileSettings::Toggle(MobileSetting setting)
{
    settings[setting].Toggle();
}

inline void MobileSettings::Set(MobileSetting setting, int32 with)
{
    settings[setting].Set(with);
}

inline int32 MobileSettings::GetMin(MobileSetting setting)
{
    return settings[setting].min;
}

inline int32 MobileSettings::GetMax(MobileSetting setting)
{
    return settings[setting].max;
}

inline void MobileSettings::SetDefault(MobileSetting setting)
{
    settings[setting].value = settings[setting].defaultValue;
}

inline const char *MobileSettings::GetName(MobileSetting setting)
{
    return settings[setting].name;
}

inline MobileSettingType MobileSettings::GetType(MobileSetting setting)
{
    return settings[setting].type;
}

inline const char *MobileSettings::GetValueName(MobileSetting setting)
{
    return settings[setting].GetValueName();
}

inline bool MobileSettings::IsValid(MobileSetting setting)
{
    return settings[setting].value >= settings[setting].min && settings[setting].value <= settings[setting].max;
}
