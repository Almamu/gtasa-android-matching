// Work in progress: 24 of the 35 drafted functions match (the data, the history helpers, StopRadio,
// StartRadio(tVehicleAudioSettings *), UpdateRadioVolumes, CheckForPause, IsRemovedTrack, ReplaceTrack and the small
// accessors). Left:
// - Not drafted yet: Service (1556 bytes), CheckForMissionStatsChanges (4600), TrackRadioStation (1436),
//   ChooseTracksForStation (716), CheckForTrackConcatenation (608), ChooseTalkRadioShow (1580) and ChooseDJBanterIndex
//   (848). Service is the first function of the original's .text and the rest follow in the order Service calls them,
//   so the unit's function order only comes right once Service is drafted at the top.
// - StartRadio(Int8, Int8, float, Bool8): 448 bytes against 420. The original stores StationID, BassSetting and
//   BassFactor in both branches (jump threading on the Station > RS_MP3 test) and addresses them from
//   &m_RequestedSettings.StationID with narrow stores; ours keeps one copy. Until it shrinks, it isn't inlined into
//   CheckForStationRetuneDuringPause (232 bytes against 432), which the original does.
// - Reset: the original's size; the history pointers get other registers (Music/Ident) and two strd are scheduled
//   around a GOT load differently.
// - DisplayRadioStationName: the original's size; only vadd.f32 s2, s16, s20 has its operands swapped (h + h / -448 *
//   20). The form of that expression and the Min arguments' order didn't change it.
// - ChooseMusicTrackIndex (328 against 360), ChooseIdentIndex (368 against 380), ChooseAdvertIndex (588 against 572),
//   ChooseDJBanterIndexFromList (340 against 324): the original keeps the "track OK" flag in a register compared with 1
//   before the inlined IsRemovedTrack chain (in FromList the flag is even left unset on one path); ours jump-threads it,
//   and the loops are laid out differently. FromList also swaps the Station and range registers.
// - CheckForStationRetune: 544 against 532, not compared in detail. QueueUpTracksForStation: 764 against 676, first
//   draft (the MUSIC case's outro retry loop is a guess).
// - StartTrackPlayback: matches apart from its tail call to UpdateRadioVolumes, which is a short b in the original
//   (follows the function order).
#include "AERadioTrackManager.h"
#include "AEAudioHardware.h"
#include "AEAudioUtility.h"
#include "AudioEngine.h"
#include "AEAudioEnvironment.h"
#include "AEPedSpeechAudioEntity.h"
#include "RadioStations.h"
#include "RadioLookup.h"
#include "../Core/Clock.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/Camera.h"
#include "../Core/player.h"
#include "../Core/Pad.h"
#include "../FrontEnd/WidgetHelpText.h"
#include "../FrontEnd/MobileSettings.h"
#include "../FrontEnd/Widget.h"
#include "../FrontEnd/hud_colour.h"
#include "../Maths/Maths.h"
#include "../Renderer/font.h"
#include "../Text/text.h"
#include "../Vehicles/Vehicle.h"
#include "../skeleton/skeleton.h"
#include <stdio.h>
#include <string.h>

Int32 gnTalkRadioShowLengthsMs[31] = {
    156000, 167000, 178000, 356000, 282000, 400000, 21000,  334000, 272000, 219000, 178000,
    318000, 58000,  80000,  241000, 351000, 128000, 117000, 100000, 112000, 141000, 129000,
    129000, 120000, 46000,  58000,  165000, 355000, 243000, 325000, 351000,
};

Int32 gnRadioStationRestrictedAdverts[13][23] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {70, 71, 72, 77, 94, 95, 103, 106, 107, 120, 121, 122, 125, 127, 128, 129, -1, -1, -1, -1, -1, -1, -1},
    {68, 69, 76, 99, 100, 121, 123, 127, 129, 130, 133, 134, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {76, 78, 92, 112, 118, 119, 122, 123, 126, 128, 130, 132, 133, 134, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {70, 72, 77, 81, 95, 122, 123, 126, 128, 130, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {67, 70, 72, 73, 74, 77, 78, 79, 81, 82, 83, 84, 86, 94, 113, 114, 121, 122, 123, 124, 126, 129, 130},
    {71, 72, 77, 81, 82, 92, 95, 103, 106, 107, 115, 116, 120, 121, 122, 125, 127, 128, 130, -1, -1, -1, -1},
    {70, 71, 73, 74, 75, 77, 78, 79, 86, 94, 113, 114, 121, 122, 127, 128, 129, 133, 134, -1, -1, -1, -1},
    {68, 69, 81, 85, 99, 118, 119, 122, 123, 126, 128, 129, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {70, 72, 75, 76, 78, 92, 95, 103, 115, 116, 121, 123, 126, 129, 130, -1, -1, -1, -1, -1, -1, -1, -1},
    {68, 69, 72, 77, 95, 99, 121, 123, 127, 129, 130, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {66, 68, 69, 74, 78, 99, 110, 133, 134, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};

Int32 gnRadioStationSpecificNewsLookup[13][22] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 344, 341, 343, -1, 340, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, 487, -1, -1, -1, -1, -1, 485, -1, -1, 486, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, 803, -1, -1, -1, -1, -1, 804, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, -1, -1, 1082, -1, -1, -1, -1, -1, -1, 1084, -1, -1, 1085, -1, 1083, -1, -1, -1, -1, -1, -1},
    {1232, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1234, -1, -1, -1, 1233, -1, 1231, -1, -1},
    {-1, -1, -1, -1, -1, -1, 1377, -1, -1, 1379, -1, -1, -1, -1, -1, -1, -1, 1378, -1, -1, -1, -1},
    {-1, -1, -1, -1, -1, -1, -1, 1516, -1, -1, -1, 1518, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    {-1, 1683, 1684, -1, 1681, -1, -1, -1, -1, -1, -1, -1, 1682, -1, -1, -1, -1, -1, -1, -1, -1, 1685},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};

CAERadioTrackManager AERadioTrackManager;

Int8 CAERadioTrackManager::m_nSpecialDJBanterPending;
Int8 CAERadioTrackManager::m_nSpecialDJBanterIndex;
Int8 CAERadioTrackManager::m_nStatsCitiesPassed;
Int8 CAERadioTrackManager::m_nStatsPassedCasino3;
Int8 CAERadioTrackManager::m_nStatsPassedCasino6;
Int8 CAERadioTrackManager::m_nStatsPassedCasino10;
Int8 CAERadioTrackManager::m_nStatsPassedCat1;
Int8 CAERadioTrackManager::m_nStatsPassedDesert1;
Int8 CAERadioTrackManager::m_nStatsPassedDesert3;
Int8 CAERadioTrackManager::m_nStatsPassedDesert5;
Int8 CAERadioTrackManager::m_nStatsPassedDesert8;
Int8 CAERadioTrackManager::m_nStatsPassedDesert10;
Int8 CAERadioTrackManager::m_nStatsPassedFarlie3;
Int8 CAERadioTrackManager::m_nStatsPassedLAFin2;
Int8 CAERadioTrackManager::m_nStatsPassedMansion2;
Int8 CAERadioTrackManager::m_nStatsPassedRyder2;
Int8 CAERadioTrackManager::m_nStatsPassedRiot1;
Int8 CAERadioTrackManager::m_nStatsPassedSCrash1;
Int8 CAERadioTrackManager::m_nStatsPassedStrap4;
Int8 CAERadioTrackManager::m_nStatsPassedSweet2;
Int8 CAERadioTrackManager::m_nStatsPassedTruth2;
Int8 CAERadioTrackManager::m_nStatsPassedVCrash2;
Int8 CAERadioTrackManager::m_nStatsStartedBadlands;
Int8 CAERadioTrackManager::m_nStatsStartedCat2;
Int8 CAERadioTrackManager::m_nStatsStartedCrash1;
Int8 CAERadioTrackManager::m_nStatsLastHitGameClockDays;
Int8 CAERadioTrackManager::m_nStatsLastHitGameClockHours;
UInt8 CAERadioTrackManager::m_nStatsLastHitTimeOutHours;
Int8 CAERadioTrackManager::m_nMusicTrackIndexHistory[14][20];
Int32 CAERadioTrackManager::m_nIdentIndexHistory[14][8];
Int32 CAERadioTrackManager::m_nAdvertIndexHistory[14][40];
Int32 CAERadioTrackManager::m_nDJBanterIndexHistory[14][15];

bool IsRemovedTrack(int index)
{
    return (index >= 294 && index <= 300) | (index >= 513 && index <= 519) | (index >= 527 && index <= 533) |
           (index >= 848 && index <= 854) | (index >= 883 && index <= 889) | (index >= 932 && index <= 938) |
           (index >= 1118 && index <= 1124) | (index >= 1152 && index <= 1157) | (index >= 1301 && index <= 1314) |
           (index >= 1556 && index <= 1569) | (index >= 1706 && index <= 1712) | (index >= 1741 && index <= 1747) |
           (index >= 1754 && index <= 1767) | (index >= 1782 && index <= 1786) | (index >= 1809 && index <= 1813);
}

bool ReplaceTrack(int index, int *newTrack)
{
    if (index >= 294 && index <= 300)
        *newTrack = index - 62;
    else if (index >= 513 && index <= 519)
        *newTrack = index + 57;
    else if (index >= 527 && index <= 533)
        *newTrack = index + 50;
    else if (index >= 848 && index <= 854)
        *newTrack = index + 29;
    else if (index >= 883 && index <= 889)
        *newTrack = index + 35;
    else if (index >= 932 && index <= 938)
        *newTrack = index - 98;
    else if (index >= 1118 && index <= 1124)
        *newTrack = index + 28;
    else if (index >= 1152 && index <= 1157)
        *newTrack = index + 43;
    else if (index >= 1301 && index <= 1307)
        *newTrack = index + 42;
    else if (index >= 1308 && index <= 1314)
        *newTrack = index + 42;
    else if (index >= 1556 && index <= 1569)
        *newTrack = index + 49;
    else if (index >= 1706 && index <= 1712)
        *newTrack = index + 28;
    else if (index >= 1741 && index <= 1747)
        *newTrack = index + 27;
    else if (index >= 1754 && index <= 1767)
        *newTrack = index + 33;
    else if (index >= 1782 && index <= 1786)
        *newTrack = index + 32;
    else if (index >= 1809 && index <= 1813)
        *newTrack = index - 89;
    else if (index == 177)
        *newTrack = 178;
    else if (index == 669)
        *newTrack = 670;
    else
        return false;
    return true;
}

void CAERadioTrackManager::Reset()
{
    m_bStationChangePending = false;
    m_bDisplayNewStationName = false;

    memcpy(m_nStationListenTimes, CStats::GetFullFavoriteRadioStationList(), sizeof(m_nStationListenTimes));

    for (Int8 i = 0; i < NUM_RADIO_STATIONS; i++)
    {
        for (Int32 j = 0; j < 20; j++)
            m_nMusicTrackIndexHistory[i][j] = -1;
        for (Int32 j = 0; j < 8; j++)
            m_nIdentIndexHistory[i][j] = -1;
        for (Int32 j = 0; j < 40; j++)
            m_nAdvertIndexHistory[i][j] = -1;
        for (Int32 j = 0; j < 15; j++)
            m_nDJBanterIndexHistory[i][j] = -1;

        m_StationTrackingList[i].GameTimeWhenStartedMs = -1;
        m_StationTrackingList[i].GameTimeWhenStoppedMs = -1;
        m_StationTrackingList[i].GameClockDaysWhenStopped = -1;
        m_StationTrackingList[i].GameClockHoursWhenStopped = -1;
        m_StationTrackingList[i].OldPlayTimeMs = -1;
        for (Int32 j = 0; j < 3; j++)
        {
            m_StationTrackingList[i].TrackingPeriodsMs[j] = 0;
            m_StationTrackingList[i].OldTrackIDs[j] = -1;
            m_StationTrackingList[i].OldTrackTypes[j] = RADIO_TRACK_TYPE_NONE;
        }

        m_nTracksSinceLastAdvertOrDJList[i] = 0;
    }

    m_RequestedSettings.StationID = CAEAudioUtility::GetRandomNumberInRange(1, 13);
    m_RequestedSettings.BassSetting = 0;
    m_RequestedSettings.TrackFlags = 2;
    for (Int32 i = 0; i < 5; i++)
    {
        m_RequestedSettings.MusicTrackIndices[i] = -1;
        m_RequestedSettings.TrackIDs[i] = -1;
        m_RequestedSettings.TrackTypes[i] = RADIO_TRACK_TYPE_NONE;
    }
    m_RequestedSettings.PlayingTrackType = RADIO_TRACK_TYPE_NONE;
    m_RequestedSettings.PreviousTrackType = RADIO_TRACK_TYPE_NONE;
    m_RequestedSettings.PlayingTrackMusicTrackIndex = -1;
    m_RequestedSettings.PreviousMusicTrackIndex = -1;
    m_RequestedSettings.PlayingTrackID = -1;
    m_RequestedSettings.PreviousTrackID = -1;
    m_RequestedSettings.PlayTime = 0;
    m_RequestedSettings.TrackLengthMs = 0;

    m_ActiveSettings = m_RequestedSettings;

    m_nRetunesPending = 0;
    m_nPreviousRetunesPending = 0;
    m_nLastRetuneTimeMs = 0;
    m_nStationNameDisplayEndTimeMs = 0;
    m_nLastVehicleExitTimeMs = 0;
    m_nLastVehicleExitGameClockDays = -1;
    m_nLastVehicleExitGameClockHours = -1;
    m_nLastVehicleStationID = -1;
    m_bReadyToRetune = false;
    m_bPlayRadioDuringPause = false;
    m_nLastPlayStartTimeMs = 0;
    m_nRetuneStationID = -1;
    m_nRetuneTimeMs = 0;
    m_nScriptRetuneStationID = -1;
    m_bUseRadioAutoRetune = MobileSettings::Get(MS_Autotune);
    m_bUseBassEnhance = true;
    m_nSpecialDJBanterPending = DJ_BANTER_TYPE_NONE;
    m_nSpecialDJBanterIndex = -1;
    m_bPausedLastFrame = false;
    m_bRetuneStartedThisFrame = false;
    m_fDialogueRadioDuckingVolume = 0.0f;
    m_fDialogueRadioDuckingReleaseStep = 0.0f;

    m_nStatsCitiesPassed = 0;
    m_nStatsLastHitGameClockDays = -1;
    m_nStatsLastHitGameClockHours = -1;
    m_nStatsLastHitTimeOutHours = 0xff;
    m_nStatsPassedCasino3 = 0;
    m_nStatsPassedCasino6 = 0;
    m_nStatsPassedCasino10 = 0;
    m_nStatsPassedCat1 = 0;
    m_nStatsPassedDesert1 = 0;
    m_nStatsPassedDesert3 = 0;
    m_nStatsPassedDesert5 = 0;
    m_nStatsPassedDesert8 = 0;
    m_nStatsPassedDesert10 = 0;
    m_nStatsPassedFarlie3 = 0;
    m_nStatsPassedLAFin2 = 0;
    m_nStatsPassedMansion2 = 0;
    m_nStatsPassedRyder2 = 0;
    m_nStatsPassedRiot1 = 0;
    m_nStatsPassedSCrash1 = 0;
    m_nStatsPassedStrap4 = 0;
    m_nStatsPassedSweet2 = 0;
    m_nStatsPassedTruth2 = 0;
    m_nStatsPassedVCrash2 = 0;
    m_nStatsStartedBadlands = 0;
    m_nStatsStartedCat2 = 0;
    m_nStatsStartedCrash1 = 0;
}

void CAERadioTrackManager::ResetStatistics()
{
    m_nStatsCitiesPassed = 0;
    m_nStatsLastHitGameClockDays = -1;
    m_nStatsLastHitGameClockHours = -1;
    m_nStatsLastHitTimeOutHours = 0xff;
    m_nStatsPassedCasino3 = 0;
    m_nStatsPassedCasino6 = 0;
    m_nStatsPassedCasino10 = 0;
    m_nStatsPassedCat1 = 0;
    m_nStatsPassedDesert1 = 0;
    m_nStatsPassedDesert3 = 0;
    m_nStatsPassedDesert5 = 0;
    m_nStatsPassedDesert8 = 0;
    m_nStatsPassedDesert10 = 0;
    m_nStatsPassedFarlie3 = 0;
    m_nStatsPassedLAFin2 = 0;
    m_nStatsPassedMansion2 = 0;
    m_nStatsPassedRyder2 = 0;
    m_nStatsPassedRiot1 = 0;
    m_nStatsPassedSCrash1 = 0;
    m_nStatsPassedStrap4 = 0;
    m_nStatsPassedSweet2 = 0;
    m_nStatsPassedTruth2 = 0;
    m_nStatsPassedVCrash2 = 0;
    m_nStatsStartedBadlands = 0;
    m_nStatsStartedCat2 = 0;
    m_nStatsStartedCrash1 = 0;
}

void CAERadioTrackManager::StartRadio(Int8 Station, Int8 BassSetting, float BassFactor, Bool8 bSkipTrack)
{
    Station = MIN(Station, RS_OFF);

    if (CTimer::m_UserPause || CTimer::m_CodePause)
    {
        m_bPlayRadioDuringPause = true;
        if (IsRadioOn() && Station == m_ActiveSettings.StationID)
        {
            m_StationTrackingList[Station].GameTimeWhenStartedMs = CTimer::GetCurrentTimeInPauseMode();
            return;
        }
    }
    else if (IsRadioOn())
        return;

    if (Station <= RS_MP3 && AudioEngine.IsAmbienceTrackActive())
    {
        if (!(CTimer::m_UserPause || CTimer::m_CodePause) && AudioEngine.DoesAmbienceTrackOverrideRadio())
        {
            AudioEngine.ReportFrontendAudioEvent(35, 0.0f, 1.0f);
            return;
        }
        AudioEngine.StopAmbienceTrack(false);
    }

    m_RequestedSettings.StationID = Station;
    m_RequestedSettings.BassSetting = BassSetting;
    m_RequestedSettings.BassFactor = BassFactor;

    if (Station > RS_MP3)
    {
        for (Int32 i = 0; i < 5; i++)
        {
            m_RequestedSettings.TrackIDs[i] = -1;
            m_RequestedSettings.TrackTypes[i] = RADIO_TRACK_TYPE_NONE;
            m_RequestedSettings.MusicTrackIndices[i] = -1;
        }
    }
    else if (m_StationTrackingList[Station].GameTimeWhenStoppedMs < 0 || !TrackRadioStation(Station, bSkipTrack))
    {
        ChooseTracksForStation(m_RequestedSettings.StationID);
        m_RequestedSettings.PlayTime = CAEAudioUtility::GetRandomNumberInRange(0, 300000);
    }

    m_bStationChangePending = true;
    switch (m_nRadioStatus)
    {
    case RADIO_STARTING:
    case RADIO_WAITING_TO_PLAY:
    case RADIO_PLAYING:
        m_nRadioStatus = RADIO_STOPPING;
        break;
    }

    m_StationTrackingList[m_RequestedSettings.StationID].GameTimeWhenStartedMs = -1;
}

void CAERadioTrackManager::StartRadio(tVehicleAudioSettings *pSettings)
{
    if (pSettings->RadioType == 3)
        StartRadio(RS_POLICE_BAND, pSettings->BassSetting, pSettings->BassFactor, false);
    else if (pSettings->RadioType == 0)
    {
        if (m_bUseRadioAutoRetune && m_nLastVehicleStationID >= 0 &&
            m_nLastVehicleStationID != pSettings->RadioStation && m_nLastVehicleStationID != RS_POLICE_BAND &&
            m_nLastVehicleStationID != RS_OFF && CTimer::GetTimeInMilliseconds() <= m_nLastVehicleExitTimeMs + 60000)
        {
            if (m_nLastVehicleExitGameClockHours >= 0 && m_nLastVehicleExitGameClockDays >= 0)
            {
                Int32 nDays = CClock::GetGameClockDays() - m_nLastVehicleExitGameClockDays;
                if (nDays < 0)
                {
                    Int8 nMonth = CClock::GetGameClockMonths() - 1;
                    if (nMonth < 0)
                        nMonth += 12;
                    nDays += CClock::daysInMonth[nMonth];
                }
                Int32 nHours = CClock::GetGameClockHours() + nDays * 24 - m_nLastVehicleExitGameClockHours;
                if (nHours <= 5)
                {
                    AudioEngine.ReportFrontendAudioEvent(34, 0.0f, 1.0f);
                    StartRadio(m_nLastVehicleStationID, pSettings->BassSetting, pSettings->BassFactor, false);
                    return;
                }
            }
        }
        StartRadio(pSettings->RadioStation, pSettings->BassSetting, pSettings->BassFactor, false);
    }
}

void CAERadioTrackManager::StopRadio(tVehicleAudioSettings *pSettings, Bool8 bForceStop)
{
    switch (m_nRadioStatus)
    {
    case RADIO_STARTING:
    case RADIO_WAITING_TO_PLAY:
    case RADIO_PLAYING:
        if ((CTimer::m_UserPause || CTimer::m_CodePause) && !bForceStop)
        {
        }
        else
            m_nRadioStatus = RADIO_STOPPING;

        for (Int32 i = 0; i < 3; i++)
        {
            m_StationTrackingList[m_ActiveSettings.StationID].TrackingPeriodsMs[i] = 0;
            m_StationTrackingList[m_ActiveSettings.StationID].OldPlayTimeMs = -1;
            m_StationTrackingList[m_ActiveSettings.StationID].OldTrackIDs[i] = -1;
            m_StationTrackingList[m_ActiveSettings.StationID].OldTrackTypes[i] = RADIO_TRACK_TYPE_NONE;
        }

        m_StationTrackingList[m_ActiveSettings.StationID].GameTimeWhenStoppedMs = CTimer::GetTimeInMilliseconds();
        m_StationTrackingList[m_ActiveSettings.StationID].GameClockDaysWhenStopped = CClock::GetGameClockDays();
        m_StationTrackingList[m_ActiveSettings.StationID].GameClockHoursWhenStopped = CClock::GetGameClockHours();

        if (m_StationTrackingList[m_ActiveSettings.StationID].GameTimeWhenStartedMs >= 0 &&
            m_ActiveSettings.StationID != RS_POLICE_BAND && m_ActiveSettings.StationID != RS_OFF)
        {
            m_nStationListenTimes[m_ActiveSettings.StationID] +=
                CTimer::GetCurrentTimeInPauseMode() -
                m_StationTrackingList[m_ActiveSettings.StationID].GameTimeWhenStartedMs;
        }

        if (m_ActiveSettings.StationID == RS_OFF)
        {
            m_StationTrackingList[m_ActiveSettings.StationID].TrackingPeriodsMs[0] = 0;
        }
        else
        {
            m_StationTrackingList[m_ActiveSettings.StationID].TrackingPeriodsMs[0] =
                m_ActiveSettings.TrackLengthMs - 100 - m_ActiveSettings.PlayTime;

            switch (m_ActiveSettings.PlayingTrackType)
            {
            case RADIO_TRACK_TYPE_IDENT:
            case RADIO_TRACK_TYPE_ADVERT:
            case RADIO_TRACK_TYPE_DJ:
            case RADIO_TRACK_TYPE_OUTRO:
                m_StationTrackingList[m_ActiveSettings.StationID].OldPlayTimeMs = m_ActiveSettings.PlayTime;
                m_StationTrackingList[m_ActiveSettings.StationID].OldTrackIDs[0] = m_ActiveSettings.PlayingTrackID;
                m_StationTrackingList[m_ActiveSettings.StationID].OldTrackTypes[0] = m_ActiveSettings.PlayingTrackType;
                break;
            case RADIO_TRACK_TYPE_INTRO:
                if (m_ActiveSettings.StationID == RS_TALK)
                    m_StationTrackingList[m_ActiveSettings.StationID].TrackingPeriodsMs[1] =
                        gnTalkRadioShowLengthsMs[m_ActiveSettings.MusicTrackIndices[0]];
                else
                    m_StationTrackingList[m_ActiveSettings.StationID].TrackingPeriodsMs[1] = 150000;
                m_StationTrackingList[m_ActiveSettings.StationID].TrackingPeriodsMs[2] = 5000;
                m_StationTrackingList[m_ActiveSettings.StationID].OldPlayTimeMs = m_ActiveSettings.PlayTime;
                if (m_ActiveSettings.TrackIDs[0] == m_ActiveSettings.PlayingTrackID)
                {
                    for (Int32 i = 0; i < 3; i++)
                    {
                        m_StationTrackingList[m_ActiveSettings.StationID].OldTrackIDs[i] = m_ActiveSettings.TrackIDs[i];
                        m_StationTrackingList[m_ActiveSettings.StationID].OldTrackTypes[i] =
                            m_ActiveSettings.TrackTypes[i];
                    }
                }
                else
                {
                    m_StationTrackingList[m_ActiveSettings.StationID].OldTrackIDs[0] = m_ActiveSettings.PlayingTrackID;
                    m_StationTrackingList[m_ActiveSettings.StationID].OldTrackTypes[0] =
                        m_ActiveSettings.PlayingTrackType;
                    for (Int32 i = 1; i < 3; i++)
                    {
                        m_StationTrackingList[m_ActiveSettings.StationID].OldTrackIDs[i] =
                            m_ActiveSettings.TrackIDs[i - 1];
                        m_StationTrackingList[m_ActiveSettings.StationID].OldTrackTypes[i] =
                            m_ActiveSettings.TrackTypes[i - 1];
                    }
                }
                break;
            case RADIO_TRACK_TYPE_MUSIC:
            case RADIO_TRACK_TYPE_USER:
                m_StationTrackingList[m_ActiveSettings.StationID].TrackingPeriodsMs[1] = 5000;
                m_StationTrackingList[m_ActiveSettings.StationID].OldPlayTimeMs = m_ActiveSettings.PlayTime;
                if (m_ActiveSettings.TrackIDs[0] == m_ActiveSettings.PlayingTrackID)
                {
                    for (Int32 i = 0; i < 2; i++)
                    {
                        m_StationTrackingList[m_ActiveSettings.StationID].OldTrackIDs[i] = m_ActiveSettings.TrackIDs[i];
                        m_StationTrackingList[m_ActiveSettings.StationID].OldTrackTypes[i] =
                            m_ActiveSettings.TrackTypes[i];
                    }
                }
                else
                {
                    m_StationTrackingList[m_ActiveSettings.StationID].OldTrackIDs[0] = m_ActiveSettings.PlayingTrackID;
                    m_StationTrackingList[m_ActiveSettings.StationID].OldTrackTypes[0] =
                        m_ActiveSettings.PlayingTrackType;
                    m_StationTrackingList[m_ActiveSettings.StationID].OldTrackIDs[1] = m_ActiveSettings.TrackIDs[0];
                    m_StationTrackingList[m_ActiveSettings.StationID].OldTrackTypes[1] = m_ActiveSettings.TrackTypes[0];
                }
                break;
            }
        }
        break;
    }

    m_bStationChangePending = false;
    m_bPlayRadioDuringPause = false;

    if ((CTimer::m_UserPause || CTimer::m_CodePause) && !bForceStop)
    {
        m_nRetuneStationID = -1;
        m_nRetuneTimeMs = 0;
    }

    if (pSettings)
    {
        m_nRetunesPending = 0;
        m_nPreviousRetunesPending = 0;
        m_nScriptRetuneStationID = -1;
        m_bDisplayNewStationName = false;
        m_bRetuneStartedThisFrame = false;
        AudioEngine.ReportFrontendAudioEvent(35, 0.0f, 1.0f);

        if (m_ActiveSettings.StationID == -1)
            m_ActiveSettings.StationID = RS_OFF;

        pSettings->RadioStation = m_ActiveSettings.StationID;
        pSettings->BassSetting = m_ActiveSettings.BassSetting;

        if (IsRadioOn())
        {
            m_nLastVehicleExitTimeMs = CTimer::GetTimeInMilliseconds();
            m_nLastVehicleExitGameClockDays = CClock::GetGameClockDays();
            m_nLastVehicleExitGameClockHours = CClock::GetGameClockHours();
            m_nLastVehicleStationID = m_ActiveSettings.StationID;
        }

        if (m_ActiveSettings.StationID == RS_POLICE_BAND)
            m_ActiveSettings.StationID = CAEAudioUtility::GetRandomNumberInRange(1, 13);
    }
    else if (bForceStop)
    {
        m_nRetunesPending = 0;
        m_nPreviousRetunesPending = 0;
        m_bRetuneStartedThisFrame = false;
    }
}

void CAERadioTrackManager::RetuneRadio(Int8 Station)
{
    if (Station == RS_MP3)
        Station = RS_OFF;

    if (CTimer::m_UserPause || CTimer::m_CodePause)
    {
        m_nRetuneStationID = Station;
        m_nRetuneTimeMs = CTimer::GetCurrentTimeInPauseMode();
    }
    else
        m_nScriptRetuneStationID = Station;
}

void CAERadioTrackManager::SetRadioAutoRetuneOnOff(Bool8 On)
{
    m_bUseRadioAutoRetune = On;
}

void CAERadioTrackManager::SetBassEnhanceOnOff(Bool8 On)
{
    m_bUseBassEnhance = On;

    if (m_nRadioStatus == RADIO_PLAYING)
        SetBassSetting(m_ActiveSettings.BassSetting, m_ActiveSettings.BassFactor);
}

void CAERadioTrackManager::SetBassSetting(Int8 Setting, float BassFactor)
{
    m_RequestedSettings.BassSetting = Setting;
    m_ActiveSettings.BassSetting = Setting;
    m_RequestedSettings.BassFactor = BassFactor;
    m_ActiveSettings.BassFactor = BassFactor;

    if (m_bUseBassEnhance)
        AEAudioHardware.SetBassSetting(Setting, BassFactor);
    else
        AEAudioHardware.SetBassSetting(0, BassFactor);
}

void CAERadioTrackManager::InitialiseRadioStationID(Int8 Station)
{
    m_RequestedSettings.StationID = Station;
    m_ActiveSettings.StationID = Station;
}

Bool8 CAERadioTrackManager::IsRadioOn()
{
    if (m_nRadioStatus == RADIO_STOPPED && !m_bStationChangePending && m_nRetunesPending == 0 &&
        m_nPreviousRetunesPending == 0)
        return false;
    return true;
}

Bool8 CAERadioTrackManager::HasRadioRetuneJustStarted()
{
    return m_bRetuneStartedThisFrame;
}

GxtChar *CAERadioTrackManager::GetRadioStationName(Int8 Station)
{
    if (Station > RS_POLICE_BAND)
    {
        char KeyName[8];
        GetRadioStationNameKey(Station, KeyName);
        return TheText.Get(KeyName);
    }
    return NULL;
}

void CAERadioTrackManager::GetRadioStationNameKey(Int8 Station, char *KeyName)
{
    if (Station == RS_OFF)
        strcpy(KeyName, "FEA_NON");
    else if (Station == RS_MP3)
        strcpy(KeyName, "FEA_MP3");
    else
        sprintf(KeyName, "FEA_R%d", Station - 1);
}

Int32 *CAERadioTrackManager::GetRadioStationListenTimes()
{
    return m_nStationListenTimes;
}

void CAERadioTrackManager::DisplayRadioStationName()
{
    if (!CTimer::m_UserPause && !CTimer::m_CodePause && !TheCamera.m_WideScreenOn && FindPlayerVehicle(-1, false) &&
        FindPlayerVehicle(-1, false)->GetVehicleType() != VEHICLE_TYPE_BMX &&
        FindPlayerVehicle(-1, false)->GetVehicleType() != VEHICLE_TYPE_TRAIN)
    {
        if (m_bDisplayNewStationName && IsVehicleRadioActive())
        {
            m_nStationNameDisplayEndTimeMs = CTimer::GetTimeInMilliseconds() + 2500;
            m_bDisplayNewStationName = false;
        }

        if (CTimer::GetTimeInMilliseconds() < m_nStationNameDisplayEndTimeMs)
        {
            Int32 nStation = m_RequestedSettings.StationID + m_nRetunesPending;
            if (nStation == RS_MP3)
                nStation += m_nRetunesPending;
            if (nStation != RS_POLICE_BAND)
            {
                if (nStation <= 0)
                    nStation += RS_OFF;
                else if (nStation > RS_OFF)
                    nStation -= RS_OFF;
                Int8 Station = nStation;

                GxtChar *pName = GetRadioStationName(Station);
                CFont::SetFontStyle(2);
                CFont::SetJustify(false);
                CFont::SetBackground(false, false);
                CFont::SetWrapx(RsGlobal.screenWidth);
                CFont::SetScale(RsGlobal.screenHeight / 448.0f * 0.9f);
                CFont::SetProportional(true);
                CFont::SetOrientation(1);
                CFont::SetRightJustifyWrap(0.0f);
                CFont::SetEdge(1);
                CFont::SetDropColor(CRGBA(0, 0, 0, 255));
                if (m_nRetunesPending || m_nPreviousRetunesPending)
                    CFont::SetColor(HudColour.GetRGBA(9));
                else
                    CFont::SetColor(HudColour.GetRGBA(7));
                CFont::PrintString(
                    IsWideAspect() ? 100.0f : 0.0f,
                    CMaths::Min(RsGlobal.screenHeight / -448.0f * 20.0f + RsGlobal.screenHeight,
                                RsGlobal.screenHeight - RsGlobal.screenHeight * 0.0f - CFont::GetHeight(false)),
                    pName);
                CFont::RenderFontBuffer();
            }
        }
    }
}

Int8 CAERadioTrackManager::GetCurrentRadioStationID()
{
    if (m_ActiveSettings.StationID == -1)
        return RS_OFF;
    return m_ActiveSettings.StationID;
}

void CAERadioTrackManager::PlayRadioAnnouncement(UInt32 AnnouncementID)
{
}

void CAERadioTrackManager::StartTrackPlayback()
{
    AEAudioHardware.SetChannelFlags(m_nHardwareClientHandle, 0, 0x37);
    AEAudioHardware.StartTrackPlayback();
    UpdateRadioVolumes();
}

void CAERadioTrackManager::UpdateRadioVolumes()
{
    float fVolume;
    float fFinalVolume;

    if ((CTimer::m_UserPause || CTimer::m_CodePause) && m_bPlayRadioDuringPause)
        fFinalVolume = -4.0f;
    else
    {
        if (CTimer::GetIsSlowMotionActive())
            fVolume = -100.0f;
        else if (TheCamera.m_WideScreenOn)
            fVolume = -16.0f;
        else
        {
            fVolume = -4.0f;
            if (AEAudioHardware.GetEffectsMasterScalingFactor() > 0.0f &&
                AEAudioHardware.GetMusicMasterScalingFactor() > 0.0f)
            {
                Bool8 bDuck = CAEPedSpeechAudioEntity::s_bForceAudible;
                if (!bDuck)
                {
                    for (UInt8 Slot = 0; Slot < 2; Slot++)
                    {
                        if (!AudioEngine.IsMissionAudioSampleFinished(Slot) &&
                            AudioEngine.GetMissionAudioEvent(Slot) != 0xffff)
                        {
                            CVector *pPosition = AudioEngine.GetMissionAudioPosition(Slot);
                            if (!pPosition)
                            {
                                bDuck = true;
                                break;
                            }
                            CVector RelativePosition;
                            CAEAudioEnvironment::GetPositionRelativeToCamera(&RelativePosition, pPosition);
                            if (RelativePosition.Magnitude() <= 15.0f)
                            {
                                bDuck = true;
                                break;
                            }
                        }
                    }
                }

                if (bDuck)
                {
                    m_fDialogueRadioDuckingVolume =
                        CMaths::Min(20.0f * CMaths::Log10(AEAudioHardware.GetEffectsMasterScalingFactor() /
                                                          AEAudioHardware.GetMusicMasterScalingFactor()) -
                                        9.0f,
                                    0.0f);
                    m_fDialogueRadioDuckingReleaseStep = m_fDialogueRadioDuckingVolume / -50.0f;
                    fVolume = m_fDialogueRadioDuckingVolume + -4.0f;
                }
                else if (m_fDialogueRadioDuckingVolume < 0.0f)
                {
                    m_fDialogueRadioDuckingVolume =
                        CMaths::Min(m_fDialogueRadioDuckingVolume + m_fDialogueRadioDuckingReleaseStep, 0.0f);
                    fVolume = m_fDialogueRadioDuckingVolume + -4.0f;
                }
            }
        }

        if (AudioEngine.IsAmbienceRadioActive())
            fFinalVolume = fVolume + -20.0f;
        else
            fFinalVolume = fVolume;
    }

    if (m_bUseBassEnhance)
    {
        switch (m_ActiveSettings.BassSetting)
        {
        case BASS_BOOST:
            fFinalVolume += -2.0f;
            break;
        case BASS_CUT:
            fFinalVolume += 1.5f;
            break;
        }
    }

    AEAudioHardware.SetChannelVolume(m_nHardwareClientHandle, 0, fFinalVolume, false);
}

void CAERadioTrackManager::CheckForStationRetune()
{
    if (m_ActiveSettings.StationID == RS_POLICE_BAND)
        return;

    m_bRetuneStartedThisFrame = false;

    if ((m_nRadioStatus < RADIO_STOPPING || m_bStationChangePending || m_nRetunesPending || m_nPreviousRetunesPending ||
         m_ActiveSettings.StationID == RS_OFF) &&
        !AudioEngine.GetCutsceneTrackStatus() && IsVehicleRadioActive())
    {
        if (CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio()->RadioType != 0)
            return;

        if (m_nScriptRetuneStationID >= 0)
        {
            m_nPreviousRetunesPending = m_nRetunesPending;
            m_nRetunesPending = m_nScriptRetuneStationID - m_RequestedSettings.StationID;
            m_nScriptRetuneStationID = -1;
            m_bDisplayNewStationName = true;
            m_nLastRetuneTimeMs = CTimer::GetTimeInMilliseconds();
            m_bRetuneStartedThisFrame = true;
        }
        else if (CPad::GetPad(0)->NextStationJustUp() == true)
        {
            CWidgetHelpText::ConditionSatisfied(0x40);
            m_nPreviousRetunesPending = m_nRetunesPending;
            m_nRetunesPending++;
            m_bDisplayNewStationName = true;
            m_nLastRetuneTimeMs = CTimer::GetTimeInMilliseconds();
            m_bRetuneStartedThisFrame = true;
        }
        else if (CPad::GetPad(0)->LastStationJustUp() == true)
        {
            CWidgetHelpText::ConditionSatisfied(0x40);
            m_nPreviousRetunesPending = m_nRetunesPending;
            m_nRetunesPending--;
            m_bDisplayNewStationName = true;
            m_nLastRetuneTimeMs = CTimer::GetTimeInMilliseconds();
            m_bRetuneStartedThisFrame = true;
        }
    }

    if (m_nRetunesPending || m_nPreviousRetunesPending)
    {
        Int8 Station = m_RequestedSettings.StationID + m_nRetunesPending;
        if (Station < 1)
            Station += RS_OFF;
        else if (Station > RS_OFF)
            Station -= RS_OFF;

        if (Station == RS_MP3)
        {
            if (m_nRetunesPending < 1)
                Station--;
            else
                Station++;
        }

        if (Station == RS_OFF)
        {
            StopRadio(NULL, false);
            AudioEngine.ReportFrontendAudioEvent(38, 0.0f, 1.0f);
            AudioEngine.ReportFrontendAudioEvent(35, 0.0f, 1.0f);
            StartRadio(RS_OFF, m_ActiveSettings.BassSetting, m_ActiveSettings.BassFactor, false);
            m_nRetunesPending = 0;
            m_nPreviousRetunesPending = 0;
        }
        else
        {
            if (m_ActiveSettings.StationID == RS_OFF)
            {
                AudioEngine.ReportFrontendAudioEvent(37, 0.0f, 1.0f);
                m_ActiveSettings.StationID = -1;
            }
            StopRadio(NULL, false);
            AudioEngine.ReportFrontendAudioEvent(34, 0.0f, 1.0f);
            if (CTimer::GetTimeInMilliseconds() > m_nLastRetuneTimeMs + 1500 &&
                CTimer::GetTimeInMilliseconds() >
                    m_nLastPlayStartTimeMs + (TheCamera.GetAverageCameraSpeed() > 0.9f ? 4000 : 2000))
            {
                StartRadio(Station, m_ActiveSettings.BassSetting, m_ActiveSettings.BassFactor, false);
                m_nRetunesPending = 0;
                m_nPreviousRetunesPending = 0;
            }
        }
    }
}

void CAERadioTrackManager::CheckForStationRetuneDuringPause()
{
    if (m_ActiveSettings.StationID == RS_POLICE_BAND && IsRadioOn())
        return;

    if (m_nRetuneStationID == RS_OFF)
    {
        AudioEngine.ReportFrontendAudioEvent(38, 0.0f, 1.0f);
        AudioEngine.ReportFrontendAudioEvent(35, 0.0f, 1.0f);
        StartRadio(RS_OFF, m_ActiveSettings.BassSetting, m_ActiveSettings.BassFactor, false);
        m_nRetuneStationID = -1;
    }
    else if (m_nRetuneStationID >= 0)
    {
        if (m_ActiveSettings.StationID == RS_OFF)
        {
            AudioEngine.ReportFrontendAudioEvent(37, 0.0f, 1.0f);
            m_ActiveSettings.StationID = -1;
        }
        AudioEngine.StopRadio(NULL, true);
        AudioEngine.ReportFrontendAudioEvent(34, 0.0f, 1.0f);
        if (CTimer::GetCurrentTimeInPauseMode() > m_nRetuneTimeMs + 700)
        {
            StartRadio(m_nRetuneStationID, m_ActiveSettings.BassSetting, m_ActiveSettings.BassFactor, false);
            m_nRetuneStationID = -1;
        }
    }
}

Bool8 CAERadioTrackManager::QueueUpTracksForStation(Int8 Station, Int8 *pTrackIndex, Int8 TrackType,
                                                    tRadioSettings *pSettings)
{
    switch (TrackType)
    {
    case RADIO_TRACK_TYPE_MUSIC:
    {
        pSettings->MusicTrackIndices[*pTrackIndex] = ChooseMusicTrackIndex(Station);
        pSettings->TrackIDs[*pTrackIndex] = gRadioMusicTracks[Station][pSettings->MusicTrackIndices[*pTrackIndex]];
        pSettings->TrackTypes[*pTrackIndex] = RADIO_TRACK_TYPE_MUSIC;
        (*pTrackIndex)++;
        pSettings->MusicTrackIndices[*pTrackIndex] = pSettings->MusicTrackIndices[*pTrackIndex - 1];
        Int32 nTries = 0;
        do
        {
            pSettings->TrackIDs[*pTrackIndex] = CAEAudioUtility::GetRandomNumberInRange(
                gRadioMusicOutros[Station][pSettings->MusicTrackIndices[*pTrackIndex]][0],
                gRadioMusicOutros[Station][pSettings->MusicTrackIndices[*pTrackIndex]][1]);
            if (!IsRemovedTrack(pSettings->TrackIDs[*pTrackIndex]))
                break;
            if (++nTries >= 12)
            {
                pSettings->TrackIDs[*pTrackIndex] = -1;
                break;
            }
        } while (true);
        pSettings->TrackTypes[*pTrackIndex] = RADIO_TRACK_TYPE_OUTRO;
        (*pTrackIndex)++;
        return true;
    }
    case RADIO_TRACK_TYPE_INTRO:
        if (Station == RS_MP3)
            return false;
        pSettings->MusicTrackIndices[*pTrackIndex] = ChooseMusicTrackIndex(Station);
        pSettings->TrackIDs[*pTrackIndex] = CAEAudioUtility::GetRandomNumberInRange(
            gRadioMusicIntros[Station][pSettings->MusicTrackIndices[*pTrackIndex]][0],
            gRadioMusicIntros[Station][pSettings->MusicTrackIndices[*pTrackIndex]][1]);
        pSettings->TrackTypes[*pTrackIndex] = RADIO_TRACK_TYPE_INTRO;
        (*pTrackIndex)++;
        pSettings->MusicTrackIndices[*pTrackIndex] = pSettings->MusicTrackIndices[*pTrackIndex - 1];
        pSettings->TrackIDs[*pTrackIndex] = gRadioMusicTracks[Station][pSettings->MusicTrackIndices[*pTrackIndex]];
        pSettings->TrackTypes[*pTrackIndex] = RADIO_TRACK_TYPE_MUSIC;
        (*pTrackIndex)++;
        pSettings->MusicTrackIndices[*pTrackIndex] = pSettings->MusicTrackIndices[*pTrackIndex - 1];
        pSettings->TrackIDs[*pTrackIndex] = CAEAudioUtility::GetRandomNumberInRange(
            gRadioMusicOutros[Station][pSettings->MusicTrackIndices[*pTrackIndex]][0],
            gRadioMusicOutros[Station][pSettings->MusicTrackIndices[*pTrackIndex]][1]);
        pSettings->TrackTypes[*pTrackIndex] = RADIO_TRACK_TYPE_OUTRO;
        (*pTrackIndex)++;
        return true;
    case RADIO_TRACK_TYPE_OUTRO:
        if (Station == RS_MP3)
            return false;
        pSettings->MusicTrackIndices[*pTrackIndex] = ChooseMusicTrackIndex(Station);
        pSettings->TrackIDs[*pTrackIndex] = CAEAudioUtility::GetRandomNumberInRange(
            gRadioMusicOutros[Station][pSettings->MusicTrackIndices[*pTrackIndex]][0],
            gRadioMusicOutros[Station][pSettings->MusicTrackIndices[*pTrackIndex]][1]);
        pSettings->TrackTypes[*pTrackIndex] = RADIO_TRACK_TYPE_OUTRO;
        (*pTrackIndex)++;
        return true;
    case RADIO_TRACK_TYPE_IDENT:
        if (Station == RS_MP3)
            return false;
        pSettings->TrackIDs[*pTrackIndex] = ChooseIdentIndex(Station);
        if (pSettings->TrackIDs[*pTrackIndex] == -1)
            return false;
        pSettings->TrackTypes[*pTrackIndex] = RADIO_TRACK_TYPE_IDENT;
        (*pTrackIndex)++;
        return true;
    case RADIO_TRACK_TYPE_ADVERT:
        pSettings->TrackIDs[*pTrackIndex] = ChooseAdvertIndex(Station);
        pSettings->TrackTypes[*pTrackIndex] = RADIO_TRACK_TYPE_ADVERT;
        (*pTrackIndex)++;
        return true;
    case RADIO_TRACK_TYPE_DJ:
        if (Station == RS_MP3)
            return false;
        pSettings->TrackIDs[*pTrackIndex] = ChooseDJBanterIndex(Station);
        if (pSettings->TrackIDs[*pTrackIndex] == -1)
            return false;
        pSettings->TrackTypes[*pTrackIndex] = RADIO_TRACK_TYPE_DJ;
        (*pTrackIndex)++;
        return true;
    }
    return false;
}

Int8 CAERadioTrackManager::ChooseMusicTrackIndex(Int8 Station)
{
    if (Station == RS_TALK)
        return ChooseTalkRadioShow();

    Int8 Index;
    Bool8 bTrackOK;
    Int32 nTries = 0;
    do
    {
        Index = CAEAudioUtility::GetRandomNumberInRange(0, gRadioNumMusicTracksPerStation[Station] - 1);
        bTrackOK = true;
        if (nTries++ < gRadioNumMusicTracksPerStation[Station] && gRadioNumMusicTracksPerStation[Station] >= 3)
        {
            for (Int8 i = 0; i < MIN(20, gRadioNumMusicTracksPerStation[Station] - 2); i++)
            {
                if (m_nMusicTrackIndexHistory[Station][i] == Index)
                {
                    bTrackOK = false;
                    break;
                }
            }
        }
    } while (!bTrackOK || IsRemovedTrack(gRadioMusicTracks[Station][Index]));

    return Index;
}

Int32 CAERadioTrackManager::ChooseIdentIndex(Int8 Station)
{
    if (gRadioIdents[Station][0] == 1922)
        return -1;

    Int32 Index;
    Bool8 bTrackOK;
    Int32 nTries = 0;
    do
    {
        do
        {
            Index = CAEAudioUtility::GetRandomNumberInRange(gRadioIdents[Station][0], gRadioIdents[Station][1]);
        } while (Station == RS_MODERN_HIP_HOP && Index == 1100 && CStats::GetStatValue(338) == 0.0f);

        bTrackOK = true;
        if (nTries++ < gRadioIdents[Station][1] - gRadioIdents[Station][0] &&
            gRadioIdents[Station][1] - gRadioIdents[Station][0] >= 2)
        {
            for (Int32 i = 0; i < MIN(8, gRadioIdents[Station][1] - gRadioIdents[Station][0] - 1); i++)
            {
                if (m_nIdentIndexHistory[Station][i] == Index)
                {
                    bTrackOK = false;
                    break;
                }
            }
        }
    } while (!bTrackOK || IsRemovedTrack(Index));

    return Index;
}

Int32 CAERadioTrackManager::ChooseAdvertIndex(Int8 Station)
{
    Int32 Index;
    Bool8 bTrackOK;
    Int32 nTries = 0;
    do
    {
        Index = CAEAudioUtility::GetRandomNumberInRange(gRadioAdverts[0], gRadioAdverts[1]);

        bTrackOK = true;
        for (Int32 i = 0; i < 23; i++)
        {
            if (gnRadioStationRestrictedAdverts[Station][i] == Index)
            {
                bTrackOK = false;
                break;
            }
        }

        if (bTrackOK && nTries++ < 40)
        {
            for (Int32 i = 0; i < 40; i++)
            {
                if (m_nAdvertIndexHistory[Station][i] == Index)
                {
                    bTrackOK = false;
                    break;
                }
            }
        }
    } while (!bTrackOK || IsRemovedTrack(Index));

    return Index;
}

Int32 CAERadioTrackManager::ChooseDJBanterIndexFromList(Int8 Station, int (*DJBanterList)[2])
{
    if (DJBanterList[Station][0] == 1922)
        return -1;

    Int32 nRange = DJBanterList[Station][1] - DJBanterList[Station][0];
    Int32 nStart = CAEAudioUtility::GetRandomNumberInRange(0, nRange);

    for (Int32 i = 0; i <= nRange; i++)
    {
        Int32 Index = (i + nStart) % (nRange + 1) + DJBanterList[Station][0];
        Bool8 bTrackOK;
        // the original reads gRadioDJBanterGN here whatever list it was given, and leaves bTrackOK unset when the
        // history isn't checked
        if (i < 15 && gRadioDJBanterGN[Station][1] - gRadioDJBanterGN[Station][0] >= 2)
        {
            bTrackOK = true;
            for (Int32 j = 0; j < MIN(15, gRadioDJBanterGN[Station][1] - gRadioDJBanterGN[Station][0] - 1); j++)
            {
                if (m_nDJBanterIndexHistory[Station][j] == Index)
                {
                    bTrackOK = false;
                    break;
                }
            }
        }
        if (bTrackOK == true && !IsRemovedTrack(Index))
            return Index;
    }

    return -1;
}

void CAERadioTrackManager::AddMusicTrackIndexToHistory(Int8 Station, Int8 MusicTrackIndex)
{
    if (MusicTrackIndex >= 0 && m_nMusicTrackIndexHistory[Station][0] != MusicTrackIndex)
    {
        for (Int32 i = 19; i > 0; i--)
            m_nMusicTrackIndexHistory[Station][i] = m_nMusicTrackIndexHistory[Station][i - 1];
        m_nMusicTrackIndexHistory[Station][0] = MusicTrackIndex;
        m_nTracksSinceLastAdvertOrDJList[Station]++;
    }
}

void CAERadioTrackManager::AddIdentIndexToHistory(Int8 Station, Int32 IdentIndex)
{
    if (m_nIdentIndexHistory[Station][0] != IdentIndex)
    {
        for (Int32 i = 7; i > 0; i--)
            m_nIdentIndexHistory[Station][i] = m_nIdentIndexHistory[Station][i - 1];
        m_nIdentIndexHistory[Station][0] = IdentIndex;
    }
}

void CAERadioTrackManager::AddAdvertIndexToHistory(Int8 Station, Int32 AdvertIndex)
{
    if (m_nAdvertIndexHistory[Station][0] != AdvertIndex)
    {
        for (Int32 i = 39; i > 0; i--)
            m_nAdvertIndexHistory[Station][i] = m_nAdvertIndexHistory[Station][i - 1];
        m_nAdvertIndexHistory[Station][0] = AdvertIndex;
        m_nTracksSinceLastAdvertOrDJList[Station] = 0;
    }
}

void CAERadioTrackManager::AddDJBanterIndexToHistory(Int8 Station, Int32 DJBanterIndex)
{
    if (m_nDJBanterIndexHistory[Station][0] != DJBanterIndex)
    {
        for (Int32 i = 14; i > 0; i--)
            m_nDJBanterIndexHistory[Station][i] = m_nDJBanterIndexHistory[Station][i - 1];
        m_nDJBanterIndexHistory[Station][0] = DJBanterIndex;
        m_nTracksSinceLastAdvertOrDJList[Station] = 0;
    }
}

void CAERadioTrackManager::CheckForPause()
{
    float fFrequency;
    Bool8 bPaused;
    if (CTimer::m_UserPause || CTimer::m_CodePause)
    {
        fFrequency = !m_bPlayRadioDuringPause ? 0.0f : 1.0f;
        bPaused = true;
    }
    else if (IsVehicleRadioActive() || AudioEngine.IsAmbienceRadioActive())
    {
        fFrequency = 1.0f;
        bPaused = false;
    }
    else
    {
        StopRadio(NULL, false);
        AudioEngine.ReportFrontendAudioEvent(35, 0.0f, 1.0f);
        m_bPausedLastFrame = false;
        return;
    }
    m_bPausedLastFrame = bPaused;
    AEAudioHardware.SetChannelFrequencyScalingFactor(m_nHardwareClientHandle, 0, fFrequency);
}

Bool8 CAERadioTrackManager::IsVehicleRadioActive()
{
    tVehicleAudioSettings *pSettings = CAEVehicleAudioEntity::StaticGetPlayerVehicleAudioSettingsForRadio();
    if (pSettings)
    {
        if (pSettings->RadioType == 0 || pSettings->RadioType == 2 || pSettings->RadioType == 3)
            return true;
    }
    return false;
}
