#include "AEFrontendAudioEntity.h"
#include "PC/SoundBankSlots.h"
#include "PC/SoundBanks.h"
#include "AEAudioHardware.h"
#include "AEAudioUtility.h"
#include "AESoundManager.h"
#include "../Core/Timer.h"
#include "../Maths/Vector.h"

void CAEFrontendAudioEntity::Terminate()
{
    AESoundManager.CancelSoundsOwnedByAudioEntity(this, false);
}

void CAEFrontendAudioEntity::Reset()
{
    m_LastPickupEventFrame = 0;
    m_LastPartMissionCompleteEventFrame = 0;
    m_LastBulletPassEventFrame = 0;
    m_nLastRetuneSoundID = -1;
    m_BulletPassCount = 0;

    AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(47, this);
}

Bool8 CAEFrontendAudioEntity::IsLoadingTuneActive()
{
    return AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(50, this);
}

void CAEFrontendAudioEntity::AddAudioEvent(tAudioEvent AudioEvent, float fVolumeOffsetdB, float fFrequencyScaling)
{
    float fEventVolume, fFrequencyScalingFactorL, fFrequencyScalingFactorR;
    CVector vFront(0.0f, 1.0f, 0.0f);
    CVector vRight(1.0f, 0.0f, 0.0f);
    CVector vLeft(-1.0f, 0.0f, 0.0f);
    CVector vLeftRear(-0.1f, -1.0f, 0.0f);
    CVector vLeftFront(-0.1f, 1.0f, 0.0f);
    CVector vRightRear(0.1f, -1.0f, 0.0f);
    CVector vRightFront(0.1f, 1.0f, 0.0f);
    CAESound newSound;

    fEventVolume = m_pAudioEventVolumes[AudioEvent] + fVolumeOffsetdB;

    // The cases are in the line table's order. The empty cases 21-26 and 39 leave no code, but they reorder the
    // switch's case list, which the last literal pool gives away (ISel takes the blocks in that order): the original's
    // list is 46, 50, 49, 48, 47, 101, 45, 27, ..., 38, 51, 41. SimplifyCFG's first visit of the switch drops 39 (a
    // lone `case 39: break;` goes straight to the end, which is the default) and moves the last case, 51, into its
    // slot. 21-26 share an empty block that is only folded later; then they go too, each slot taking the list's last
    // case (50, 49, 48, 47, 101, 45). Separate `case 21: break;` labels would be dropped first, with 39.
    switch (AudioEvent)
    {
    case 0:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 25, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 26, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 11:
    case 32:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 14, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 15, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 1:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_MENU, SND_BANK_SLOT_FRONTEND_MENU))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_MENU, 6, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f,
                                0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_MENU, 7, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 2:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_MENU, SND_BANK_SLOT_FRONTEND_MENU))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_MENU, 0, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f,
                                0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_MENU, 1, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 3:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_MENU, SND_BANK_SLOT_FRONTEND_MENU))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_MENU, 4, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f,
                                0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x111b);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_MENU, 5, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x111b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 5:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_MENU, SND_BANK_SLOT_FRONTEND_MENU))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_MENU, 8, this, vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x11b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 4:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_MENU, SND_BANK_SLOT_FRONTEND_MENU))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_MENU, 2, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f,
                                0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_MENU, 3, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 6:
    case 18:
    case 19:
    case 20:
    case 40:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            if (CTimer::m_FrameCounter >= m_LastPickupEventFrame + 5)
            {
                m_LastPickupEventFrame = CTimer::m_FrameCounter;
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 27, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x111b);
                AESoundManager.RequestNewSound(&newSound);
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 28, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x111b);
                AESoundManager.RequestNewSound(&newSound);
            }
        }
        break;
    case 7:
    case 8:
    case 9:
    case 10:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            if (CTimer::m_FrameCounter >= m_LastPickupEventFrame + 5)
            {
                m_LastPickupEventFrame = CTimer::m_FrameCounter;
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 16, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x111b);
                AESoundManager.RequestNewSound(&newSound);
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 17, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x111b);
                AESoundManager.RequestNewSound(&newSound);
            }
        }
        break;
    case 16:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_WEAPONS, SND_BANK_SLOT_WEAPON_GEN))
        {
            if (CAEAudioUtility::ResolveProbability(0.5f))
            {
                fFrequencyScalingFactorL = 1.18921f;
                fFrequencyScalingFactorR = 1.0f;
            }
            else
            {
                fFrequencyScalingFactorL = 1.0f;
                fFrequencyScalingFactorR = 1.18921f;
            }
            newSound.Initialise(SND_BANK_SLOT_WEAPON_GEN, 28, this, vLeft, fEventVolume, 1.0f, fFrequencyScalingFactorL,
                                1.0f, 0, 0, 0.0f, 0);
            newSound.SetEnvironment(0x110f);
            newSound.SetAudioEvent(16);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_WEAPON_GEN, 28, this, vRight, fEventVolume, 1.0f,
                                fFrequencyScalingFactorR, 1.0f, 0, 0, 0.0f, 0);
            newSound.SetEnvironment(0x110f);
            newSound.SetAudioEvent(16);
            AESoundManager.RequestNewSound(&newSound);
            m_nResprayStartTimeMs = CTimer::GetTimeInMilliseconds();
        }
        break;
    case 14:
    case 15:
    case 17:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            if (CTimer::m_FrameCounter >= m_LastPickupEventFrame + 5)
            {
                m_LastPickupEventFrame = CTimer::m_FrameCounter;
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 27, this, vLeft, fEventVolume, 1.0f, 0.841f, 1.0f, 0,
                                    0, 0.0f, 0);
                newSound.SetEnvironment(0x111b);
                AESoundManager.RequestNewSound(&newSound);
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 28, this, vRight, fEventVolume, 1.0f, 0.841f, 1.0f, 0,
                                    0, 0.0f, 0);
                newSound.SetEnvironment(0x111b);
                AESoundManager.RequestNewSound(&newSound);
            }
        }
        break;
    case 46:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 9, this, vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetEnvironment(0x11b);
            newSound.SetFrequencyVariance(0.0588f);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 26:
        break;
    case 27:
        if (AEAudioHardware.IsSoundBankLoaded(m_BulletPassBank, SND_BANK_SLOT_BULLET_PASS))
        {
            if (CTimer::m_FrameCounter >= m_LastBulletPassEventFrame + 5)
            {
                if (m_BulletPassCount > 10)
                {
                    if (!AESoundManager.AreSoundsPlayingInBankSlot(42))
                    {
                        m_BulletPassBank++;
                        if (m_BulletPassBank > 31)
                            m_BulletPassBank = 28;
                        AEAudioHardware.LoadSoundBank(m_BulletPassBank, SND_BANK_SLOT_BULLET_PASS);
                        m_BulletPassCount = 0;
                    }
                }
                else
                {
                    m_LastBulletPassEventFrame = CTimer::m_FrameCounter;
                    newSound.Initialise(SND_BANK_SLOT_BULLET_PASS, CAEAudioUtility::GetRandomNumberInRange(0, 2), this,
                                        vLeftRear, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
                    newSound.SetFrequencyVariance(0.03125f);
                    newSound.SetEnvironment(7);
                    newSound.SetAudioEvent(27);
                    AESoundManager.RequestNewSound(&newSound);
                    m_BulletPassCount++;
                }
            }
        }
        break;
    case 28:
        if (AEAudioHardware.IsSoundBankLoaded(m_BulletPassBank, SND_BANK_SLOT_BULLET_PASS))
        {
            if (CTimer::m_FrameCounter >= m_LastBulletPassEventFrame + 5)
            {
                if (m_BulletPassCount > 10)
                {
                    if (!AESoundManager.AreSoundsPlayingInBankSlot(42))
                    {
                        m_BulletPassBank++;
                        if (m_BulletPassBank > 31)
                            m_BulletPassBank = 28;
                        AEAudioHardware.LoadSoundBank(m_BulletPassBank, SND_BANK_SLOT_BULLET_PASS);
                        m_BulletPassCount = 0;
                    }
                }
                else
                {
                    m_LastBulletPassEventFrame = CTimer::m_FrameCounter;
                    newSound.Initialise(SND_BANK_SLOT_BULLET_PASS, CAEAudioUtility::GetRandomNumberInRange(0, 2), this,
                                        vLeftFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
                    newSound.SetFrequencyVariance(0.03125f);
                    newSound.SetEnvironment(7);
                    newSound.SetAudioEvent(28);
                    AESoundManager.RequestNewSound(&newSound);
                    m_BulletPassCount++;
                }
            }
        }
        break;
    case 29:
        if (AEAudioHardware.IsSoundBankLoaded(m_BulletPassBank, SND_BANK_SLOT_BULLET_PASS))
        {
            if (CTimer::m_FrameCounter >= m_LastBulletPassEventFrame + 5)
            {
                if (m_BulletPassCount > 10)
                {
                    if (!AESoundManager.AreSoundsPlayingInBankSlot(42))
                    {
                        m_BulletPassBank++;
                        if (m_BulletPassBank > 31)
                            m_BulletPassBank = 28;
                        AEAudioHardware.LoadSoundBank(m_BulletPassBank, SND_BANK_SLOT_BULLET_PASS);
                        m_BulletPassCount = 0;
                    }
                }
                else
                {
                    m_LastBulletPassEventFrame = CTimer::m_FrameCounter;
                    newSound.Initialise(SND_BANK_SLOT_BULLET_PASS, CAEAudioUtility::GetRandomNumberInRange(0, 2), this,
                                        vRightRear, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
                    newSound.SetFrequencyVariance(0.03125f);
                    newSound.SetEnvironment(7);
                    newSound.SetAudioEvent(29);
                    AESoundManager.RequestNewSound(&newSound);
                    m_BulletPassCount++;
                }
            }
        }
        break;
    case 30:
        if (AEAudioHardware.IsSoundBankLoaded(m_BulletPassBank, SND_BANK_SLOT_BULLET_PASS))
        {
            if (CTimer::m_FrameCounter >= m_LastBulletPassEventFrame + 5)
            {
                if (m_BulletPassCount > 10)
                {
                    if (!AESoundManager.AreSoundsPlayingInBankSlot(42))
                    {
                        m_BulletPassBank++;
                        if (m_BulletPassBank > 31)
                            m_BulletPassBank = 28;
                        AEAudioHardware.LoadSoundBank(m_BulletPassBank, SND_BANK_SLOT_BULLET_PASS);
                        m_BulletPassCount = 0;
                    }
                }
                else
                {
                    m_LastBulletPassEventFrame = CTimer::m_FrameCounter;
                    newSound.Initialise(SND_BANK_SLOT_BULLET_PASS, CAEAudioUtility::GetRandomNumberInRange(0, 2), this,
                                        vRightFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
                    newSound.SetFrequencyVariance(0.03125f);
                    newSound.SetEnvironment(7);
                    newSound.SetAudioEvent(30);
                    AESoundManager.RequestNewSound(&newSound);
                    m_BulletPassCount++;
                }
            }
        }
        break;
    case 31:
        if (!m_bWakeupAmplifierEventTriggered)
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
            {
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 8, this, vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x11f);
                m_pWakeupAmplifierSound = AESoundManager.RequestNewSound(&newSound);
                m_bWakeupAmplifierEventTriggered = m_pWakeupAmplifierSound != NULL;
            }
        }
        break;
    case 33:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(33, this))
        {
            if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
                break;
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 4, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f,
                                0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x110f);
            newSound.SetAudioEvent(33);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 5, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x110f);
            newSound.SetAudioEvent(33);
            AESoundManager.RequestNewSound(&newSound);
        }
        m_nLastFrontendTimerCountTimeMs = CTimer::GetTimeInMilliseconds();
        break;
    case 34:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            if (CTimer::m_UserPause || CTimer::m_CodePause)
            {
                if (!m_RadioTuneSoundInPause.GetCurrentlyInUse())
                {
                    m_RadioTuneSoundInPause.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 2, 1, this, 200, 650, -1, -1);
                    m_RadioTuneSoundInPause.PlayTwinLoopSound(vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0x15b);
                }
            }
            else
            {
                if (!m_RadioTuneSound.GetCurrentlyInUse())
                {
                    m_RadioTuneSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 2, 1, this, 200, 650, -1, -1);
                    m_RadioTuneSound.PlayTwinLoopSound(vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0x14b);
                }
            }
        }
        break;
    case 35:
        if (CTimer::m_UserPause || CTimer::m_CodePause)
        {
            if (m_RadioTuneSoundInPause.GetCurrentlyInUse())
                m_RadioTuneSoundInPause.StopSoundAndForget();
        }
        else
        {
            if (m_RadioTuneSound.GetCurrentlyInUse())
                m_RadioTuneSound.StopSoundAndForget();
        }
        break;
    case 36:
        if (m_RadioTuneSoundInPause.GetCurrentlyInUse())
            m_RadioTuneSoundInPause.StopSoundAndForget();
        break;
    case 37:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 23, this, vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetEnvironment(0x11b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 38:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 23, this, vFront, fEventVolume, 1.0f, 0.8909f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetEnvironment(0x11b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 39:
        break;
    case 41:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 10, this, vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(3);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 42:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 11, this, vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(3);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 12:
    case 13:
    case 43:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            if (CTimer::m_FrameCounter >= m_LastPartMissionCompleteEventFrame + 5)
            {
                m_LastPartMissionCompleteEventFrame = CTimer::m_FrameCounter;
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 18, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x151b);
                AESoundManager.RequestNewSound(&newSound);
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 19, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x151b);
                AESoundManager.RequestNewSound(&newSound);
            }
        }
        break;
    case 44:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 6, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f,
                                0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 7, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 45:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 12, this, vLeft, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
            newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 13, this, vRight, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                0.0f, 0);
            newSound.SetRelativeFrequency(fFrequencyScaling);
            newSound.SetEnvironment(0x151b);
            AESoundManager.RequestNewSound(&newSound);
        }
        break;
    case 101:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(101, this))
            {
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 13, this, vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x101);
                newSound.SetAudioEvent(101);
                AESoundManager.RequestNewSound(&newSound);
            }
        }
        break;
    case 47:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(47, this))
            {
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 3, this, vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x103);
                newSound.SetAudioEvent(47);
                AESoundManager.RequestNewSound(&newSound);
            }
        }
        break;
    case 48:
        AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(47, this);
        break;
    case 49:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_FRONTEND_GAME, SND_BANK_SLOT_FRONTEND_GAME))
        {
            if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(49, this))
            {
                newSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 24, this, vFront, fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0,
                                    0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x103);
                newSound.SetAudioEvent(49);
                AESoundManager.RequestNewSound(&newSound);
            }
        }
        break;
    case 50:
        if (AEAudioHardware.IsSoundLoaded(82, m_nLoadingTrackIndex * 2, 2) &&
            AEAudioHardware.IsSoundLoaded(82, m_nLoadingTrackIndex * 2 + 1, 5))
        {
            if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(50, this))
            {
                newSound.Initialise(SND_BANK_SLOT_COLLISIONS, m_nLoadingTrackIndex * 2, this, vLeft, fEventVolume, 1.0f,
                                    1.0f, 1.0f, 0, 0, 0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x111b);
                newSound.SetAudioEvent(50);
                AESoundManager.RequestNewSound(&newSound);
                newSound.Initialise(SND_BANK_SLOT_WEAPON_GEN, m_nLoadingTrackIndex * 2 + 1, this, vRight, fEventVolume,
                                    1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
                newSound.SetRelativeFrequency(fFrequencyScaling);
                newSound.SetEnvironment(0x111b);
                newSound.SetAudioEvent(50);
                AESoundManager.RequestNewSound(&newSound);
            }
        }
        break;
    case 51:
        AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(50, this);
        break;
    }
}

void CAEFrontendAudioEntity::UpdateParameters(CAESound *pSound, Int16 PlayTime)
{
    float ProportionThrough;
    Int32 CurrentTimeMs;
    CVector BulletPassPosition;

    if (pSound)
    {
        switch (pSound->GetAudioEvent())
        {
        case 27:
            if (PlayTime >= 0 && PlayTime <= 350)
            {
                ProportionThrough = PlayTime / 350.0f;
                BulletPassPosition = CVector(-0.1f, 0.0f, 2.0f * ProportionThrough - 1.0f);
                pSound->SetPosition(BulletPassPosition);
            }
            break;
        case 28:
            if (PlayTime >= 0 && PlayTime <= 350)
            {
                ProportionThrough = PlayTime / -350.0f;
                BulletPassPosition = CVector(-0.1f, 0.0f, 2.0f * ProportionThrough + 1.0f);
                pSound->SetPosition(BulletPassPosition);
            }
            break;
        case 29:
            if (PlayTime >= 0 && PlayTime <= 350)
            {
                ProportionThrough = PlayTime / 350.0f;
                BulletPassPosition = CVector(0.1f, 0.0f, 2.0f * ProportionThrough - 1.0f);
                pSound->SetPosition(BulletPassPosition);
            }
            break;
        case 30:
            if (PlayTime >= 0 && PlayTime <= 350)
            {
                ProportionThrough = PlayTime / -350.0f;
                BulletPassPosition = CVector(0.1f, 0.0f, 2.0f * ProportionThrough + 1.0f);
                pSound->SetPosition(BulletPassPosition);
            }
            break;
        case 16:
            if (PlayTime > 0)
            {
                CurrentTimeMs = CTimer::GetTimeInMilliseconds();
                if (CurrentTimeMs > m_nResprayStartTimeMs + 1900)
                    pSound->StopSoundAndForget();
            }
            break;
        case 33:
            if (PlayTime > 0)
            {
                CurrentTimeMs = CTimer::GetTimeInMilliseconds();
                if (CurrentTimeMs > m_nLastFrontendTimerCountTimeMs + 100)
                    pSound->StopSoundAndForget();
            }
            break;
        }

        if (pSound == m_pWakeupAmplifierSound && PlayTime == -1)
        {
            m_pWakeupAmplifierSound = NULL;
            m_bWakeupAmplifierEventTriggered = false;
        }
    }
}

Bool8 CAEFrontendAudioEntity::IsRadioTuneSoundActive()
{
    if (CTimer::m_UserPause || CTimer::m_CodePause)
        return m_RadioTuneSoundInPause.GetCurrentlyInUse();
    return m_RadioTuneSound.GetCurrentlyInUse();
}
