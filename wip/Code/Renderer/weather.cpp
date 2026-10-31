// Waiting in wip/: 15 of 17 functions match (with the static initializer, Init, UpdateWeatherRegion,
// SetWeatherToAppropriateTypeNow, UpdateInTunnelness, ForecastWeather, AddSandStormParticles, RenderRainStreaks and
// the small ones). Left:
// - Update (4860 bytes against 4784, idiff ratio 0.85): the original lays out the cold paths (the region else-chains
//   of both inlined UpdateWeatherRegion copies, the ForcedWeatherType < 0 path, CloudCoverage += ..., the lightning
//   else paths) at the end of the function, where ours keeps them inline. The draft's locals don't follow the
//   DWARF's yet (tools/dwcmp.py): the original has DesiredRain, DesiredSandstorm, NewWindyness and OldWindyness at
//   the top (line 233), pWeatherList (261) and OldLightingFlash (323) in their own blocks, MaxRainChange (425),
//   Diff (426) and MaxSandstormChange (455), hhw01..04 constants, a block with hStart/hEnd/hCurrent/mCurrent/
//   bMinuteUpdate/bFadeIn/bFadeOut/fFadeSpeed (606-622), VarIndex/VarInterp/Erratic and bPlayerInAir; the draft
//   names and scopes them differently. Rebuilding it from the DWARF's locals and line table is the next step.
// - AddRain (same size, 453 of 463 instructions): the original converts Splash_Num (Rain * 2) in the block before
//   the outer loop's guard, where ours has InstCombine sink the fptosi into the loop preheader (its one use, the
//   hoisted Splash_Num + 15, is there). Moving the fptosi back by IR surgery matches the whole function, so only
//   that is left; the DWARF has no location for Splash_Num (ours has one), so the original's value may not have
//   been the fptosi's at all. Tried the declaration order, Rain + Rain, non-const, and the j loop's bound written
//   five ways. The pPrevRain branches' store orders are taken from the tail the original shares.
#include "weather.h"
#include "specialfx.h"
#include "zonecull.h"
#include "PostEffects.h"
#include "Sprite.h"
#include "../../RWMBR/SDK/src/pipe/p2/baim3d.h"
#include "../Animation/CutsceneMgr.h"
#include "../Collision/Collision.h"
#include "../Core/Camera.h"
#include "../Core/Clock.h"
#include "../Core/Game.h"
#include "../Core/General.h"
#include "../Core/Pad.h"
#include "../Core/TimeCycle.h"
#include "../Core/Timer.h"
#include "../Core/player.h"
#include "../Core/World.h"
#include "../Collision/ColPoint.h"
#include "../Vehicles/Vehicle.h"
#include "../Effects/fx.h"
#include "../Effects/fxSystem.h"
#include "../Effects/fxUtils.h"
#include "../FrontEnd/MobileSettings.h"
#include "../Maths/Maths.h"
#include "../Peds/Ped.h"
#include "../Peds/PlayerPed.h"
#include "../Peds/PedIntelligence.h"
#include "../Task/Task.h"
#include "../Task/TaskManager.h"

#define WEATHER_MAX(a, b) ((a) > (b) ? (a) : (b))
#define WEATHER_MIN(a, b) ((a) < (b) ? (a) : (b))

float Windyness[23] = {0.0f, 0.25f, 0.0f, 0.2f, 0.7f, 0.25f, 0.0f, 0.7f, 1.0f, 0.0f, 0.2f, 0.0f,
                       0.4f, 0.0f,  0.3f, 0.7f, 1.0f, 0.0f,  0.3f, 1.5f, 0.0f, 0.0f, 0.0f};

CAEWeatherAudioEntity CWeather::m_WeatherAudioEntity;
Int16 CWeather::OldWeatherType;
Int16 CWeather::NewWeatherType;
Int16 CWeather::ForcedWeatherType;
Int16 CWeather::WeatherRegion;
Int32 CWeather::WeatherTypeInList;
float CWeather::InterpolationValue;
float CWeather::WetRoads;
float CWeather::CloudCoverage;
float CWeather::Foggyness;
float CWeather::Foggyness_SF;
float CWeather::ExtraSunnyness;
float CWeather::UnderWaterness;
float CWeather::WaterDepth;
float CWeather::InTunnelness;
float CWeather::Rain;
float CWeather::Sandstorm;
float CWeather::Wind;
CVector CWeather::WindDir;
float CWeather::WindClipped;
float CWeather::Wavyness;
float CWeather::Rainbow;
float CWeather::SunGlare;
float CWeather::HeatHaze;
float CWeather::HeatHazeFXControl;
float CWeather::WaterFog;
float CWeather::WaterFogFXControl;
float CWeather::HeadLightsSpectrum;
bool CWeather::LightningBurst;
bool CWeather::LightningFlash;
UInt32 CWeather::LightningStart;
UInt32 CWeather::LightningDuration;
UInt32 CWeather::WhenToPlayLightningSound;
UInt32 CWeather::LightningFlashLastChange;
Int32 CWeather::LightningStartX;
Int32 CWeather::LightningStartY;
Int32 CWeather::CurrentRainParticleStrength;
CVector CWeather::TwisterPos[3];
Int32 CWeather::TwisterIndex;
float CWeather::Earthquake;
Int32 CWeather::StreamAfterRainTimer = 800;
bool CWeather::bScriptsForceRain;
float CWeather::TrafficLightsBrightness;

Int8 WeatherTypesListDefault[64] = {
    13, 13, 13, 13, 13, 13, 13, 13, 14, 15, 9,  9,  15, 14, 13, 14, 14, 13, 13, 13, 13, 14,
    14, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 14, 14, 14, 14, 14, 14, 15, 9,  9,  15,
    16, 16, 16, 16, 15, 14, 14, 14, 14, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
};

Int8 WeatherTypesListLA[64] = {
    2, 2, 0, 0, 0, 2, 2, 2, 3, 0, 3, 2, 0, 0, 3,  3, 3, 4, 4, 0, 0, 1, 1, 0, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 3, 3, 3, 3, 3, 3, 2, 2, 3, 3, 0, 0, 16, 0, 4, 1, 1, 1, 1, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2,
};

Int8 WeatherTypesListSF[64] = {
    5, 5, 5, 5, 5, 7, 7, 9, 9, 7, 5, 5, 5, 5, 5, 7, 7, 7, 8, 8, 7, 7, 5, 5, 5, 5, 6, 6, 5, 7, 9, 9,
    7, 5, 5, 7, 5, 5, 6, 6, 5, 5, 5, 7, 7, 8, 8, 7, 7, 9, 9, 5, 5, 6, 6, 6, 5, 5, 6, 7, 7, 6, 6, 5,
};

Int8 WeatherTypesListVegas[64] = {
    11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 10, 10, 10,
    10, 10, 11, 11, 11, 11, 11, 11, 11, 11, 11, 10, 11, 11, 11, 11, 10, 11, 11, 11, 11, 11,
    11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 10, 10, 12, 12, 10, 12, 10, 10,
};

Int8 WeatherTypesListDesert[64] = {
    17, 17, 17, 19, 19, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 18, 18, 18,
    18, 18, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 19, 19, 19, 17, 17, 17, 17,
    17, 17, 17, 17, 17, 17, 18, 18, 18, 17, 17, 17, 17, 17, 17, 17, 19, 19, 19, 17,
};

void CWeather::Init()
{
    NewWeatherType = 0;
    OldWeatherType = 0;
    WeatherRegion = WEATHER_REGION_DEFAULT;
    InterpolationValue = 0.0f;
    WeatherTypeInList = 0;
    ForcedWeatherType = -1;
    WhenToPlayLightningSound = 0;

    bScriptsForceRain = false;
    Rain = 0.0f;
    Sandstorm = 0.0f;
    CurrentRainParticleStrength = 0;
    InTunnelness = 0.0f;

    LightningStartX = 0;
    LightningStartY = 0;
    StreamAfterRainTimer = 0;
}

void CWeather::Update()
{
    if (!(CTimer::m_FrameCounter & 15))
        UpdateWeatherRegion(NULL);

    float NewInterpolationValue = (CClock::GetGameClockSeconds() / 60.0f + CClock::GetGameClockMinutes()) / 60.0f;

    if (NewInterpolationValue < InterpolationValue)
    {
        UpdateWeatherRegion(NULL);

        OldWeatherType = NewWeatherType;

        if (ForcedWeatherType < 0)
        {
            if (TheCamera.GetPosition().z < 950.0f)
            {
                WeatherTypeInList = (WeatherTypeInList + 1) % 64;

                NewWeatherType = FindWeatherTypesList()[WeatherTypeInList];
            }
        }
        else
        {
            NewWeatherType = ForcedWeatherType;
        }
    }

    InterpolationValue = NewInterpolationValue;

    if ((NewWeatherType == WEATHER_RAINY_COUNTRYSIDE || NewWeatherType == WEATHER_RAINY_SF) &&
        (OldWeatherType == WEATHER_RAINY_COUNTRYSIDE || OldWeatherType == WEATHER_RAINY_SF) &&
        !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() && UnderWaterness <= 0.0f &&
        CGame::currArea == AREA_MAIN_MAP)
    {
        if (LightningBurst)
        {
            if ((CGeneral::GetRandomNumber() & 255) < 24)
            {
                LightningBurst = false;

                LightningDuration = WEATHER_MIN(CTimer::m_FrameCounter - LightningStart, 20u);

                WhenToPlayLightningSound = CTimer::GetTimeInMilliseconds() + 150 * (20 - LightningDuration);

                LightningFlash = false;
            }
            else
            {
                if (CTimer::GetTimeInMilliseconds() - LightningFlashLastChange > 50)
                {
                    bool bOldLightningFlash = LightningFlash;
                    LightningFlash = CGeneral::GetRandomNumber() & 1;
                    if (LightningFlash != bOldLightningFlash)
                    {
                        LightningFlashLastChange = CTimer::GetTimeInMilliseconds();
                    }
                }
            }
        }
        else
        {
            if ((CGeneral::GetRandomNumber() & 0xffff) < 200)
            {
                LightningBurst = true;
                LightningStart = CTimer::m_FrameCounter;
                LightningFlash = true;
                LightningFlashLastChange = CTimer::GetTimeInMilliseconds();
            }
            else
            {
                LightningFlash = false;
            }
        }
    }
    else
    {
        LightningFlash = false;
        LightningBurst = false;
    }

    if (WhenToPlayLightningSound && CTimer::GetTimeInMilliseconds() > WhenToPlayLightningSound)
    {
        m_WeatherAudioEntity.AddAudioEvent(141);

        CPad::GetPad(0)->StartShake(40 * LightningDuration + 100, 2 * LightningDuration + 80, 0);

        WhenToPlayLightningSound = 0;
    }

    if (IsRainy(OldWeatherType))
    {
        if (IsRainy(NewWeatherType))
            WetRoads = 1.0f;
        else
            WetRoads = 1.0f - InterpolationValue;
    }
    else
    {
        if (IsRainy(NewWeatherType))
            WetRoads = InterpolationValue;
        else
            WetRoads = 0.0f;
    }

    float NewRain = 0.0f;
    if (IsRainy(NewWeatherType))
        NewRain = InterpolationValue;
    if (IsRainy(OldWeatherType))
        NewRain += 1.0f - InterpolationValue;

    float Variation = 0.7f + 0.1f * ((CTimer::GetTimeInMilliseconds() >> 13) & 3);
    NewRain *= Variation;

    float MaxChange = CTimer::GetTimeStep() * 0.005f;
    float Diff = NewRain - Rain;
    if (CMaths::Abs(Diff) < MaxChange)
        Rain = NewRain;
    else
        Rain += (Diff > 0.0f) ? MaxChange : -MaxChange;

    float NewSandstorm = 0.0f;
    if (IsSandStorm(NewWeatherType))
        NewSandstorm = InterpolationValue;
    if (IsSandStorm(OldWeatherType))
        NewSandstorm += 1.0f - InterpolationValue;

    NewSandstorm *= Variation;

    Diff = NewSandstorm - Sandstorm;
    if (CMaths::Abs(Diff) < MaxChange)
        Sandstorm = NewSandstorm;
    else
        Sandstorm += (Diff > 0.0f) ? MaxChange : -MaxChange;

    if (IsSunny(OldWeatherType) || IsExtraSunny(OldWeatherType))
        CloudCoverage = 0.0f;
    else
        CloudCoverage = 1.0f - InterpolationValue;
    if (!IsSunny(NewWeatherType) && !IsExtraSunny(NewWeatherType))
        CloudCoverage += InterpolationValue;

    if (OldWeatherType == WEATHER_SANDSTORM_DESERT || OldWeatherType == WEATHER_FOGGY_SF)
        Foggyness = 1.0f - InterpolationValue;
    else
        Foggyness = 0.0f;
    if (NewWeatherType == WEATHER_SANDSTORM_DESERT || NewWeatherType == WEATHER_FOGGY_SF)
        Foggyness += InterpolationValue;

    if (OldWeatherType == WEATHER_FOGGY_SF)
        Foggyness_SF = 1.0f - InterpolationValue;
    else
        Foggyness_SF = 0.0f;
    if (NewWeatherType == WEATHER_FOGGY_SF)
        Foggyness_SF += InterpolationValue;

    if (IsExtraSunny(OldWeatherType))
        ExtraSunnyness = 1.0f - InterpolationValue;
    else
        ExtraSunnyness = 0.0f;
    if (IsExtraSunny(NewWeatherType))
        ExtraSunnyness += InterpolationValue;

    if (IsCloudy(OldWeatherType) && IsSunny(NewWeatherType) && InterpolationValue < 0.5f &&
        CClock::GetGameClockHours() > 6 && CClock::GetGameClockHours() < 21)
        Rainbow = 1.0f - CMaths::Abs(InterpolationValue - 0.25f) * 4.0f;
    else
        Rainbow = 0.0f;

    if (IsSunny(OldWeatherType) || IsExtraSunny(OldWeatherType))
        SunGlare = 1.0f - InterpolationValue;
    else
        SunGlare = 0.0f;
    if (IsSunny(NewWeatherType) || IsExtraSunny(NewWeatherType))
        SunGlare += InterpolationValue;

    if (SunGlare > 0.0f)
    {
        float SunZ = CTimeCycle::m_VectorToSun[CTimeCycle::m_CurrentStoredValue].z;
        SunGlare *= WEATHER_MIN(SunZ * 7.0f, 1.0f);
        SunGlare = WEATHER_MIN(WEATHER_MAX(SunGlare, 0.0f), 1.0f);

        if (!CSpecialFX::bSnapShotActive)
        {
            SunGlare *= 1.0f - (CGeneral::GetRandomNumber() & 31) * 0.007f;
        }
    }

    if (OldWeatherType == WEATHER_EXTRASUNNY_LA || OldWeatherType == WEATHER_EXTRASUNNY_VEGAS ||
        OldWeatherType == WEATHER_EXTRASUNNY_DESERT || OldWeatherType == WEATHER_SUNNY_DESERT)
        HeatHaze = 1.0f - InterpolationValue;
    else
        HeatHaze = 0.0f;
    if (NewWeatherType == WEATHER_EXTRASUNNY_LA || NewWeatherType == WEATHER_EXTRASUNNY_VEGAS ||
        NewWeatherType == WEATHER_EXTRASUNNY_DESERT || NewWeatherType == WEATHER_SUNNY_DESERT)
        HeatHaze += InterpolationValue;

    if (HeatHaze > 0.0f)
    {
        static float fHeatHaze;
        static Int32 mLast = -1;

        Int32 HourStart = CPostEffects::m_HeatHazeFXHourOfDayStart;
        Int32 HourEnd = CPostEffects::m_HeatHazeFXHourOfDayEnd;
        Int32 Hours = CClock::GetGameClockHours();
        Int32 Minutes = CClock::GetGameClockMinutes();

        HeatHazeFXControl = 0.0f;

        float FadeSpeed = CPostEffects::m_fHeatHazeFXFadeSpeed;

        bool bInTimeRange = Hours >= HourStart && Hours < HourEnd;

        if (CGame::currArea == AREA_MAIN_MAP && FindPlayerPed(-1)->GetAreaCode() == AREA_MAIN_MAP &&
            !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain())
        {
            if (bInTimeRange)
            {
                if (mLast != Minutes)
                    fHeatHaze += FadeSpeed;
                if (fHeatHaze > 1.0f)
                    fHeatHaze = 1.0f;
                HeatHazeFXControl = fHeatHaze;
            }
            else if (Hours >= HourEnd)
            {
                if (mLast != Minutes)
                    fHeatHaze -= FadeSpeed;
                if (fHeatHaze < 0.0f)
                    fHeatHaze = 0.0f;
                HeatHazeFXControl = fHeatHaze;
            }
        }
        else
        {
            FadeSpeed = CPostEffects::m_fHeatHazeFXInsideBuildingFadeSpeed;

            if (mLast != Minutes)
                fHeatHaze -= FadeSpeed;
            if (fHeatHaze < 0.0f)
                fHeatHaze = 0.0f;
            HeatHazeFXControl = fHeatHaze;
        }

        HeatHazeFXControl = HeatHaze * HeatHazeFXControl;
        mLast = Minutes;
    }

    float WaterFogAlpha = CTimeCycle::m_CurrentColours.m_nWaterFogAlpha / 100.0f;
    static bool bMaximumWaterFogIntensityReached;
    static float fWaterFogProcessed;

    if (CTimeCycle::m_CurrentColours.m_nWaterFogAlpha == 0)
        fWaterFogProcessed = 0.0f;
    else if (CTimeCycle::m_CurrentColours.m_nWaterFogAlpha >= 95)
        bMaximumWaterFogIntensityReached = true;

    if (bMaximumWaterFogIntensityReached)
    {
        if (WaterFogAlpha < fWaterFogProcessed)
            fWaterFogProcessed = WaterFogAlpha;
        if (fWaterFogProcessed <= 0.0f)
            bMaximumWaterFogIntensityReached = false;
    }
    else
    {
        if (WaterFogAlpha > fWaterFogProcessed)
            fWaterFogProcessed = WaterFogAlpha;
    }

    WaterFogFXControl = fWaterFogProcessed * 1.4f;
    WaterFogFXControl = WEATHER_MAX(WaterFogFXControl, 0.0f);
    WaterFogFXControl = WEATHER_MIN(WaterFogFXControl, 1.0f);

    float WindOld = Windyness[OldWeatherType];
    float WindNew = Windyness[NewWeatherType];
    Wind = WindNew * InterpolationValue + WindOld * (1.0f - InterpolationValue);

    WindClipped = WEATHER_MIN(Wind, 1.0f);

    static const float WindVariation[16] = {0.5f,  -0.3f, 0.8f, 0.0f, -0.4f, -0.8f, 0.3f, -0.1f,
                                            -0.9f, -0.5f, 0.7f, 0.7f, 0.3f,  0.7f,  0.0f, -0.5f};
    static const float DyingDown[16] = {1.0f, 0.5f, 1.0f, 0.2f, 0.4f, 1.0f, 1.0f, 1.0f,
                                        1.0f, 0.8f, 0.0f, 1.0f, 1.0f, 0.7f, 1.0f, 1.0f};

    CVector BaseWind(WindClipped * 0.7f, WindClipped * 0.7f, 0.0f);

    UInt32 Time = CTimer::GetTimeInMilliseconds();
    float Fraction = (Time & 1023) / 1024.0f;
    Fraction = 0.5f - CMaths::Cos(Fraction * PI) * 0.5f;
    Int32 Index = Time >> 10;
    WindDir.x =
        BaseWind.x + WindClipped * 0.4f *
                         (WindVariation[Index & 15] * (1.0f - Fraction) + Fraction * WindVariation[(Index + 1) & 15]);
    WindDir.y = BaseWind.y +
                WindClipped * 0.4f *
                    ((1.0f - Fraction) * WindVariation[(Index + 3) & 15] + Fraction * WindVariation[(Index + 4) & 15]);
    WindDir.z = BaseWind.z +
                WindClipped * 0.2f *
                    ((1.0f - Fraction) * WindVariation[(Index + 6) & 15] + Fraction * WindVariation[(Index + 7) & 15]);

    float Gust = (WindClipped - 0.5f) * 0.4f;
    if (Gust > 0.0f)
    {
        Fraction = (Time & 255) / 256.0f;
        Index = Time >> 8;
        WindDir.x +=
            Gust * (WindVariation[(Index + 1) & 15] * Fraction + WindVariation[Index & 15] * (1.0f - Fraction));
        WindDir.y +=
            Gust * ((1.0f - Fraction) * WindVariation[(Index + 3) & 15] + Fraction * WindVariation[(Index + 4) & 15]);
        WindDir.z +=
            Gust * ((1.0f - Fraction) * WindVariation[(Index + 6) & 15] + Fraction * WindVariation[(Index + 7) & 15]);
    }

    Fraction = (Time & 2047) / 2048.0f;
    Fraction = 0.5f - CMaths::Cos(Fraction * PI) * 0.5f;
    Index = Time >> 11;
    WindDir *= DyingDown[(Index + 1) & 15] * Fraction + DyingDown[Index & 15] * (1.0f - Fraction);

    Wavyness = WEATHER_MIN(WindClipped + 0.3f, 1.0f);

    Rain = WEATHER_MIN(Rain, 1.0f - UnderWaterness);

    float NightFactor;
    if (CClock::GetGameClockHours() > 20)
        NightFactor = 1.0f;
    else if (CClock::GetGameClockHours() == 20)
        NightFactor = CClock::GetGameClockMinutes() / 60.0f;
    else if (CClock::GetGameClockHours() > 6)
        NightFactor = 0.0f;
    else if (CClock::GetGameClockHours() == 6)
        NightFactor = 1.0f - CClock::GetGameClockMinutes() / 60.0f;
    else
        NightFactor = 1.0f;

    HeadLightsSpectrum = WEATHER_MIN(WEATHER_MAX(Foggyness, Rain), 1.0f);

    TrafficLightsBrightness = WEATHER_MAX(NightFactor, WetRoads);
    TrafficLightsBrightness = WEATHER_MAX(TrafficLightsBrightness, Foggyness);
    TrafficLightsBrightness = WEATHER_MAX(TrafficLightsBrightness, Rain);

    AddRain();

    bool bNotUsingCamera =
        FindPlayerPed(-1)->GetPedIntelligence()->GetTaskManager()->GetSimplestActiveTask() == NULL ||
        FindPlayerPed(-1)->GetPedIntelligence()->GetTaskManager()->GetSimplestActiveTask()->GetTaskType() != 254;

    if ((IsExtraSunny(NewWeatherType) || IsSunny(NewWeatherType)) && CGame::currArea == AREA_MAIN_MAP &&
        !CCutsceneMgr::IsCutsceneRunning())
    {
        if (!(CTimer::m_FrameCounter & 7) && !bNotUsingCamera)
            FindPlayerPed(-1);
    }

    UpdateInTunnelness();

    m_WeatherAudioEntity.Service();
}

void CWeather::UpdateWeatherRegion(CVector *pCoors)
{
    CVector Coors = TheCamera.GetPosition();
    if (pCoors)
        Coors = *pCoors;

    if (Coors.x > 1000.0f && Coors.y > 910.0f)
        WeatherRegion = WEATHER_REGION_VEGAS;
    else if (Coors.x > -850.0f && Coors.x < 1000.0f && Coors.y > 1280.0f)
        WeatherRegion = WEATHER_REGION_DESERT;
    else if (Coors.x < -1430.0f && Coors.y > -580.0f && Coors.y < 1430.0f)
        WeatherRegion = WEATHER_REGION_SF;
    else if (Coors.x > 250.0f && Coors.x < 3000.0f && Coors.y > -3000.0f && Coors.y < -850.0f)
        WeatherRegion = WEATHER_REGION_LA;
    else
        WeatherRegion = WEATHER_REGION_DEFAULT;
}

void CWeather::ForceWeather(Int16 Type)
{
    ForcedWeatherType = Type;
}

void CWeather::ForceWeatherNow(Int16 Type)
{
    ForcedWeatherType = Type;
    OldWeatherType = NewWeatherType = Type;
}

void CWeather::SetWeatherToAppropriateTypeNow()
{
    Int8 *pWeatherList;

    CVector Coors = FindPlayerCoors(-1);
    UpdateWeatherRegion(&Coors);

    pWeatherList = FindWeatherTypesList();

    ForcedWeatherType = -1;
    OldWeatherType = NewWeatherType = pWeatherList[0];
}

void CWeather::ReleaseWeather()
{
    ForcedWeatherType = -1;
}

Int8 *CWeather::FindWeatherTypesList()
{
    switch (WeatherRegion)
    {
    case WEATHER_REGION_LA:
        return WeatherTypesListLA;
    case WEATHER_REGION_SF:
        return WeatherTypesListSF;
    case WEATHER_REGION_VEGAS:
        return WeatherTypesListVegas;
    case WEATHER_REGION_DESERT:
        return WeatherTypesListDesert;
    default:
        return WeatherTypesListDefault;
    }
}

void CWeather::AddStreamAfterRain()
{
}

void CWeather::AddSandStormParticles()
{
    FxPrtMult_c fxMults(0.67f, 0.65f, 0.55f, 0.25f, 1.0f, 0.0f, 0.2f);
    CVector RoughPos, Pos;

    RoughPos = TheCamera.GetPosition();
    RoughPos.x += TheCamera.GetMatrix().GetForward().x * 10.0f;
    RoughPos.y += TheCamera.GetMatrix().GetForward().y * 10.0f;

    if (MobileSettings::Get(MS_Visuals) == 0)
    {
        if (!(CGeneral::GetRandomNumber() & 1))
            return;
    }

    if (CGeneral::GetRandomNumber() % 3 == 0)
    {
        Pos = RoughPos;
        Pos.x += CGeneral::GetRandomNumberInRange(-20.0f, 20.0f);
        Pos.y += CGeneral::GetRandomNumberInRange(-20.0f, 20.0f);
        Pos.z += CGeneral::GetRandomNumberInRange(-2.0f, 5.0f);

        CVector vel = WindDir * 25.0f;

        g_fx.m_fxSysSand2->AddParticle(&Pos, &vel, 0.0f, &fxMults, -1.0f, 1.2f, 0.6f, 0);
    }
}

static bool pPrevRain;

void CWeather::AddRain()
{
    if (CCullZones::CamNoRain() || CCullZones::PlayerNoRain() || UnderWaterness > 0.0f ||
        CGame::currArea != AREA_MAIN_MAP || (FindPlayerPed(-1) && FindPlayerPed(-1)->GetAreaCode() != AREA_MAIN_MAP))
        return;

    if (TheCamera.GetPosition().z > 900.0f)
        return;

    if (TheCamera.GetLookingLRBFirstPerson() == true)
    {
        CVehicle *vehicle = FindPlayerVehicle(-1, false);
        if (vehicle && vehicle->CarHasRoof())
            return;
    }

    if (Rain > 0.0f)
    {
        StreamAfterRainTimer = 800;
        pPrevRain = true;
    }
    else if (pPrevRain == true)
    {
        if (StreamAfterRainTimer > 0)
        {
            StreamAfterRainTimer--;
        }
        else
        {
            StreamAfterRainTimer = 800;
            pPrevRain = false;
        }
    }

    if (Wind > 1.01f && !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() && UnderWaterness <= 0.0f)
        AddSandStormParticles();

    static float rainAlpha;

    if (Rain > 0.1f || rainAlpha != 0.0f)
    {
        CRGBA dummyCol(0, 0, 0, 0);
        const int32 NumOfRainDrop = Rain * 5.0f;
        const float range = WEATHER_MAX(Rain * 10.0f, 40.0f);
        const int32 Splash_Num = Rain * 2.0f;
        Int32 i, j;
        Int16 Random;
        float Distance, Angle;
        CVector Pos, Speed, SplashPos;
        CColPoint TestColPoint;
        CEntity *TestEntity;

        for (i = 0; i < NumOfRainDrop; i++)
        {
            FxPrtMult_c fxMults(1.0f, 1.0f, 1.0f, 0.25f, 0.02f, 0.0f, 0.03f);
            RwV3d zeroVec = {0.0f, 0.0f, 0.0f};

            Distance = CGeneral::GetRandomNumberInRange(0.0f, range * 0.5f);

            Random = CGeneral::GetRandomNumber();
            if (Random & 1)
                Angle = (CGeneral::GetRandomNumber() & 255) * (6.28f / 256.0f);
            else
                Angle = ((Random & 255) - 128) * 0.00625f + TheCamera.Orientation;

            Pos.x = TheCamera.GetPosition().x + Distance * CMaths::Sin(Angle);
            Pos.y = TheCamera.GetPosition().y + Distance * CMaths::Cos(Angle);
            Pos.z = 0.0f;

            if (CWorld::ProcessVerticalLine(Pos + CVector(0.0f, 0.0f, 40.0f), -40.0f, TestColPoint, TestEntity, true,
                                            false, false, false, true, false, NULL))
            {
                Pos.z = TestColPoint.GetPosition().z + 0.1f;

                for (j = 0; j < Splash_Num + 15; j++)
                {
                    SplashPos = Pos;
                    SplashPos.x += CGeneral::GetRandomNumberInRange(-15.0f, 15.0f);
                    SplashPos.y += CGeneral::GetRandomNumberInRange(-15.0f, 15.0f);
                    CGeneral::GetRandomNumber();

                    g_fx.m_fxSysSplash->AddParticle(&SplashPos, &zeroVec, 0.0f, &fxMults, -1.0f, 1.2f, 0.6f, 0);
                }
            }
        }

        if (rainAlpha < Rain * 0.2f)
            rainAlpha += 0.0025f;
        if (rainAlpha > Rain * 0.2f)
            rainAlpha -= 0.0025f;
        rainAlpha = WEATHER_MAX(rainAlpha, 0.0f);

        float rainAlphaMult = 1.0f;
        rainAlpha = WEATHER_MIN(rainAlpha * rainAlphaMult, 1.0f);

        FxPrtMult_c fxMults(0.9f, 0.9f, 1.0f, rainAlpha, 1.0f, 0.0f, 0.2f);

        CVector RoughPos = TheCamera.GetPosition();
        RoughPos.x += TheCamera.GetMatrix().GetForward().x * 10.0f;
        RoughPos.y += TheCamera.GetMatrix().GetForward().y * 10.0f;

        if (CGeneral::GetRandomNumber() % 3 == 0)
        {
            Pos = RoughPos;
            Pos.x += CGeneral::GetRandomNumberInRange(-20.0f, 20.0f);
            Pos.y += CGeneral::GetRandomNumberInRange(-20.0f, 20.0f);
            Pos.z += CGeneral::GetRandomNumberInRange(-2.0f, 5.0f);

            CVector vel = WindDir * 15.0f;

            g_fx.m_fxSysSand2->AddParticle(&Pos, &vel, 0.0f, &fxMults, -1.0f, 1.2f, 0.6f, 0);
        }
    }
}

void CWeather::RenderRainStreaks()
{
    Int32 RainStrength = Rain * 110.0f;

    if (CTimer::m_CodePause)
        return;

    RainStrength = (64.0f - CTimeCycle::m_FogReduction) / 64.0f * RainStrength;

    if (CurrentRainParticleStrength < RainStrength)
        CurrentRainParticleStrength++;
    if (CurrentRainParticleStrength > RainStrength)
        CurrentRainParticleStrength--;
    CurrentRainParticleStrength = CurrentRainParticleStrength > 0 ? CurrentRainParticleStrength : 0;
    if (CurrentRainParticleStrength == 0)
        return;

    if (CCullZones::CamNoRain() || CCullZones::PlayerNoRain() || UnderWaterness > 0.0f ||
        CGame::currArea != AREA_MAIN_MAP || TheCamera.GetPosition().z > 900.0f)
        return;

    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;

    static RwInt32 *yCoor = NULL;
    static RwInt32 *xCoor = NULL;
    static RwInt32 *zCoor = NULL;
    static RwUInt8 *rainAlpha = NULL;
    int32 i;

    if (xCoor == NULL)
    {
        xCoor = new RwInt32[128];
        yCoor = new RwInt32[128];
        zCoor = new RwInt32[128];
        rainAlpha = new RwUInt8[128];

        for (i = 0; i < 128; i++)
        {
            yCoor[i] = 0;
            xCoor[i] = 0;
            zCoor[i] = 0;
            rainAlpha[i] = CurrentRainParticleStrength * 0.6f;
        }
    }

    float x, z, y;
    float ySize;

    CVector vec;

    for (i = 0; i < 128; i++)
    {
        vec.x = xCoor[i] - TheCamera.GetPosition().x;
        vec.y = yCoor[i] - TheCamera.GetPosition().y;
        vec.z = zCoor[i] - TheCamera.GetPosition().z;
        if (rainAlpha[i] == 0 || zCoor[i] <= 0 || vec.Magnitude() > 8.0f)
        {
            xCoor[i] = TheCamera.GetPosition().x + TheCamera.m_cameraMatrix.GetForward().x * 6.0f +
                       CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
            yCoor[i] = TheCamera.GetPosition().y + TheCamera.m_cameraMatrix.GetForward().y * 6.0f +
                       CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
            zCoor[i] = TheCamera.GetPosition().z + TheCamera.m_cameraMatrix.GetForward().z * 6.0f +
                       CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
            rainAlpha[i] = CurrentRainParticleStrength * 0.6f;
        }

        x = xCoor[i];

        if (i & 1)
        {
            vec = CVector(0.1f * Wind * WindDir.x, 0.1f * Wind * WindDir.y, 0.1f * Wind * WindDir.z);
        }
        else
        {
            vec =
                CVector(Rain * 0.1f * Wind * WindDir.x, Rain * 0.1f * Wind * WindDir.y, Rain * 0.1f * Wind * WindDir.z);
        }

        y = yCoor[i];
        z = zCoor[i];

        ySize = CGeneral::GetRandomNumberInRange(0.1f, 0.5f);

        TempBufferRenderIndexList[TempBufferIndicesStored] = TempBufferVerticesStored;
        TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 1;

        CVector ShiftRandom;
        float fDropRandom;
        ShiftRandom.x = CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
        ShiftRandom.y = CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
        ShiftRandom.z = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);

        RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored], 210, 210, 230, rainAlpha[i]);
        RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored], ShiftRandom.x + xCoor[i],
                           ShiftRandom.y + yCoor[i], ShiftRandom.z + zCoor[i]);
        RwIm3DVertexSetRGBA(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1], 210, 210, 230, rainAlpha[i] / 2);
        RwIm3DVertexSetPos(&TempVertexBuffer.m_3d[TempBufferVerticesStored + 1], x - vec.x + ShiftRandom.x,
                           y - vec.y + ShiftRandom.y, z - vec.z + ySize + ShiftRandom.z);

        TempBufferVerticesStored += 2;
        TempBufferIndicesStored += 2;

        zCoor[i] -= CGeneral::GetRandomNumberInRange(0.01f, 0.1f);

        int32 alphaSub = CGeneral::GetRandomNumberInRange(2, 5);
        if (rainAlpha[i] > alphaSub)
            rainAlpha[i] -= alphaSub;
        else
            rainAlpha[i] = 0;

        if (MobileSettings::Get(MS_Visuals) == 0)
            i++;
    }

    if (TempBufferIndicesStored)
    {
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEFOGTYPE, (void *)rwFOGTYPELINEAR);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)NULL);

        if (RwIm3DTransform(TempVertexBuffer.m_3d, TempBufferVerticesStored, NULL, rwIM3D_VERTEXXYZ))
        {
            RwIm3DRenderIndexedPrimitive(rwPRIMTYPELINELIST, TempBufferRenderIndexList, TempBufferIndicesStored);
            RwIm3DEnd();
        }

        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    }

    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
}

void CWeather::AddHeatHaze()
{
}

bool CWeather::ForecastWeather(Int32 WeatherType, Int32 HoursAhead)
{
    for (Int32 C = 0; C <= HoursAhead; C++)
    {
        Int32 Index = (WeatherTypeInList + C) % 64;
        Int8 *pWeatherList = FindWeatherTypesList();
        Int32 PredictedWeatherType = pWeatherList[Index];
        if (PredictedWeatherType == WeatherType)
            return true;
    }

    return false;
}

void CWeather::UpdateInTunnelness()
{
    float RequestedInTunnelness = 0.0f;

    if (CCullZones::CurrentFlags_Camera & 0x2000)
    {
        float DistFromTheLight;
        CVector LineStart = TheCamera.GetPosition();
        LineStart.z = 0.0f;
        CVector LineEnd = TheCamera.GetForward();
        LineEnd.z = 0.0f;
        LineEnd.Normalise();
        LineEnd *= 100.0f;
        LineEnd += LineStart;

        static CVector TunnelEnd1(85.0f, -1020.0f, 0.0f);
        static CVector TunnelEnd2(1683.0f, -1956.0f, 0.0f);

        DistFromTheLight = CMaths::Min(CCollision::DistToLine(&LineStart, &LineEnd, &TunnelEnd1), 100.0f);
        DistFromTheLight = CMaths::Min(DistFromTheLight, CCollision::DistToLine(&LineStart, &LineEnd, &TunnelEnd2));

        RequestedInTunnelness = CMaths::Min(DistFromTheLight / 100.0f, 1.0f);
    }

    float Diff = RequestedInTunnelness - InTunnelness;
    float MaxChange = CTimer::GetTimeStep() * 0.01f;

    if (CMaths::Abs(Diff) < MaxChange)
        InTunnelness = RequestedInTunnelness;
    else
        InTunnelness += (Diff < 0.0f) ? -MaxChange : MaxChange;
}
