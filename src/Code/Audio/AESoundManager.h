#pragma once

#include "AEBasicDefinitions.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CAEAudioEntity;
class CAEPhysicallyPlayingSound;
class CAESound;
class CEntity;
class CPhysical;
class CVector;

class CAESound
{
public:
    Int16 m_BankSlotID;
    Int16 m_SoundID;
    CAEAudioEntity *m_pAudioEntity;
    CEntity *m_pPhysicalEntity;
    tAudioEvent m_AudioEvent;
    float m_ClientVariable;
    float m_EmittedVolume;
    float m_RollOffFactor;
    float m_RelativeFrequency;
    float m_FrequencyVariance;
    CVector m_Position;
    CVector m_PositionLastFrame;
    UInt32 m_FramePositionLastUpdated;
    UInt32 m_TimePositionUpdated;
    UInt32 m_TimeLastPositionUpdated;
    float m_fDistanceFromCamera;
    float m_fDistanceFromCameraLastFrame;
    float m_Doppler;
    UInt8 m_FrameDelay;
    UInt16 m_Environment;
    Bool16 m_bCurrentlyInUse;
    Bool16 m_bAudioHardwareAware;
    Int16 m_nPlayTime;
    Bool16 m_bPhysicallyPlaying;
    float m_ListenerVolume;
    float m_RelativePlaybackFrequency;
    Bool16 m_bRequestedStopped;
    float m_fHeadroom;
    Int16 m_nLength;
    CAESound();
    CAESound(Int16, Int16, CAEAudioEntity *, CVector, float, float, float, float, UInt8, UInt16, float);
    CAESound(CAESound &);
    ~CAESound();
    CAESound &operator=(CAESound &CS);
    void Initialise(Int16 BankSlotID, Int16 SoundID, CAEAudioEntity *pAudioEntity, CVector Position, float Volume, float RollOffFactor, float RelativeFrequency, float Doppler, UInt8 FrameDelay, UInt16 Environment, float FrequencyVariance, Int16 PlayTime);
    void NewVPSLentry();
    void UpdateParameters(Int16 PlayTime);
    void StopSound();
    void StopSoundAndForget();
    Int16 GetSoundID();
    Int16 GetBankSlotID();
    CAEAudioEntity *GetpAudioEntity();
    CEntity *GetpPhysicalEntity();
    void RegisterWithPhysicalEntity(CEntity *pPhysicalEntity);
    void UnregisterWithPhysicalEntity();
    float GetEmittedVolume();
    void SetEmittedVolume(float ev);
    float GetRollOffFactor();
    void SetRollOffFactor(float rof);
    CVector *GetpPosition();
    void SetPosition(CVector position);
    CVector *GetpPositionLastFrame();
    float GetDistanceFromCamera();
    float GetDistanceFromCameraLastFrame();
    float GetDoppler();
    void SetDoppler(float doppler);
    UInt8 GetFrameDelay();
    void SetFrameDelay(UInt8 frameDelay);
    float GetRelativeFrequency();
    void SetRelativeFrequency(float rf);
    float GetFrequencyVariance();
    void SetFrequencyVariance(float fv);
    float GetRelativePlaybackFrequency();
    float GetRelativePlaybackFrequencyWithDoppler();
    float GetSlowMoFrequencyScalingFactor();
    Bool16 GetUncancellable();
    Bool16 GetFrontEnd();
    Bool16 GetRequestUpdates();
    Bool16 GetUnpausable();
    Bool16 GetPlayPhysically();
    Bool16 GetStartPercentage();
    Bool16 GetMusicMastered();
    Bool16 GetLifespanTiedToPhysicalEntity();
    Bool16 GetUnduckable();
    Bool16 GetUncompressable();
    Bool16 GetRolledOff();
    Bool16 GetSmoothDucking();
    Bool16 GetForcedFront();
    UInt16 GetEnvironment();
    void SetEnvironment(UInt16 environment);
    void SetIndividualEnvironment(UInt16 environment, Bool16 tf);
    void SoundHasFinished();
    void CalculateVolume();
    void CalculateFrequency();
    void UpdateFrequency();
    void UpdatePlayTime(Int16 VirtualChannelSoundLength, Int16 VirtualChannelSoundLoopStartTime, Int16 TimeElapsed);
    void GetRelativePosition(CVector *pRelativePosition);
    Bool16 GetCurrentlyInUse();
    void SetCurrentlyInUse(Bool16 ciu);
    Bool16 GetAudioHardwareAware();
    void SetAudioHardwareAware(Bool16 aha);
    Int16 GetPlayTime();
    void SetPlayTime(Int16 pp);
    Bool16 GetPhysicallyPlaying();
    void SetPhysicallyPlaying(Bool16 pp);
    float GetListenerVolume();
    Bool16 GetRequestedStopped();
    void SetRequestedStopped(Bool16 rs);
    float GetHeadroom();
    void SetHeadroom(float);
    Int16 GetLength();
    void SetLength(Int16 l);
    tAudioEvent GetAudioEvent();
    void SetAudioEvent(tAudioEvent ae);
    float GetClientVariable();
    void SetClientVariable(float cv);
};

class CAEPhysicallyPlayingSound
{
public:
    tSoundReference m_SoundReference;
    CAEPhysicallyPlayingSound();
    ~CAEPhysicallyPlayingSound();
    tSoundReference GetSoundReference();
    void SetSoundReference(tSoundReference sr);
};

class CAESoundManager
{
    UInt16 m_AllocatedPhysicalChannels;
    Int16 m_AudioHardwareHandle;
    CAESound m_VirtuallyPlayingSoundList[300];
    CAEPhysicallyPlayingSound *m_PhysicallyPlayingSoundList;
    Int16 *m_ChannelPosition;
    tSoundReference *m_PrioritisedSoundList;
    Int16 m_VirtualChannelSoundLengths[300];
    Int16 m_VirtualChannelSoundLoopStartTimes[300];
    UInt32 m_TimeLastCalled;
    Bool8 m_GamePausedLastFrame;
    Bool8 m_bManualPause;
    UInt32 m_TimeLastCalledUnpaused;
public:
    CAESoundManager();
    ~CAESoundManager();
    Bool8 Initialise();
    void Terminate();
    void Service();
    void Reset();
    void PauseManually(Bool8 On);
    CAESound *RequestNewSound(CAESound *pRequestedSound);
    Int16 AreSoundsPlayingInBankSlot(Int16 BankSlotID);
    Int16 AreSoundsOfThisEventPlayingForThisEntity(Int16 nAudioEvent, CAEAudioEntity *pAudioEntity);
    Int16 AreSoundsOfThisEventPlayingForThisEntityAndPhysical(Int16 nAudioEvent, CAEAudioEntity *pAudioEntity, CPhysical *pPhysical);
    void CancelSoundsOfThisEventPlayingForThisEntity(Int16 nAudioEvent, CAEAudioEntity *pAudioEntity);
    void CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(Int16 nAudioEvent, CAEAudioEntity *pAudioEntity, CPhysical *pPhysical);
    void CancelSoundsInBankSlot(Int16 BankSlotID, Bool8 Forget);
    void CancelSoundsOwnedByAudioEntity(CAEAudioEntity *pAudioEntity, Bool8 Forget);
    tSoundReference GetVirtualChannelForPhysicalChannel(tSoundReference PhysicalChannel);
};
