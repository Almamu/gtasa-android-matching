// Not matching yet (55 of 58 functions match with `tools/funcdiff.py`; build it from `src/Code/Audio/` to check):
// - CAEAudioHardware::RescaleChannelVolumes: 888 bytes against 892. The final channel loop reads
//   m_pPhysicalAudioChannels as base + index and spills &m_fMusicFaderScalingFactor in the original (ours reaches both
//   arrays through one pointer), and the 0x2/0x20 flag selects come out with the opposite polarity (ternaries,
//   negations and if/else tried).
// - GetBeatInfo: same size; the two backwards copy loops into BeatWindow test their exits in another beq/blt order.
// - ResumeAllSounds: only its tail call's offset to RescaleChannelVolumes.
// The HEADER-TEMP declarations at the top (CAEMP3BankLoader stand-in, OpenAL, SetFlags/SetSmoothFadeLimit inlines)
// belong in their headers once this builds from src/.
#include "AEAudioHardware.h"
#include <string.h>
#include "AEAudioChannel.h"
#include "AEAudioUtility.h"
#include "AEMP3TrackLoader.h"
#include "AESmoothFadeThread.h"
#include "AEStaticChannel.h"
#include "AEStreamingChannel.h"
#include "OALManagement.h"
#include "../Maths/Maths.h"
#include "../../OSWrapper/OAL/Soft/AL/al.h"
#include "../../OSWrapper/OS_BASE/OS/OSMutex.h"

// HEADER-TEMP: AEMP3BankLoader.h (no hand-written header yet)
class CAEMP3BankLoader
{
    char m_data[0x30];  // CAEBankLoader's members, bankIsLoading, zipFiles, bankSlots

public:
    CAEMP3BankLoader();
    virtual ~CAEMP3BankLoader();
    Bool8 Initialise();
    void LoadSoundBank(UInt16 BankID, Int16 BankSlotID);
    Bool8 IsSoundBankLoaded(UInt16 BankID, Int16 BankSlotID);
    float GetSoundHeadroom(UInt16 SoundID, Int16 BankSlotID);
    UInt8 GetSoundBankLoadingStatus(UInt16 BankID, Int16 BankSlotID);
    void LoadSound(UInt16 BankID, UInt16 SoundID, Int16 BankSlotID);
    Bool8 IsSoundLoaded(UInt16 BankID, UInt16 SoundID, Int16 BankSlotID);
    UInt8 GetSoundLoadingStatus(UInt16 BankID, UInt16 SoundID, Int16 BankSlotID);
    OALBuffer *GetSoundBuffer(UInt16 SoundID, Int16 BankSlotID, UInt16 *frequency);
    int GetLoopOffset(UInt16 SoundID, Int16 BankSlotID);
    void UpdateVirtualChannels(tVirtualChannelSettings *pSettings, Int16 *pSoundLengths, Int16 *pLoopTimes);
    void Service();
};

// HEADER-TEMP: inline in the original's headers (AEAudioChannel.h:65, AESmoothFadeThread.h:84)
inline void CAEAudioChannel::SetFlags(UInt32 dwFlags)
{
    m_dwFlags = dwFlags;
}

inline void CAESmoothFadeThread::SetSmoothFadeLimit(int nSmoothFades)
{
    m_nSmoothFades = nSmoothFades;
}

// HEADER-TEMP: missing from the partial OpenAL headers (AL/al.h, AL/alc.h; OpenAL 1.1 API) and ALc.c
#define AL_VELOCITY 0x1006
#define AL_ORIENTATION 0x100F
#define AL_NONE 0
#define ALC_FREQUENCY 0x1007
extern "C"
{
    ALCdevice *alcOpenDevice(const ALCchar *devicename);
    ALCcontext *alcCreateContext(ALCdevice *device, const ALCint *attrlist);
    ALCboolean alcMakeContextCurrent(ALCcontext *context);
    void alcDestroyContext(ALCcontext *context);
    ALCboolean alcCloseDevice(ALCdevice *device);
    void alListenerf(ALenum param, ALfloat value);
    void alListener3f(ALenum param, ALfloat value1, ALfloat value2, ALfloat value3);
    void alListenerfv(ALenum param, const ALfloat *values);
    void alDistanceModel(ALenum distanceModel);
}
void AudioSetHRTF(ALCdevice *device, int value);
void PauseOpenSLES(ALCdevice *Device, int value);

CAEAudioHardware AEAudioHardware;

CAESmoothFadeThread AESmoothFadeThread;

CAEAudioHardware::CAEAudioHardware()
{
    for (int i = 0; i < 30; i++)
    {
        m_ClientChannelAllocationList[i] = 0;
        m_fRequestedChannelVolumeList[i] = -1000.0f;
        m_nRequestedChannelSoundFlagsList[i] = 0;
        m_fRequestedChannelFrequencyScalingFactors[i] = 1.0f;
    }

    for (int i = 0; i < 300; i++)
    {
        m_VirtualChannelSettings.BankSlotIDs[i] = -1;
        m_VirtualChannelSettings.SoundIDs[i] = -1;
    }

    m_nAvailableChannels = 0;

    m_fMusicMasterScalingFactor = 1.0f;
    m_fEffectsMasterScalingFactor = 1.0f;
    m_fMusicFaderScalingFactor = 1.0f;
    m_fEffectsFaderScalingFactor = 1.0f;
    m_fStreamFaderScalingFactor = 1.0f;
    m_fNonStreamFaderScalingFactor = 1.0f;

    m_nReverbEnvironment = -1;
    m_nReverbDepth = -10000;

    m_bEffectsLoadingDisabled = false;
    m_bInitialised = false;
}

int CAEAudioHardware::GetActualNumberOfHardwareChannels()
{
    return 32;
}

Bool8 CAEAudioHardware::Initialise()
{
    m_pBankLoader = new CAEMP3BankLoader;
    m_pTrackLoader = new CAEMP3TrackLoader;

    if (!m_pBankLoader->Initialise())
        return false;

    if (m_pTrackLoader->Initialise() != true)
        return false;

    InitOpenALListener();

    m_pStreamingChannel = new CAEStreamingChannel(0);
    m_pStreamingChannel->Initialise();

    int actualNumHardwareChannels = GetActualNumberOfHardwareChannels();

    m_nNumAudioChannels = actualNumHardwareChannels - 7;
    m_bHardwareMixing = true;

    AESmoothFadeThread.SetSmoothFadeLimit(actualNumHardwareChannels - m_nNumAudioChannels);

    for (int i = 1; i < m_nNumAudioChannels; i++)
        m_pPhysicalAudioChannels[i] = new CAEStaticChannel(i, m_bHardwareMixing, 16);

    m_pPhysicalAudioChannels[0] = m_pStreamingChannel;
    m_pPhysicalAudioChannels[0]->SetVolume(-100.0f);

    m_nRequestedChannelSoundFlagsList[0] = 55;

    AESmoothFadeThread.Initialise();
    AESmoothFadeThread.Start();

    m_streamThread.Initialise(m_pStreamingChannel);
    m_streamThread.Start();

    m_nAvailableChannels = m_nNumAudioChannels;

    m_bInitialised = true;

    return true;
}

void CAEAudioHardware::SetHRTF(int value)
{
    if (alDevice)
        AudioSetHRTF(alDevice, value);
}

void CAEAudioHardware::PauseOpenAL(int value)
{
    if (alDevice)
        PauseOpenSLES(alDevice, value);
}

void CAEAudioHardware::InitOpenALListener()
{
    static const ALint context_attribs[3] = {ALC_FREQUENCY, 22050, 0};

    alDevice = alcOpenDevice(NULL);
    alContext = alcCreateContext(alDevice, context_attribs);
    alcMakeContextCurrent(alContext);

    alListenerf(AL_GAIN, 0.5f);
    alListener3f(AL_POSITION, 0.0f, 0.0f, 0.0f);
    alListener3f(AL_VELOCITY, 0.0f, 0.0f, 0.0f);
    float orientation[6] = {0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    alListenerfv(AL_ORIENTATION, orientation);
    alDistanceModel(AL_NONE);

    trashMutex = OS_MutexCreate("OALTrash");
}

void CAEAudioHardware::Terminate()
{
    m_bInitialised = false;

    m_streamThread.Stop();
    AESmoothFadeThread.Stop();

    m_streamThread.WaitForExit();
    AESmoothFadeThread.WaitForExit();

    for (UInt32 i = 0; i < 30; i++)
    {
        if (m_pPhysicalAudioChannels[i])
        {
            delete m_pPhysicalAudioChannels[i];
            m_pPhysicalAudioChannels[i] = NULL;
        }
    }

    if (m_pBankLoader)
    {
        delete m_pBankLoader;
        m_pBankLoader = NULL;
    }
    if (m_pTrackLoader)
    {
        delete m_pTrackLoader;
        m_pTrackLoader = NULL;
    }

    alcMakeContextCurrent(NULL);
    alcDestroyContext(alContext);
    alcCloseDevice(alDevice);
}

void CAEAudioHardware::Service()
{
    OALService();

    RescaleChannelVolumes();

    for (int i = 1; i < m_nNumAudioChannels; i++)
        m_pPhysicalAudioChannels[i]->SynchPlayback();

    for (int i = 1; i < m_nNumAudioChannels; i++)
        m_pPhysicalAudioChannels[i]->Service();

    m_pBankLoader->UpdateVirtualChannels(&m_VirtualChannelSettings, m_VirtualChannelSoundLengths,
                                         m_VirtualChannelLoopTimes);
    m_pBankLoader->Service();

    m_streamThread.Check();
}

void CAEAudioHardware::PlaySound(Int16 ClientHandle, UInt16 Channel, UInt16 SoundID, UInt16 BankSlotID,
                                 Int16 StartOffsetMs, Int16 SoundFlags, float FrequencyFac)
{
    UInt32 numBytes;
    UInt16 freq, channel;
    void *buf;
    int loopStartOffset;
    long int SoundLengthMs;

    if (ClientHandle >= 0 && Channel < m_ClientChannelAllocationList[ClientHandle])
    {
        OALBuffer *oalBuffer = m_pBankLoader->GetSoundBuffer(SoundID, BankSlotID, &freq);
        if (oalBuffer)
        {
            loopStartOffset = m_pBankLoader->GetLoopOffset(SoundID, BankSlotID);

            channel = ClientHandle + Channel;

            if (channel <= 30)
            {
                if (((CAEStaticChannel *)m_pPhysicalAudioChannels[channel])
                        ->SetAudioBuffer(oalBuffer, SoundID, BankSlotID, loopStartOffset, freq))
                {
                    StartOffsetMs = StartOffsetMs > 0 ? StartOffsetMs : 0;

                    SoundLengthMs = m_pPhysicalAudioChannels[channel]->GetLength();

                    if (StartOffsetMs > 0 && (SoundFlags & 8))
                        StartOffsetMs = (Int16)CMaths::Floor((float)StartOffsetMs / 100.0f * SoundLengthMs);

                    if (StartOffsetMs > SoundLengthMs)
                        StartOffsetMs = SoundLengthMs;

                    m_pPhysicalAudioChannels[channel]->Play(StartOffsetMs, SoundFlags, FrequencyFac);

                    m_nRequestedChannelSoundFlagsList[ClientHandle + Channel] = SoundFlags;
                    m_pPhysicalAudioChannels[channel]->SetFlags(SoundFlags);
                }
            }
        }
    }
}

UInt16 CAEAudioHardware::GetNumAvailableChannels()
{
    return m_nAvailableChannels;
}

void CAEAudioHardware::GetChannelPlayTimes(Int16 ClientHandle, Int16 *pPlayTimes)
{
    UInt32 firstChannel = ClientHandle;
    UInt32 numChannels = m_ClientChannelAllocationList[ClientHandle];
    UInt32 idx;

    if (pPlayTimes)
    {
        for (UInt32 i = firstChannel; i < firstChannel + numChannels - 1; i++)
            *pPlayTimes++ = m_pPhysicalAudioChannels[i]->GetPlayTime();
    }
}

void CAEAudioHardware::SetChannelVolume(Int16 ClientHandle, UInt16 Channel, float fVolume, Bool8 bInvertPhase)
{
    if (ClientHandle >= 0 && Channel < m_ClientChannelAllocationList[ClientHandle])
        m_fRequestedChannelVolumeList[ClientHandle + Channel] = fVolume;
}

void CAEAudioHardware::LoadSoundBank(UInt16 BankID, Int16 BankSlotID)
{
    if (!m_bEffectsLoadingDisabled)
        m_pBankLoader->LoadSoundBank(BankID, BankSlotID);
}

Bool8 CAEAudioHardware::IsSoundBankLoaded(UInt16 BankID, Int16 BankSlotID)
{
    return m_pBankLoader->IsSoundBankLoaded(BankID, BankSlotID);
}

UInt8 CAEAudioHardware::GetSoundBankLoadingStatus(UInt16 BankID, Int16 BankSlotID)
{
    return m_pBankLoader->GetSoundBankLoadingStatus(BankID, BankSlotID);
}

void CAEAudioHardware::StopSound(Int16 ClientHandle, UInt16 Channel)
{
    if (ClientHandle >= 0 && Channel < m_ClientChannelAllocationList[ClientHandle])
    {
        if (m_pPhysicalAudioChannels[ClientHandle + Channel])
            m_pPhysicalAudioChannels[ClientHandle + Channel]->Stop();
    }
}

void CAEAudioHardware::SetChannelPosition(Int16 ClientHandle, UInt16 Channel, CVector *pPosition, Bool8 bForceFront)
{
    if (ClientHandle >= 0 && Channel < m_ClientChannelAllocationList[ClientHandle])
    {
        if (m_pPhysicalAudioChannels[ClientHandle + Channel])
            m_pPhysicalAudioChannels[ClientHandle + Channel]->SetPosition(pPosition);
    }
}

void CAEAudioHardware::SetChannelFrequencyScalingFactor(Int16 ClientHandle, UInt16 Channel, float fScalingFactor)
{
    if (ClientHandle >= 0 && Channel < m_ClientChannelAllocationList[ClientHandle])
        m_fRequestedChannelFrequencyScalingFactors[ClientHandle + Channel] = fScalingFactor;
}

void CAEAudioHardware::RescaleChannelVolumes()
{
    Bool8 bLoudestIsSmoothDucking = false, bLoudestFrontendIsSmoothDucking = false;
    Int16 SoundLengthMs;
    int Channel;
    float fLoudest = 0.0f, fLoudestFrontend = 0.0f, fTotalCompressableVolume = 0.0f;
    float fTotalUncompressableVolume = 0.0f, fCompressedHardwareScalingFactor = 0.0f;
    float fCompressionContribution;

    for (Channel = 0; Channel < m_nNumAudioChannels; Channel++)
    {
        if (m_pPhysicalAudioChannels[Channel] && m_pPhysicalAudioChannels[Channel]->IsSoundPlaying())
        {
            if (m_fRequestedChannelVolumeList[Channel] > fLoudest)
            {
                fLoudest = m_fRequestedChannelVolumeList[Channel];
                bLoudestIsSmoothDucking = (m_nRequestedChannelSoundFlagsList[Channel] & 0x80) != 0;
            }

            if (m_nRequestedChannelSoundFlagsList[Channel] & 1)
            {
                if (m_fRequestedChannelVolumeList[Channel] > fLoudestFrontend)
                {
                    fLoudestFrontend = m_fRequestedChannelVolumeList[Channel];
                    bLoudestFrontendIsSmoothDucking = (m_nRequestedChannelSoundFlagsList[Channel] & 0x80) != 0;
                }
            }
        }
        else
            m_fRequestedChannelVolumeList[Channel] = -100.0f;
    }

    if (fLoudest < m_fLoudestOverallSoundVolumeLastFrame)
    {
        if (m_bLoudestOverallSoundWasSmoothDucking)
        {
            if (m_fLoudestOverallSoundVolumeLastFrame - 0.5f > fLoudest)
            {
                fLoudest = m_fLoudestOverallSoundVolumeLastFrame - 0.5f;
                bLoudestIsSmoothDucking = true;
            }
        }
        else
            fLoudest = CMaths::Max(m_fLoudestOverallSoundVolumeLastFrame - 1.2f, fLoudest);
    }

    if (fLoudestFrontend < m_fLoudestFrontendSoundVolumeLastFrame)
    {
        if (m_bLoudestFrontendSoundWasSmoothDucking)
        {
            if (m_fLoudestFrontendSoundVolumeLastFrame - 0.5f > fLoudestFrontend)
            {
                fLoudestFrontend = m_fLoudestFrontendSoundVolumeLastFrame - 0.5f;
                bLoudestFrontendIsSmoothDucking = true;
            }
        }
        else
            fLoudestFrontend = CMaths::Max(m_fLoudestFrontendSoundVolumeLastFrame - 1.2f, fLoudestFrontend);
    }

    for (Channel = 0; Channel < m_nNumAudioChannels; Channel++)
    {
        if (!(m_nRequestedChannelSoundFlagsList[Channel] & 4))
            m_fRequestedChannelVolumeList[Channel] -=
                (m_nRequestedChannelSoundFlagsList[Channel] & 1) ? fLoudestFrontend : fLoudest;
        else
            m_fRequestedChannelVolumeList[Channel] = CMaths::Min(m_fRequestedChannelVolumeList[Channel], 0.0f);

        m_fLinearChannelVolumeList[Channel] = CMaths::Pow(10.0f, m_fRequestedChannelVolumeList[Channel] / 20.0f);

        if (m_nRequestedChannelSoundFlagsList[Channel] & 2)
            fTotalUncompressableVolume += m_fLinearChannelVolumeList[Channel];
        else if ((m_nRequestedChannelSoundFlagsList[Channel] & 0x40) && m_pPhysicalAudioChannels[Channel] &&
                 m_pPhysicalAudioChannels[Channel]->GetPlayTime() > -1)
        {
            SoundLengthMs = m_pPhysicalAudioChannels[Channel]->GetLength();
            fCompressionContribution = m_fLinearChannelVolumeList[Channel] *
                                       (SoundLengthMs - m_pPhysicalAudioChannels[Channel]->GetPlayTime()) /
                                       SoundLengthMs;
            if (fCompressionContribution < 0.0f)
                fCompressionContribution = 0.0f;
            else if (fCompressionContribution > m_fLinearChannelVolumeList[Channel])
                fCompressionContribution = m_fLinearChannelVolumeList[Channel];
            fTotalCompressableVolume += fCompressionContribution;
        }
        else
            fTotalCompressableVolume += m_fLinearChannelVolumeList[Channel];
    }

    m_fLoudestFrontendSoundVolumeLastFrame = fLoudestFrontend;
    m_fLoudestOverallSoundVolumeLastFrame = fLoudest;
    m_bLoudestFrontendSoundWasSmoothDucking = bLoudestFrontendIsSmoothDucking;
    m_bLoudestOverallSoundWasSmoothDucking = bLoudestIsSmoothDucking;

    if (fTotalCompressableVolume == 0.0f)
        fCompressedHardwareScalingFactor = 0.0f;
    else
    {
        fCompressedHardwareScalingFactor = fTotalUncompressableVolume * -0.8f + 3.0f;
        fCompressedHardwareScalingFactor = fCompressedHardwareScalingFactor * 16383.0f / fTotalCompressableVolume;
    }

    fCompressedHardwareScalingFactor = CMaths::Min(fCompressedHardwareScalingFactor, 16383.0f);

    for (Channel = 0; Channel < m_nNumAudioChannels; Channel++)
    {
        m_fLinearChannelVolumeList[Channel] *=
            (m_nRequestedChannelSoundFlagsList[Channel] & 2) ? 16383.0f : fCompressedHardwareScalingFactor;

        m_fLinearChannelVolumeList[Channel] *= (m_nRequestedChannelSoundFlagsList[Channel] & 0x10)
                                                   ? m_fMusicMasterScalingFactor * m_fMusicFaderScalingFactor
                                                   : m_fEffectsMasterScalingFactor * m_fEffectsFaderScalingFactor;

        m_fLinearChannelVolumeList[Channel] *= (m_nRequestedChannelSoundFlagsList[Channel] & 0x20)
                                                   ? m_fStreamFaderScalingFactor
                                                   : m_fNonStreamFaderScalingFactor;

        if (m_fLinearChannelVolumeList[Channel] == 0.0f)
        {
            if (m_pPhysicalAudioChannels[Channel])
                m_pPhysicalAudioChannels[Channel]->SetVolume(-100.0f);
        }
        else
        {
            if (m_pPhysicalAudioChannels[Channel])
                m_pPhysicalAudioChannels[Channel]->SetVolume(
                    CAEAudioUtility::AudioLog10(m_fLinearChannelVolumeList[Channel] / 16383.0f) * 20.0f);
        }

        if (m_pPhysicalAudioChannels[Channel])
            m_pPhysicalAudioChannels[Channel]->SetFrequencyScalingFactor(
                m_fRequestedChannelFrequencyScalingFactors[Channel]);
    }
}

void CAEAudioHardware::UpdateReverbEnvironment()
{
}

float CAEAudioHardware::GetSoundHeadroom(UInt16 SoundID, Int16 BankSlotID)
{
    return m_pBankLoader->GetSoundHeadroom(SoundID, BankSlotID);
}

void CAEAudioHardware::EnableEffectsLoading()
{
    m_bEffectsLoadingDisabled = false;
}

void CAEAudioHardware::DisableEffectsLoading()
{
    m_bEffectsLoadingDisabled = true;
}

void CAEAudioHardware::RequestVirtualChannelSoundInfo(UInt16 VirtualChannel, UInt16 SoundID, UInt16 BankSlotID)
{
    if (VirtualChannel < 300)
    {
        m_VirtualChannelSettings.BankSlotIDs[VirtualChannel] = BankSlotID;
        m_VirtualChannelSettings.SoundIDs[VirtualChannel] = SoundID;
    }
}

void CAEAudioHardware::GetVirtualChannelSoundLengths(Int16 *pSoundLengths)
{
    memcpy(pSoundLengths, m_VirtualChannelSoundLengths, sizeof(m_VirtualChannelSoundLengths));
}

void CAEAudioHardware::GetVirtualChannelSoundLoopStartTimes(Int16 *pSoundLoopStartTimes)
{
    memcpy(pSoundLoopStartTimes, m_VirtualChannelLoopTimes, sizeof(m_VirtualChannelLoopTimes));
}

void CAEAudioHardware::LoadSound(UInt16 BankID, UInt16 SoundID, Int16 BankSlotID)
{
    if (!m_bEffectsLoadingDisabled)
        m_pBankLoader->LoadSound(BankID, SoundID, BankSlotID);
}

Bool8 CAEAudioHardware::IsSoundLoaded(UInt16 BankID, UInt16 SoundID, Int16 BankSlotID)
{
    return m_pBankLoader->IsSoundLoaded(BankID, SoundID, BankSlotID);
}

UInt8 CAEAudioHardware::GetSoundLoadingStatus(UInt16 BankID, UInt16 SoundID, Int16 BankSlotID)
{
    return m_pBankLoader->GetSoundLoadingStatus(BankID, SoundID, BankSlotID);
}

void CAEAudioHardware::PlayTrack(unsigned int TrackID, int NextTrackID, unsigned int StartOffsetMs, char TrackFlags,
                                 bool bUserTrack, bool bUserNextTrack)
{
    m_cTrackFlags = TrackFlags;

    m_streamThread.PlayTrack(TrackID, NextTrackID, StartOffsetMs, TrackFlags, bUserTrack, bUserNextTrack);
}

void CAEAudioHardware::StartTrackPlayback()
{
    m_pStreamingChannel->Play(0, m_cTrackFlags, 1.0f);
}

void CAEAudioHardware::StopTrack()
{
    m_streamThread.StopTrack();
}

long int CAEAudioHardware::GetTrackPlayTime()
{
    return m_streamThread.GetTrackPlayTime();
}

long int CAEAudioHardware::GetTrackLengthMs()
{
    return m_streamThread.GetTrackLengthMs();
}

int CAEAudioHardware::GetActiveTrackID()
{
    return m_streamThread.GetActiveTrackID();
}

int CAEAudioHardware::GetPlayingTrackID()
{
    return m_streamThread.GetPlayingTrackID();
}

void CAEAudioHardware::GetBeatInfo(tBeatInfo *pComplexBeatInfo)
{
    if (GetActiveTrackID() == -1 || !m_pStreamingChannel->GetActiveTrackHeader())
    {
        gBeatInfo.bBeatInfoPresent = false;
        memset(gBeatInfo.BeatWindow, 0, sizeof(gBeatInfo.BeatWindow));
        *pComplexBeatInfo = gBeatInfo;
        return;
    }

    tTrackHeader *header = (tTrackHeader *)m_pStreamingChannel->GetActiveTrackHeader();

    tBeatInfoBeat *pTrackBeatInfo = header->BeatInfoList;

    int PlayTimeMs = GetTrackPlayTime();

    int BeatIndex, BeatIndex2;
    int LastBeatIndex;

    if (PlayTimeMs < 0 || pTrackBeatInfo[0].Time < 0)
    {
        if (PlayTimeMs != -7)
        {
            gBeatInfo.bBeatInfoPresent = false;
            memset(gBeatInfo.BeatWindow, 0, sizeof(gBeatInfo.BeatWindow));
        }
    }
    else
    {
        LastBeatIndex = gBeatInfo.BeatNumber;
        if (LastBeatIndex >= 0)
            PlayTimeMs = CMaths::Max(PlayTimeMs - 50, 0.0f);

        gBeatInfo.bBeatInfoPresent = true;
        gBeatInfo.BeatTypeThisFrame = 0;
        gBeatInfo.BeatNumber = -1;

        memset(gBeatInfo.BeatWindow, 0, sizeof(gBeatInfo.BeatWindow));

        BeatIndex = 0;
        while (pTrackBeatInfo[BeatIndex].Time < PlayTimeMs)
        {
            if (pTrackBeatInfo[BeatIndex].Type < 1)
                break;
            BeatIndex++;
        }

        if (pTrackBeatInfo[BeatIndex].Type > 0)
        {
            if (BeatIndex != LastBeatIndex && BeatIndex >= 1)
                gBeatInfo.BeatTypeThisFrame = pTrackBeatInfo[BeatIndex - 1].Type;

            for (BeatIndex2 = 1; BeatIndex2 <= 10 && BeatIndex - BeatIndex2 >= 0; BeatIndex2++)
            {
                gBeatInfo.BeatWindow[10 - BeatIndex2].Time = pTrackBeatInfo[BeatIndex - BeatIndex2].Time - PlayTimeMs;
                gBeatInfo.BeatWindow[10 - BeatIndex2].Type = pTrackBeatInfo[BeatIndex - BeatIndex2].Type;
            }

            for (BeatIndex2 = 0; BeatIndex2 < 10 && BeatIndex + BeatIndex2 < 1000; BeatIndex2++)
            {
                if (pTrackBeatInfo[BeatIndex + BeatIndex2].Type > 0)
                {
                    gBeatInfo.BeatWindow[10 + BeatIndex2].Time =
                        pTrackBeatInfo[BeatIndex + BeatIndex2].Time - PlayTimeMs;
                    gBeatInfo.BeatWindow[10 + BeatIndex2].Type = pTrackBeatInfo[BeatIndex + BeatIndex2].Type;
                }
            }

            gBeatInfo.BeatNumber = BeatIndex;
        }
        else if (BeatIndex >= 1)
        {
            for (BeatIndex2 = 1; BeatIndex2 <= 10 && BeatIndex - BeatIndex2 >= 0; BeatIndex2++)
            {
                gBeatInfo.BeatWindow[10 - BeatIndex2].Time = pTrackBeatInfo[BeatIndex - BeatIndex2].Time - PlayTimeMs;
                gBeatInfo.BeatWindow[10 - BeatIndex2].Type = pTrackBeatInfo[BeatIndex - BeatIndex2].Type;
            }
        }
    }

    *pComplexBeatInfo = gBeatInfo;
}

void CAEAudioHardware::SetBassSetting(Int8 bassSetting, float fScalingFactor)
{
    m_nBassSetting = bassSetting;
    m_fBassFactor = fScalingFactor;

    m_pStreamingChannel->SetBassEQ(bassSetting, fScalingFactor);
}

void CAEAudioHardware::DisableBassEq()
{
    m_pStreamingChannel->SetBassEQ(0, 0.0f);
}

void CAEAudioHardware::EnableBassEq()
{
    m_pStreamingChannel->SetBassEQ(m_nBassSetting, m_fBassFactor);
}

void CAEAudioHardware::SetChannelFlags(Int16 ClientHandle, UInt16 Channel, Int16 flags)
{
    if (ClientHandle >= 0 && Channel < m_ClientChannelAllocationList[ClientHandle])
        m_nRequestedChannelSoundFlagsList[ClientHandle + Channel] = flags;
}

void CAEAudioHardware::SetMusicMasterScalingFactor(float fScalingFactor)
{
    m_fMusicMasterScalingFactor = fScalingFactor;
}

void CAEAudioHardware::SetEffectsMasterScalingFactor(float fScalingFactor)
{
    m_fEffectsMasterScalingFactor = fScalingFactor;
}

void CAEAudioHardware::SetMusicFaderScalingFactor(float fScalingFactor)
{
    m_fMusicFaderScalingFactor = fScalingFactor;
}

void CAEAudioHardware::SetEffectsFaderScalingFactor(float fScalingFactor)
{
    m_fEffectsFaderScalingFactor = fScalingFactor;
}

float CAEAudioHardware::GetEffectsMasterScalingFactor()
{
    return m_fEffectsMasterScalingFactor;
}

float CAEAudioHardware::GetMusicMasterScalingFactor()
{
    return m_fMusicMasterScalingFactor;
}

float CAEAudioHardware::GetEffectsFaderScalingFactor()
{
    return m_fEffectsFaderScalingFactor;
}

void CAEAudioHardware::SetStreamFaderScalingFactor(float fScalingFactor)
{
    m_fStreamFaderScalingFactor = fScalingFactor;
}

void CAEAudioHardware::SetNonStreamFaderScalingFactor(float fScalingFactor)
{
    m_fNonStreamFaderScalingFactor = fScalingFactor;
}

Bool8 CAEAudioHardware::IsStreamingFromDVD()
{
    return false;
}

char CAEAudioHardware::GetDVDDriveLetter()
{
    return 0;
}

Bool8 CAEAudioHardware::CheckDVD()
{
    return false;
}

void CAEAudioHardware::PauseAllSounds()
{
    if (m_bInitialised)
    {
        for (int i = 0; i < m_nNumAudioChannels; i++)
            m_pPhysicalAudioChannels[i]->SetFrequencyScalingFactor(0.0f);
    }
}

void CAEAudioHardware::ResumeAllSounds()
{
    if (m_bInitialised)
        RescaleChannelVolumes();
}
