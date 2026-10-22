// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "AEStreamThread.h"
#include "IOPAudioRPC.h"
#include "../Core/dma.h"
#include "../../OSWrapper/OAL/Soft/AL/alc.h"

class CAEAudioChannel;
class CAEMP3BankLoader;
class CAEMP3TrackLoader;
class CAEStreamingChannel;
class CVector;

class CAEAudioHardware
{
    Bool8 m_bInitialised;
    Bool8 m_bEffectsLoadingDisabled;
    Bool8 m_bLoudestFrontendSoundWasSmoothDucking;
    Bool8 m_bLoudestOverallSoundWasSmoothDucking;
    Bool8 m_bHardwareMixing;
    Int8 m_nReverbEnvironment;
    Int16 m_nRequestedChannelSoundFlagsList[30];
    Int32 m_nReverbDepth;
    UInt16 m_nAvailableChannels;
    UInt16 m_nNumAudioChannels;
    UInt16 m_ClientChannelAllocationList[30];
    float m_fRequestedChannelVolumeList[30];
    float m_fLinearChannelVolumeList[30];
    float m_fRequestedChannelFrequencyScalingFactors[30];
    float m_fMusicMasterScalingFactor;
    float m_fEffectsMasterScalingFactor;
    float m_fMusicFaderScalingFactor;
    float m_fEffectsFaderScalingFactor;
    float m_fStreamFaderScalingFactor;
    float m_fNonStreamFaderScalingFactor;
    float m_fLoudestFrontendSoundVolumeLastFrame;
    float m_fLoudestOverallSoundVolumeLastFrame;
    tVirtualChannelSettings m_VirtualChannelSettings;
    Int16 m_VirtualChannelLoopTimes[300];
    Int16 m_VirtualChannelSoundLengths[300];
    int m_nBassSetting;
    float m_fBassFactor;
    CAEMP3BankLoader *m_pBankLoader;
    CAEMP3TrackLoader *m_pTrackLoader;
    ALCdevice *alDevice;
    ALCcontext *alContext;
    CAEStreamingChannel *m_pStreamingChannel;
    CAEStreamThread m_streamThread;
    CAEAudioChannel *m_pPhysicalAudioChannels[30];
    tBeatInfo gBeatInfo;
    Int8 m_cTrackFlags;
public:
    CAEAudioHardware();
    ~CAEAudioHardware() {}
    Bool8 Initialise();
    void Terminate();
    void Service();
    UInt16 GetNumAvailableChannels();
    Int16 AllocateChannels(UInt16 NumChannels);
    void SetMusicMasterScalingFactor(float fScalingFactor);
    void SetEffectsMasterScalingFactor(float fScalingFactor);
    void SetMusicFaderScalingFactor(float fScalingFactor);
    void SetEffectsFaderScalingFactor(float fScalingFactor);
    float GetEffectsMasterScalingFactor();
    float GetMusicMasterScalingFactor();
    float GetEffectsFaderScalingFactor();
    void SetStreamFaderScalingFactor(float fScalingFactor);
    void SetNonStreamFaderScalingFactor(float fScalingFactor);
    float GetSoundHeadroom(UInt16 SoundID, Int16 BankSlotID);
    void GetChannelPlayTimes(Int16 ClientHandle, Int16 *pPlayTimes);
    void GetVirtualChannelSoundLengths(Int16 *pSoundLengths);
    void GetVirtualChannelSoundLoopStartTimes(Int16 *pSoundLoopStartTimes);
    long int GetTrackPlayTime();
    long int GetTrackLengthMs();
    int GetActiveTrackID();
    int GetPlayingTrackID();
    void GetBeatInfo(tBeatInfo *pComplexBeatInfo);
    void LoadSoundBank(UInt16 BankID, Int16 BankSlotID);
    Bool8 IsSoundBankLoaded(UInt16 BankID, Int16 BankSlotID);
    UInt8 GetSoundBankLoadingStatus(UInt16 BankID, Int16 BankSlotID);
    void LoadSound(UInt16 BankID, UInt16 SoundID, Int16 BankSlotID);
    Bool8 IsSoundLoaded(UInt16 BankID, UInt16 SoundID, Int16 BankSlotID);
    UInt8 GetSoundLoadingStatus(UInt16 BankID, UInt16 SoundID, Int16 BankSlotID);
    void PlaySound(Int16 ClientHandle, UInt16 Channel, UInt16 SoundID, UInt16 BankSlotID, Int16 StartOffsetMs,
                   Int16 SoundFlags, float FrequencyFac);
    void StopSound(Int16 ClientHandle, UInt16 Channel);
    void SetChannelVolume(Int16 ClientHandle, UInt16 Channel, float fVolume, Bool8 bInvertPhase);
    void SetChannelPosition(Int16 ClientHandle, UInt16 Channel, CVector *pPosition, Bool8 bForceFront);
    void SetChannelFrequencyScalingFactor(Int16 ClientHandle, UInt16 Channel, float fScalingFactor);
    void RequestVirtualChannelSoundInfo(UInt16 VirtualChannel, UInt16 SoundID, UInt16 BankSlotID);
    void PlayTrack(unsigned int TrackID, int NextTrackID, unsigned int StartOffsetMs, char TrackFlags, bool bUserTrack,
                   bool bUserNextTrack);
    void StopTrack();
    void DisableEffectsLoading();
    void EnableEffectsLoading();
    void StartTrackPlayback();
    void SetBassSetting(Int8 bassSetting, float fScalingFactor);
    void SetChannelFlags(Int16 ClientHandle, UInt16 Channel, Int16 flags);
    void DisableBassEq();
    void EnableBassEq();
    Bool8 IsInitialised();
    Bool8 IsStreamingFromDVD();
    char GetDVDDriveLetter();
    Bool8 CheckDVD();
    void PauseAllSounds();
    void ResumeAllSounds();
    void SetHRTF(int value);
    void PauseOpenAL(int value);
private:
    int GetActualNumberOfHardwareChannels();
    void InitialiseReverb();
    void RescaleChannelVolumes();
    void ApplyChannelPositions();
    void UpdateReverbEnvironment();
    void InitOpenALListener();
};

extern CAEAudioHardware AEAudioHardware;
