#include "AEDoorAudioEntity.h"
#include "PC/SoundBankSlots.h"
#include "PC/SoundBanks.h"
#include "AEAudioHardware.h"
#include "AESoundManager.h"
#include "../Core/Physical.h"
#include "../Core/Timer.h"
#include "../Maths/Vector.h"

void CAEDoorAudioEntity::Reset()
{
    m_nLastGarageDoorEventTimeMs = 0;
    m_nLastEntryExitDoorEventTimeMs = 0;

    AESoundManager.CancelSoundsOwnedByAudioEntity(this, true);
}

void CAEDoorAudioEntity::AddAudioEvent(tAudioEvent AudioEvent, CVector &vPosition, float fVolumeOffsetdB,
                                       float fFrequencyScaling)
{
    UInt32 CurrentTimeMs = CTimer::GetTimeInMilliseconds();

    switch (AudioEvent)
    {
    case 159:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(159, this))
        {
            AESoundManager.CancelSoundsOwnedByAudioEntity(this, true);

            if (CurrentTimeMs > m_nLastGarageDoorEventTimeMs + 300)
                PlayDoorSound(2, 159, vPosition, fVolumeOffsetdB, 0.79f);

            PlayDoorSound(0, 159, vPosition, fVolumeOffsetdB, fFrequencyScaling);
        }
        m_nLastGarageDoorEventTimeMs = CurrentTimeMs;
        break;
    case 160:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(160, this))
        {
            if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(159, this))
            {
                AESoundManager.CancelSoundsOwnedByAudioEntity(this, true);
                PlayDoorSound(2, 160, vPosition, fVolumeOffsetdB, 1.0f);
            }
        }
        m_nLastGarageDoorEventTimeMs = CurrentTimeMs;
        break;
    case 161:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(161, this))
        {
            if (CurrentTimeMs > m_nLastGarageDoorEventTimeMs + 300)
                PlayDoorSound(2, 161, vPosition, fVolumeOffsetdB, 1.0f);

            PlayDoorSound(0, 161, vPosition, fVolumeOffsetdB, fFrequencyScaling);
        }
        m_nLastGarageDoorEventTimeMs = CurrentTimeMs;
        break;
    case 162:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(162, this))
        {
            if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(161, this))
            {
                AESoundManager.CancelSoundsOwnedByAudioEntity(this, true);
                PlayDoorSound(2, 162, vPosition, fVolumeOffsetdB, 0.79f);
            }
        }
        m_nLastGarageDoorEventTimeMs = CurrentTimeMs;
        break;
    }
}

void CAEDoorAudioEntity::AddAudioEvent(tAudioEvent AudioEvent, CPhysical *pPhysical)
{
    UInt32 CurrentTimeMs = CTimer::GetTimeInMilliseconds();

    if (AudioEvent == 163)
    {
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(163, this) &&
            CurrentTimeMs > m_nLastEntryExitDoorEventTimeMs + 4000)
        {
            PlayDoorSound(1, 163, pPhysical->GetPosition(), 0.0f, 1.0f);

            m_nLastEntryExitDoorEventTimeMs = CurrentTimeMs;
        }
    }
}

void CAEDoorAudioEntity::UpdateParameters(CAESound *pSound, Int16 PlayTime)
{
    UInt32 CurrentTimeMs = CTimer::GetTimeInMilliseconds();

    if (PlayTime > 0)
    {
        switch (pSound->GetAudioEvent())
        {
        case 159:
            if (CurrentTimeMs > m_nLastGarageDoorEventTimeMs + 10000)
            {
                AddAudioEvent(160, *pSound->GetpPosition(), 0.0f, 1.0f);
                pSound->StopSoundAndForget();
            }
            else if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(160, this))
                pSound->StopSoundAndForget();
            break;
        case 161:
            if (CurrentTimeMs > m_nLastGarageDoorEventTimeMs + 10000)
            {
                AddAudioEvent(162, *pSound->GetpPosition(), 0.0f, 1.0f);
                pSound->StopSoundAndForget();
            }
            else if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(162, this))
                pSound->StopSoundAndForget();
            break;
        }
    }
}

void CAEDoorAudioEntity::PlayDoorSound(short SoundID, tAudioEvent AudioEvent, CVector &vPosition, float fVolumeOffsetdB,
                                       float fFrequencyScaling)
{
    Bool8 bFrontend;
    float fEventVolume;
    CVector vSoundPosition;
    CAESound LocalSound;

    if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_DOORS, SND_BANK_SLOT_DOORS))
    {
        AEAudioHardware.LoadSoundBank(SND_BANK_GENRL_DOORS, SND_BANK_SLOT_DOORS);
        return;
    }

    fEventVolume = m_pAudioEventVolumes[AudioEvent] + fVolumeOffsetdB;

    if (vPosition == CVector(-1000.0f, -1000.0f, -1000.0f) || vPosition == CVector(0.0f, 0.0f, 0.0f))
    {
        bFrontend = true;
        vSoundPosition = CVector(0.0f, 1.0f, 0.0f);
    }
    else
    {
        bFrontend = false;
        vSoundPosition = vPosition;
    }

    LocalSound.Initialise(SND_BANK_SLOT_DOORS, SoundID, this, vSoundPosition, fEventVolume, 2.0f, fFrequencyScaling,
                          1.0f, 0, 4, 0.0f, 0);
    LocalSound.SetIndividualEnvironment(1, bFrontend);
    LocalSound.SetAudioEvent(AudioEvent);
    AESoundManager.RequestNewSound(&LocalSound);
}
