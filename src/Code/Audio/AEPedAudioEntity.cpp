#include "AEPedAudioEntity.h"
#include "PC/SoundBankSlots.h"
#include "PC/SoundBanks.h"
#include "AEAudioHardware.h"
#include "AEAudioUtility.h"
#include "AECollisionAudioEntity.h"
#include "AESoundManager.h"
#include "AudioEngine.h"
#include "../Animation/AnimBlendAssociation.h"
#include "../Animation/RpAnimBlend.h"
#include "../Core/SurfaceTable.h"
#include "../Core/Timer.h"
#include "../Core/player.h"
#include "../Peds/Ped.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Vehicles/Vehicle.h"
#include "../Weapons/Weapon.h"

// Not const: the DWARF types these file-scope tuning values as plain float (with `_ZL` linkage names). clang
// reads them as loads that only fold to constants once GlobalOpt marks them constant, which is what gives
// UpdateJetPack's roar-frequency clamps the original's block layout and registers (literals don't).
static float AE_JETPACK_MASTER_VOLUME = 0.0f;
static float AE_JETPACK_GAS_MIN_VOLUME = -100.0f;
static float AE_JETPACK_GAS_MAX_VOLUME = -17.0f;
static float AE_JETPACK_GAS_MIN_FREQ = 0.56f;
static float AE_JETPACK_THRUST_MIN_VOLUME = -100.0f;
static float AE_JETPACK_THRUST_MAX_VOLUME = -15.0f;
static float AE_JETPACK_THRUST_MIN_FREQ = 0.93f;
static float AE_JETPACK_THRUST_MAX_FREQ = 1.0f;
static float AE_JETPACK_THRUST_FREQ_RANGE = AE_JETPACK_THRUST_MIN_FREQ - AE_JETPACK_THRUST_MAX_FREQ;
static float AE_JETPACK_ROAR_MIN_VOLUME = 2.0f;
static float AE_JETPACK_ROAR_MAX_VOLUME = 11.0f;
static float AE_JETPACK_ROAR_MIN_FREQ = 0.4f;
static float AE_JETPACK_ROAR_MAX_FREQ = 0.71f;
static float AE_JETPACK_ROAR_FREQ_RANGE_ANGLE = 0.2f;
static float AE_ROAR_DEC = -0.3f;
static float AE_ROAR_INC = 0.3f;
static float AE_ROAR_FREQ_INC = 0.031f;
static float AE_ROAR_FREQ_DEC = -0.031f;
static float AE_GAS_DEC = -7.1f;
static float AE_GAS_INC = 6.0f;
static float AE_THRUST_DEC = -5.0f;
static float AE_THRUST_INC = 15.0f;

void CAEPedAudioEntity::AddAudioEvent(tAudioEvent AudioEvent, float fVolumeOffsetdB, float fRelativeFrequency,
                                      CPhysical *pTargetPhysical, UInt8 TargetSurfaceType,
                                      tAudioEvent SecondaryAudioEvent, UInt32 PlayDelayMs)
{
    float fEventVolume;
    CAESound LocalSound;
    Int16 SoundID;

    if (!m_bInitialised)
        return;

    if (!m_pParentPed)
        return;

    switch (AudioEvent)
    {
    case 54:
    case 55:
        HandleFootstepEvent(AudioEvent, fVolumeOffsetdB, fRelativeFrequency, TargetSurfaceType);
        break;
    case 56:
    case 57:
        HandleSkateEvent(AudioEvent, fVolumeOffsetdB, fRelativeFrequency);
        break;
    case 58:
    case 59:
        HandleLandingEvent(AudioEvent);
        break;
    case 60:
        HandlePedSwing(AudioEvent, SecondaryAudioEvent, PlayDelayMs);
        break;
    case 61:
    case 62:
    case 63:
    case 64:
    case 65:
    case 66:
    case 67:
    case 68:
        HandlePedHit(AudioEvent, pTargetPhysical, TargetSurfaceType, fVolumeOffsetdB, PlayDelayMs);
        break;
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
        HandlePedJacked(AudioEvent);
        break;
    case 74:
    case 75:
        HandleSwimSplash(AudioEvent);
        break;
    case 76:
        HandleSwimWake(AudioEvent);
        break;
    case 119:
        fEventVolume = m_pAudioEventVolumes[AudioEvent] + fVolumeOffsetdB;
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_COLLISIONS, SND_BANK_SLOT_COLLISIONS))
        {
            if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(119, this))
            {
                LocalSound.Initialise(SND_BANK_SLOT_COLLISIONS, 29, this,
                                      pTargetPhysical ? pTargetPhysical->GetPosition() : CVector(0.0f, 0.0f, 0.0f),
                                      fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
                LocalSound.SetRelativeFrequency(fRelativeFrequency);
                LocalSound.SetFrequencyVariance(0.060000002f);
                LocalSound.SetRollOffFactor(1.5f);
                LocalSound.SetAudioEvent(119);
                AESoundManager.RequestNewSound(&LocalSound);

                if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(121, this))
                {
                    SoundID = CAEAudioUtility::GetRandomNumberInRange(47, 49);
                    LocalSound.Initialise(SND_BANK_SLOT_COLLISIONS, SoundID, this,
                                          pTargetPhysical ? pTargetPhysical->GetPosition() : CVector(0.0f, 0.0f, 0.0f),
                                          fEventVolume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
                    LocalSound.SetRelativeFrequency(fRelativeFrequency);
                    LocalSound.SetFrequencyVariance(0.060000002f);
                    LocalSound.SetRollOffFactor(1.5f);
                    LocalSound.SetAudioEvent(121);
                    AESoundManager.RequestNewSound(&LocalSound);
                }
            }
        }
        break;
    }
}

void CAEPedAudioEntity::UpdateParameters(CAESound *pSound, Int16 PlayTime)
{
    float fEventVolume, fOldEmittedVolume;

    if (pSound == m_pJetPackGasSound)
    {
        if (PlayTime == -1)
            m_pJetPackGasSound = NULL;
        else if (m_pParentPed)
            pSound->SetPosition(m_pParentPed->GetPosition());
    }
    else if (pSound == m_pJetPackThrustSound)
    {
        if (PlayTime == -1)
            m_pJetPackThrustSound = NULL;
        else if (m_pParentPed)
            pSound->SetPosition(m_pParentPed->GetPosition());
    }
    else if (pSound == m_pJetPackRoarSound)
    {
        if (PlayTime == -1)
            m_pJetPackRoarSound = NULL;
        else if (m_pParentPed)
            pSound->SetPosition(m_pParentPed->GetPosition());
    }
    else if (pSound == m_pWindRushSound)
    {
        if (PlayTime == -1)
            m_pWindRushSound = NULL;
    }
    else if (PlayTime > -1)
    {
        switch (pSound->GetAudioEvent())
        {
        case 69:
        case 70:
        case 71:
        case 72:
        case 73:
            if (CTimer::GetTimeInMilliseconds() >= (UInt32)pSound->GetClientVariable())
                pSound->SetRelativeFrequency(1.0f);
            break;
        case 76:
            fEventVolume = m_pAudioEventVolumes[76];
            if (CTimer::GetTimeInMilliseconds() > m_nLastSwimWakeTriggerTimeMs + 100)
            {
                fEventVolume += -20.0f;
                if (pSound->GetEmittedVolume() > fEventVolume)
                {
                    fOldEmittedVolume = pSound->GetEmittedVolume();
                    pSound->SetEmittedVolume(MAX(fOldEmittedVolume + -0.6f, fEventVolume));
                }
                else
                {
                    pSound->StopSoundAndForget();
                    m_nLastSwimWakeTriggerTimeMs = 0;
                }
            }
            else
            {
                if (pSound->GetEmittedVolume() < fEventVolume)
                {
                    fOldEmittedVolume = pSound->GetEmittedVolume();
                    pSound->SetEmittedVolume(MIN(fOldEmittedVolume + 0.6f, fEventVolume));
                }
            }
            break;
        case 60:
        case 61:
        case 62:
        case 63:
        case 64:
        case 65:
        case 66:
        case 67:
        case 68:
            if (CTimer::GetTimeInMilliseconds() >= (UInt32)pSound->GetClientVariable())
                pSound->SetRelativeFrequency(1.0f);
            break;
        }
    }
}

void CAEPedAudioEntity::Initialise(CEntity *pPed)
{
    m_pParentPed = (CPed *)pPed;
    m_nLastSwimSplashSoundID = 0;
    m_nLastSwimWakeTriggerTimeMs = 0;
    m_bJetPackOn = false;
    m_pJetPackThrustSound = NULL;
    m_fCurrentJetPackThrustVolume = -100.0f;
    m_pJetPackGasSound = NULL;
    m_fCurrentJetPackGasVolume = -100.0f;
    m_pWindRushSound = NULL;
    m_fCurrentWindRushVolume = -100.0f;
    m_fCurrentShirtFlapVolume = -100.0f;
    m_bInitialised = true;
}

void CAEPedAudioEntity::Terminate()
{
    m_bInitialised = false;
    m_pParentPed = NULL;
    StopJetPackSound();
    AESoundManager.CancelSoundsOwnedByAudioEntity(this, true);
    if (m_ShirtFlapTwinLoopSound.GetCurrentlyInUse())
        m_ShirtFlapTwinLoopSound.StopSoundAndForget();
}

void CAEPedAudioEntity::Service()
{
    float fRatio = 0.0f;
    float fLogRatio = 0.0f;
    float fShirtFlapVolume = -100.0f;
    float fShirtFlapFrequency = 1.0f;
    Bool8 bOnBike = false;
    Bool8 bAllowAirNoise = true;
    Bool8 bIsParachuting = false;
    float fShirtFlapMaxVol;
    float fSkydiveRatio = 0.0f;
    float fParaDecelRatio = 0.0f;

    if (m_pParentPed->IsPlayer() != true)
        return;

    if ((m_pParentPed->m_pAttachToEntity && m_pParentPed->m_pAttachToEntity->GetIsTypeVehicle()) ||
        m_pParentPed->m_nPedFlags.bInVehicle)
        bAllowAirNoise = false;

    if (m_pParentPed->GetPedState() == PED_DRIVING && m_pParentPed->m_pMyVehicle &&
        (m_pParentPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_BIKE ||
         (m_pParentPed->m_pMyVehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR &&
          m_pParentPed->m_pMyVehicle->IsOpenTopCar() == true)))
    {
        float fForwardSpeed = 0.0f;

        fForwardSpeed = m_pParentPed->m_pMyVehicle->m_vecMoveSpeed.Magnitude();

        if (fForwardSpeed > 0.0f)
        {
            if (m_pParentPed->m_pMyVehicle->m_VehicleAudioEntity.m_VehicleAudioSetting.VehicleAudioType == 2)
                fShirtFlapMaxVol = -17.0f;
            else
                fShirtFlapMaxVol = -10.0f;

            fRatio = MIN(fForwardSpeed, 1.0f);
            fLogRatio = CAEAudioUtility::AudioLog10(fRatio);

            fShirtFlapVolume = fShirtFlapMaxVol + fLogRatio * 20.0f;
            fShirtFlapFrequency = fRatio * 0.40000003f + 0.8f;
        }
    }

    if (m_pParentPed->GetPedIntelligence())
        bIsParachuting = m_pParentPed->GetPedIntelligence()->GetUsingParachute();

    if (bAllowAirNoise)
    {
        fRatio = m_pParentPed->m_vecMoveSpeed.Magnitude() / 0.7f;
        if (!bIsParachuting)
        {
            fShirtFlapMaxVol = -16.0f;
            if (fRatio < 0.5f)
                fRatio = 0.0f;
            else
                fRatio = (fRatio - 0.5f) * 2.0f;
        }
        else
        {
            CAnimBlendAssociation *pAnim =
                RpAnimBlendClumpGetAssociation((RpClump *)m_pParentPed->m_pRwObject, "FALL_SkyDive_accel");
            if (pAnim)
                fSkydiveRatio = pAnim->GetBlendAmount();
            fSkydiveRatio = MAX(MIN(fSkydiveRatio, 1.0f), 0.0f);

            pAnim = RpAnimBlendClumpGetAssociation((RpClump *)m_pParentPed->m_pRwObject, "Para_decel");
            if (pAnim)
                fParaDecelRatio = pAnim->GetBlendAmount();
            fParaDecelRatio = MAX(MIN(fParaDecelRatio, 1.0f), 0.0f);

            fShirtFlapMaxVol = -7.0f;
        }

        fRatio = MAX(MIN(fRatio, 1.0f), 0.0f);

        fLogRatio = CAEAudioUtility::AudioLog10(fRatio);

        fShirtFlapVolume = fShirtFlapMaxVol + fLogRatio * 20.0f;
        fShirtFlapFrequency = fRatio * 0.8f + 0.8f;
    }

    fShirtFlapFrequency *= fSkydiveRatio * 0.5f + 1.0f;
    fShirtFlapVolume += fSkydiveRatio * 4.0f;
    fShirtFlapVolume += fParaDecelRatio * -6.0f;

    if (fShirtFlapVolume > m_fCurrentShirtFlapVolume)
        m_fCurrentShirtFlapVolume = MIN(m_fCurrentShirtFlapVolume + 5.0f, fShirtFlapVolume);
    else if (fShirtFlapVolume <= m_fCurrentShirtFlapVolume)
        m_fCurrentShirtFlapVolume = MAX(m_fCurrentShirtFlapVolume + -2.0f, fShirtFlapVolume);

    if (fShirtFlapVolume < -20.0f && m_fCurrentShirtFlapVolume < -20.0f)
        m_fCurrentShirtFlapVolume = fShirtFlapVolume;

    if (m_fCurrentShirtFlapVolume <= -100.0f)
        m_ShirtFlapTwinLoopSound.StopSoundAndForget();
    else
        PlayShirtFlap(m_fCurrentShirtFlapVolume, fShirtFlapFrequency);
}

void CAEPedAudioEntity::HandleFootstepEvent(tAudioEvent AudioEvent, float fVolumeOffsetdB, float fRelativeFrequency,
                                            UInt8 ForcedSurfaceType)
{
    Bool8 bLoadNewBank;
    short BankSlotID, SoundID;
    Int16 PlayPercentage;
    float fEventVolume;

    if (m_pParentPed->m_nPedFlags.bIsInTheAir)
        return;

    fEventVolume = m_pAudioEventVolumes[AudioEvent] + fVolumeOffsetdB;

    fEventVolume += CAEAudioUtility::GetRandomNumberInRange(-3, 3);

    PlayPercentage = 0;

    if (FindPlayerPed(-1) == (CPlayerPed *)m_pParentPed)
    {
        if (g_surfaceInfos.IsAudioWater(ForcedSurfaceType) ||
            g_surfaceInfos.IsAudioWater(m_pParentPed->m_LastMaterialToHaveBeenStandingOn))
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_SWIMMING, SND_BANK_SLOT_SWIMMING))
            {
                SoundID = CAEAudioUtility::GetRandomNumberInRange(0, 4);
                BankSlotID = 32;
                PlayPercentage = 50;
            }
            else
            {
                AEAudioHardware.LoadSoundBank(SND_BANK_GENRL_SWIMMING, SND_BANK_SLOT_SWIMMING);
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
                {
                    SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
                    BankSlotID = 41;
                }
                else
                {
                    AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
                    return;
                }
            }
        }
        else if (g_surfaceInfos.IsAudioConcrete(m_pParentPed->m_LastMaterialToHaveBeenStandingOn))
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
            {
                SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
                BankSlotID = 41;
            }
            else
            {
                AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
                return;
            }
        }
        else if (g_surfaceInfos.IsAudioGrass(m_pParentPed->m_LastMaterialToHaveBeenStandingOn) ||
                 g_surfaceInfos.IsAudioLongGrass(m_pParentPed->m_LastMaterialToHaveBeenStandingOn))
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GRASS, SND_BANK_SLOT_FOOTSTEPS_PLAYER))
            {
                SoundID = CAEAudioUtility::GetRandomNumberInRange(0, 4);
                BankSlotID = 30;
            }
            else
            {
                switch (AESoundManager.AreSoundsPlayingInBankSlot(30))
                {
                case 1:
                case 2:
                    AESoundManager.CancelSoundsInBankSlot(30, false);
                    break;
                }
                AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GRASS, SND_BANK_SLOT_FOOTSTEPS_PLAYER);
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
                {
                    SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
                    BankSlotID = 41;
                }
                else
                {
                    AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
                    return;
                }
            }
        }
        else if (g_surfaceInfos.IsAudioSand(m_pParentPed->m_LastMaterialToHaveBeenStandingOn))
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_SAND, SND_BANK_SLOT_FOOTSTEPS_PLAYER))
            {
                SoundID = CAEAudioUtility::GetRandomNumberInRange(0, 3);
                BankSlotID = 30;
            }
            else
            {
                switch (AESoundManager.AreSoundsPlayingInBankSlot(30))
                {
                case 1:
                case 2:
                    AESoundManager.CancelSoundsInBankSlot(30, false);
                    break;
                }
                AEAudioHardware.LoadSoundBank(SND_BANK_FEET_SAND, SND_BANK_SLOT_FOOTSTEPS_PLAYER);
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
                {
                    SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
                    BankSlotID = 41;
                }
                else
                {
                    AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
                    return;
                }
            }
        }
        else if (g_surfaceInfos.IsAudioGravel(m_pParentPed->m_LastMaterialToHaveBeenStandingOn))
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GRAVEL, SND_BANK_SLOT_FOOTSTEPS_PLAYER))
            {
                SoundID = CAEAudioUtility::GetRandomNumberInRange(0, 4);
                BankSlotID = 30;
            }
            else
            {
                switch (AESoundManager.AreSoundsPlayingInBankSlot(30))
                {
                case 1:
                case 2:
                    AESoundManager.CancelSoundsInBankSlot(30, false);
                    break;
                }
                AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GRAVEL, SND_BANK_SLOT_FOOTSTEPS_PLAYER);
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
                {
                    SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
                    BankSlotID = 41;
                }
                else
                {
                    AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
                    return;
                }
            }
        }
        else if (g_surfaceInfos.IsAudioWood(m_pParentPed->m_LastMaterialToHaveBeenStandingOn))
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_WOOD, SND_BANK_SLOT_FOOTSTEPS_PLAYER))
            {
                SoundID = CAEAudioUtility::GetRandomNumberInRange(0, 4);
                BankSlotID = 30;
            }
            else
            {
                switch (AESoundManager.AreSoundsPlayingInBankSlot(30))
                {
                case 1:
                case 2:
                    AESoundManager.CancelSoundsInBankSlot(30, false);
                    break;
                }
                AEAudioHardware.LoadSoundBank(SND_BANK_FEET_WOOD, SND_BANK_SLOT_FOOTSTEPS_PLAYER);
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
                {
                    SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
                    BankSlotID = 41;
                }
                else
                {
                    AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
                    return;
                }
            }
        }
        else if (g_surfaceInfos.IsAudioTile(m_pParentPed->m_LastMaterialToHaveBeenStandingOn))
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_TILE, SND_BANK_SLOT_FOOTSTEPS_PLAYER))
            {
                SoundID = CAEAudioUtility::GetRandomNumberInRange(0, 4);
                BankSlotID = 30;
            }
            else
            {
                switch (AESoundManager.AreSoundsPlayingInBankSlot(30))
                {
                case 1:
                case 2:
                    AESoundManager.CancelSoundsInBankSlot(30, false);
                    break;
                }
                AEAudioHardware.LoadSoundBank(SND_BANK_FEET_TILE, SND_BANK_SLOT_FOOTSTEPS_PLAYER);
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
                {
                    SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
                    BankSlotID = 41;
                }
                else
                {
                    AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
                    return;
                }
            }
        }
        else if (g_surfaceInfos.IsAudioMetal(m_pParentPed->m_LastMaterialToHaveBeenStandingOn))
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_METAL, SND_BANK_SLOT_FOOTSTEPS_PLAYER))
            {
                SoundID = CAEAudioUtility::GetRandomNumberInRange(0, 4);
                BankSlotID = 30;
            }
            else
            {
                switch (AESoundManager.AreSoundsPlayingInBankSlot(30))
                {
                case 1:
                case 2:
                    AESoundManager.CancelSoundsInBankSlot(30, false);
                    break;
                }
                AEAudioHardware.LoadSoundBank(SND_BANK_FEET_METAL, SND_BANK_SLOT_FOOTSTEPS_PLAYER);
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
                {
                    SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
                    BankSlotID = 41;
                }
                else
                {
                    AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
                    return;
                }
            }
        }
        else
        {
            if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
            {
                SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
                BankSlotID = 41;
            }
            else
            {
                AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
                return;
            }
        }
    }
    else
    {
        if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
        {
            AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
            return;
        }
        fEventVolume += -3.0f;
        SoundID = CAEAudioUtility::GetRandomNumberInRange(1, 5);
        BankSlotID = 41;
    }

    ScratchSound.Initialise(BankSlotID, SoundID, this, m_pParentPed->GetPosition(), fEventVolume, 1.0f,
                            fRelativeFrequency, 1.0f, 0, 160, 0.0588f, PlayPercentage);
    ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
    AESoundManager.RequestNewSound(&ScratchSound);
}

void CAEPedAudioEntity::HandleSkateEvent(tAudioEvent AudioEvent, float fVolumeOffsetdB, float fRelativeFrequency)
{
    short SoundID;
    float fEventVolume;

    if (m_pParentPed->m_nPedFlags.bIsInTheAir)
        return;

    fEventVolume = m_pAudioEventVolumes[AudioEvent] + fVolumeOffsetdB;

    fEventVolume += CAEAudioUtility::GetRandomNumberInRange(-3, 3);

    if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
    {
        AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
        return;
    }

    if (AudioEvent == 56)
        SoundID = 7;
    else
        SoundID = 8;

    ScratchSound.Initialise(SND_BANK_SLOT_FOOTSTEPS_GENERIC, SoundID, this, m_pParentPed->GetPosition(), fEventVolume,
                            1.0f, fRelativeFrequency, 1.0f, 0, 128, 0.0588f, 0);
    ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
    AESoundManager.RequestNewSound(&ScratchSound);
}

void CAEPedAudioEntity::HandleLandingEvent(tAudioEvent AudioEvent)
{
    short BankSlotID, SoundID;
    Int16 PlayPercentage;
    float fEventVolume;

    if (m_pParentPed->m_nPedFlags.bIsInTheAir)
        return;

    fEventVolume = m_pAudioEventVolumes[AudioEvent];

    if (g_surfaceInfos.IsAudioWater(m_pParentPed->m_LastMaterialToHaveBeenStandingOn))
    {
        if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_SWIMMING, SND_BANK_SLOT_SWIMMING))
        {
            AEAudioHardware.LoadSoundBank(SND_BANK_GENRL_SWIMMING, SND_BANK_SLOT_SWIMMING);
            return;
        }
        BankSlotID = 32;
        SoundID = CAEAudioUtility::GetRandomNumberInRange(0, 4);
        PlayPercentage = 50;
        fEventVolume = MAX(fEventVolume, 0.0f);
    }
    else
    {
        PlayPercentage = 0;
        if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
        {
            AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
            return;
        }
        BankSlotID = 41;
        if (AudioEvent == 58)
            SoundID = 6;
        else
            SoundID = 0;
    }

    ScratchSound.Initialise(BankSlotID, SoundID, this, m_pParentPed->GetPosition(), fEventVolume, 1.0f, 1.0f, 1.0f, 0,
                            160, 0.0588f, PlayPercentage);
    ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
    AESoundManager.RequestNewSound(&ScratchSound);
}

void CAEPedAudioEntity::HandlePedSwing(tAudioEvent AudioEvent, tAudioEvent SecondaryAudioEvent, UInt32 PlayDelayMs)
{
    short SwingSoundID;
    float fEventVolume, fSwingVolumeOffset, fSwingFrequencyScaling;
    CWeapon *pWeapon = m_pParentPed->GetWeapon();

    if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_WEAPONS, SND_BANK_SLOT_WEAPON_GEN))
    {
        if (!AudioEngine.IsLoadingTuneActive())
            AEAudioHardware.LoadSoundBank(SND_BANK_GENRL_WEAPONS, SND_BANK_SLOT_WEAPON_GEN);
        return;
    }

    fEventVolume = m_pAudioEventVolumes[AudioEvent];
    fSwingVolumeOffset = 0.0f;
    fSwingFrequencyScaling = 1.0f;
    SwingSoundID = -1;

    switch (pWeapon->m_eWeaponType)
    {
    case WEAPONTYPE_UNARMED:
    case WEAPONTYPE_BRASSKNUCKLE:
        fSwingVolumeOffset = -6.0f;
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 87;
        break;
    case WEAPONTYPE_GOLFCLUB:
        SwingSoundID = 47;
        break;
    case WEAPONTYPE_NIGHTSTICK:
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 86;
        break;
    case WEAPONTYPE_KNIFE:
        fSwingVolumeOffset = -3.0f;
        SwingSoundID = 88;
        break;
    case WEAPONTYPE_BASEBALLBAT:
    case WEAPONTYPE_SHOVEL:
        fSwingFrequencyScaling = 0.67f;
        SwingSoundID = 86;
        break;
    case WEAPONTYPE_POOL_CUE:
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 86;
        break;
    case WEAPONTYPE_KATANA:
        fSwingVolumeOffset = -3.0f;
        SwingSoundID = 88;
        break;
    case WEAPONTYPE_CHAINSAW:
        fSwingVolumeOffset = -6.0f;
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 87;
        break;
    case WEAPONTYPE_DILDO1:
    case WEAPONTYPE_DILDO2:
    case WEAPONTYPE_VIBE1:
    case WEAPONTYPE_VIBE2:
        fSwingVolumeOffset = -6.0f;
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 86;
        break;
    case WEAPONTYPE_FLOWERS:
        fSwingVolumeOffset = -6.0f;
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 87;
        break;
    case WEAPONTYPE_CANE:
        SwingSoundID = 47;
        break;
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_TEARGAS:
    case WEAPONTYPE_MOLOTOV:
        fSwingVolumeOffset = -6.0f;
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 87;
        break;
    case WEAPONTYPE_PISTOL:
    case WEAPONTYPE_PISTOL_SILENCED:
    case WEAPONTYPE_DESERT_EAGLE:
    case WEAPONTYPE_SHOTGUN:
    case WEAPONTYPE_SAWNOFF_SHOTGUN:
    case WEAPONTYPE_SPAS12_SHOTGUN:
    case WEAPONTYPE_MICRO_UZI:
    case WEAPONTYPE_MP5:
    case WEAPONTYPE_AK47:
    case WEAPONTYPE_M4:
    case WEAPONTYPE_TEC9:
    case WEAPONTYPE_COUNTRYRIFLE:
    case WEAPONTYPE_SNIPERRIFLE:
        fSwingVolumeOffset = -6.0f;
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 87;
        break;
    case WEAPONTYPE_FLAMETHROWER:
    case WEAPONTYPE_MINIGUN:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
    case WEAPONTYPE_DETONATOR:
    case WEAPONTYPE_SPRAYCAN:
    case WEAPONTYPE_EXTINGUISHER:
    case WEAPONTYPE_CAMERA:
    case WEAPONTYPE_NIGHTVISION:
    case WEAPONTYPE_INFRARED:
        fSwingVolumeOffset = -6.0f;
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 87;
        break;
    }

    switch (SecondaryAudioEvent)
    {
    case 64:
    case 65:
    case 66:
        fSwingVolumeOffset = -6.0f;
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 87;
        break;
    case 67:
    case 68:
        fSwingVolumeOffset = -2.0f;
        fSwingFrequencyScaling = 0.84f;
        SwingSoundID = 87;
        break;
    }

    if (SwingSoundID > -1)
    {
        ScratchSound.Initialise(SND_BANK_SLOT_WEAPON_GEN, SwingSoundID, this, m_pParentPed->GetPosition(),
                                fEventVolume + fSwingVolumeOffset, 1.0f, fSwingFrequencyScaling, 1.0f, 0, 128, 0.04f,
                                0);
        ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
        if (PlayDelayMs)
        {
            ScratchSound.SetRelativeFrequency(0.0f);
            ScratchSound.SetFrequencyVariance(0.0f);
            ScratchSound.SetClientVariable(CTimer::GetTimeInMilliseconds() + PlayDelayMs);
            ScratchSound.SetAudioEvent(AudioEvent);
            ScratchSound.SetIndividualEnvironment(4, TRUE);
        }
        AESoundManager.RequestNewSound(&ScratchSound);
    }
}

void CAEPedAudioEntity::HandlePedHit(tAudioEvent AudioEvent, CPhysical *pTargetPhysical, UInt8 TargetSurfaceType,
                                     float fVolumeOffsetdB, UInt32 PlayDelayMs)
{
    short AttackingSoundID, AttackedSoundID, AttackedBankSlotID;
    float fEventVolume, fAttackingVolumeOffset;
    float fAttackedVolumeOffset;
    float fFrequencyVariance;
    CWeapon *pWeapon = m_pParentPed->GetWeapon();

    if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_WEAPONS, SND_BANK_SLOT_WEAPON_GEN))
    {
        if (!AudioEngine.IsLoadingTuneActive())
            AEAudioHardware.LoadSoundBank(SND_BANK_GENRL_WEAPONS, SND_BANK_SLOT_WEAPON_GEN);
        return;
    }

    fEventVolume = m_pAudioEventVolumes[AudioEvent] + fVolumeOffsetdB;

    fAttackingVolumeOffset = 0.0f;
    fAttackedVolumeOffset = -3.0f;
    AttackedSoundID = -1;
    AttackedBankSlotID = 5;
    fFrequencyVariance = 0.0588f;

    switch (pWeapon->m_eWeaponType)
    {
    case WEAPONTYPE_UNARMED:
        AttackingSoundID = 58;
        break;
    // One group for every 44: arm64 leaves a block of its own for a second group with the same body (the grouping
    // and its place are unconfirmed: the case blocks have no lines)
    case WEAPONTYPE_BRASSKNUCKLE:
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_TEARGAS:
    case WEAPONTYPE_MOLOTOV:
    case WEAPONTYPE_PISTOL:
    case WEAPONTYPE_PISTOL_SILENCED:
    case WEAPONTYPE_DESERT_EAGLE:
    case WEAPONTYPE_SHOTGUN:
    case WEAPONTYPE_SAWNOFF_SHOTGUN:
    case WEAPONTYPE_SPAS12_SHOTGUN:
    case WEAPONTYPE_MICRO_UZI:
    case WEAPONTYPE_MP5:
    case WEAPONTYPE_AK47:
    case WEAPONTYPE_M4:
    case WEAPONTYPE_TEC9:
    case WEAPONTYPE_COUNTRYRIFLE:
    case WEAPONTYPE_SNIPERRIFLE:
    case WEAPONTYPE_FLAMETHROWER:
    case WEAPONTYPE_MINIGUN:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
    case WEAPONTYPE_DETONATOR:
    case WEAPONTYPE_SPRAYCAN:
    case WEAPONTYPE_EXTINGUISHER:
    case WEAPONTYPE_CAMERA:
        AttackingSoundID = 44;
        break;
    case WEAPONTYPE_GOLFCLUB:
        AttackingSoundID = 48;
        break;
    case WEAPONTYPE_NIGHTSTICK:
        AttackingSoundID = 35;
        break;
    case WEAPONTYPE_KNIFE:
        AttackingSoundID = 57;
        fFrequencyVariance = 0.03f;
        break;
    case WEAPONTYPE_BASEBALLBAT:
        AttackingSoundID = 34;
        break;
    case WEAPONTYPE_SHOVEL:
        AttackingSoundID = 75;
        break;
    case WEAPONTYPE_POOL_CUE:
        AttackingSoundID = 67;
        break;
    case WEAPONTYPE_KATANA:
        AttackingSoundID = 56;
        break;
    case WEAPONTYPE_DILDO1:
    case WEAPONTYPE_DILDO2:
    case WEAPONTYPE_VIBE1:
    case WEAPONTYPE_VIBE2:
        AttackingSoundID = 50;
        break;
    case WEAPONTYPE_FLOWERS:
        AttackingSoundID = 54;
        fFrequencyVariance = 0.07f;
        break;
    case WEAPONTYPE_CANE:
        AttackingSoundID = 46;
        break;
    case WEAPONTYPE_NIGHTVISION:
    case WEAPONTYPE_INFRARED:
        AttackingSoundID = 58;
        break;
    default:
        AttackingSoundID = -1;
        break;
    }

    if (pTargetPhysical && pTargetPhysical->GetIsTypePed())
    {
        switch (AudioEvent)
        {
        case 61:
            switch (pWeapon->m_eWeaponType)
            {
            case WEAPONTYPE_KNIFE:
            case WEAPONTYPE_KATANA:
                AttackingSoundID = -1;
                AttackedSoundID = 81;
                fAttackedVolumeOffset = -9.0f;
                break;
            case WEAPONTYPE_CHAINSAW:
                AttackingSoundID = -1;
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_BULLET_HITS, SND_BANK_SLOT_BULLET_HITS))
                {
                    AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(7, 9);
                    AttackedBankSlotID = 3;
                }
                break;
            case WEAPONTYPE_FLOWERS:
                break;
            case WEAPONTYPE_BASEBALLBAT:
                AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(40, 43);
                fAttackingVolumeOffset = -10.0f;
                break;
            case WEAPONTYPE_BRASSKNUCKLE:
                AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(40, 43);
                fAttackingVolumeOffset = 1.0f;
                break;
            default:
                AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(40, 43);
                fAttackingVolumeOffset = -15.0f;
                break;
            }
            break;
        case 62:
            switch (pWeapon->m_eWeaponType)
            {
            case WEAPONTYPE_KNIFE:
            case WEAPONTYPE_KATANA:
                AttackingSoundID = -1;
                AttackedSoundID = 81;
                fAttackedVolumeOffset = -9.0f;
                break;
            case WEAPONTYPE_CHAINSAW:
                AttackingSoundID = -1;
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_BULLET_HITS, SND_BANK_SLOT_BULLET_HITS))
                {
                    AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(7, 9);
                    AttackedBankSlotID = 3;
                }
                break;
            case WEAPONTYPE_FLOWERS:
                break;
            case WEAPONTYPE_BASEBALLBAT:
                AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(36, 39);
                fAttackingVolumeOffset = -10.0f;
                break;
            case WEAPONTYPE_BRASSKNUCKLE:
                AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(36, 39);
                fAttackingVolumeOffset = 1.0f;
                break;
            default:
                AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(36, 39);
                fAttackingVolumeOffset = -15.0f;
                break;
            }
            break;
        case 63:
            switch (pWeapon->m_eWeaponType)
            {
            case WEAPONTYPE_KNIFE:
            case WEAPONTYPE_KATANA:
                AttackingSoundID = -1;
                AttackedSoundID = 81;
                fAttackedVolumeOffset = -9.0f;
                break;
            case WEAPONTYPE_CHAINSAW:
                AttackingSoundID = -1;
                if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_BULLET_HITS, SND_BANK_SLOT_BULLET_HITS))
                {
                    AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(7, 9);
                    AttackedBankSlotID = 3;
                }
                break;
            case WEAPONTYPE_FLOWERS:
                break;
            case WEAPONTYPE_BASEBALLBAT:
                AttackedSoundID = 82;
                fAttackedVolumeOffset = -6.0f;
                fAttackingVolumeOffset = -10.0f;
                break;
            default:
                AttackedSoundID = 82;
                fAttackedVolumeOffset = -6.0f;
                fAttackingVolumeOffset = -15.0f;
                break;
            }
            break;
        case 64:
            AttackingSoundID = -1;
            AttackedSoundID = 82;
            fAttackedVolumeOffset = -6.0f;
            break;
        case 65:
        case 67:
            AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(40, 43);
            AttackingSoundID = 58;
            break;
        case 66:
            AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(36, 39);
            AttackingSoundID = 58;
            break;
        case 68:
            AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(59, 62);
            AttackingSoundID = -1;
            break;
        }
    }
    else
    {
        switch (AudioEvent)
        {
        case 61:
        case 62:
        case 63:
            fAttackingVolumeOffset = CAECollisionAudioEntity::GetSurfaceHardnessVolumeOffset(TargetSurfaceType);
            AudioEngine.ReportCollision(m_pParentPed, pTargetPhysical, 62, TargetSurfaceType,
                                        m_pParentPed->GetPosition(), NULL, 1.0f, 1.0f, true, false);
            break;
        case 64:
        case 68:
            AudioEngine.ReportCollision(m_pParentPed, pTargetPhysical, 62, TargetSurfaceType,
                                        m_pParentPed->GetPosition(), NULL, 1.0f, 1.0f, true, false);
            return;
        case 65:
        case 66:
        case 67:
            fAttackingVolumeOffset = CAECollisionAudioEntity::GetSurfaceHardnessVolumeOffset(TargetSurfaceType);
            AudioEngine.ReportCollision(m_pParentPed, pTargetPhysical, 62, TargetSurfaceType,
                                        m_pParentPed->GetPosition(), NULL, 1.0f, 1.0f, true, false);
            AttackingSoundID = 58;
            break;
        }
    }

    if (AttackingSoundID > -1)
    {
        ScratchSound.Initialise(SND_BANK_SLOT_WEAPON_GEN, AttackingSoundID, this, m_pParentPed->GetPosition(),
                                fEventVolume + fAttackingVolumeOffset, 1.0f, 1.0f, 1.0f, 0, 128, fFrequencyVariance, 0);
        ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
        if (PlayDelayMs)
        {
            ScratchSound.SetRelativeFrequency(0.0f);
            ScratchSound.SetFrequencyVariance(0.0f);
            ScratchSound.SetClientVariable(CTimer::GetTimeInMilliseconds() + PlayDelayMs);
            ScratchSound.SetAudioEvent(AudioEvent);
            ScratchSound.SetIndividualEnvironment(4, TRUE);
        }
        AESoundManager.RequestNewSound(&ScratchSound);
    }

    if (AttackedSoundID > -1)
    {
        ScratchSound.Initialise(AttackedBankSlotID, AttackedSoundID, this, m_pParentPed->GetPosition(),
                                fEventVolume + fAttackedVolumeOffset, 1.0f, 1.0f, 1.0f, 0, 128, 0.0588f, 0);
        ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
        if (PlayDelayMs)
        {
            ScratchSound.SetRelativeFrequency(0.0f);
            ScratchSound.SetFrequencyVariance(0.0f);
            ScratchSound.SetClientVariable(CTimer::GetTimeInMilliseconds() + PlayDelayMs);
            ScratchSound.SetAudioEvent(AudioEvent);
            ScratchSound.SetIndividualEnvironment(4, TRUE);
        }
        AESoundManager.RequestNewSound(&ScratchSound);
    }
}

void CAEPedAudioEntity::HandlePedJacked(tAudioEvent AudioEvent)
{
    short AttackedSoundID, AttackingSoundID;
    float fEventVolume;
    UInt32 LandTimeMs, HitTimeMs;

    if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_WEAPONS, SND_BANK_SLOT_WEAPON_GEN))
    {
        if (!AudioEngine.IsLoadingTuneActive())
            AEAudioHardware.LoadSoundBank(SND_BANK_GENRL_WEAPONS, SND_BANK_SLOT_WEAPON_GEN);
        return;
    }

    fEventVolume = m_pAudioEventVolumes[AudioEvent];
    AttackedSoundID = -1;
    AttackingSoundID = -1;
    HitTimeMs = LandTimeMs = CTimer::GetTimeInMilliseconds();

    switch (AudioEvent)
    {
    case 69:
        AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(40, 43);
        AttackingSoundID = 58;
        HitTimeMs += 500;
        LandTimeMs += 2133;
        break;
    case 70:
        AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(36, 39);
        AttackingSoundID = 50;
        HitTimeMs += 933;
        LandTimeMs += 2633;
        break;
    case 71:
        AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(40, 43);
        HitTimeMs += 900;
        LandTimeMs += 2800;
        break;
    case 72:
        AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(40, 43);
        AttackingSoundID = 58;
        HitTimeMs += 33;
        LandTimeMs += 366;
        break;
    case 73:
        AttackedSoundID = CAEAudioUtility::GetRandomNumberInRange(36, 39);
        HitTimeMs += 266;
        LandTimeMs += 833;
        break;
    }

    if (AttackingSoundID >= 0)
    {
        ScratchSound.Initialise(SND_BANK_SLOT_WEAPON_GEN, AttackingSoundID, this, m_pParentPed->GetPosition(),
                                fEventVolume, 2.0f, 0.0f, 1.0f, 0, 132, 0.0f, 0);
        ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
        ScratchSound.SetAudioEvent(AudioEvent);
        ScratchSound.SetClientVariable(HitTimeMs);
        AESoundManager.RequestNewSound(&ScratchSound);
    }

    if (AttackedSoundID >= 0)
    {
        ScratchSound.Initialise(SND_BANK_SLOT_WEAPON_GEN, AttackedSoundID, this, m_pParentPed->GetPosition(),
                                fEventVolume, 2.0f, 0.0f, 1.0f, 0, 132, 0.0f, 0);
        ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
        ScratchSound.SetAudioEvent(AudioEvent);
        ScratchSound.SetClientVariable(HitTimeMs);
        AESoundManager.RequestNewSound(&ScratchSound);
    }

    if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC))
    {
        ScratchSound.Initialise(SND_BANK_SLOT_FOOTSTEPS_GENERIC, 0, this, m_pParentPed->GetPosition(), fEventVolume,
                                2.0f, 0.0f, 1.0f, 0, 132, 0.0f, 0);
        ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
        ScratchSound.SetAudioEvent(AudioEvent);
        ScratchSound.SetClientVariable(LandTimeMs);
        AESoundManager.RequestNewSound(&ScratchSound);
    }
    else
        AEAudioHardware.LoadSoundBank(SND_BANK_FEET_GENERIC, SND_BANK_SLOT_FOOTSTEPS_GENERIC);
}

void CAEPedAudioEntity::HandleSwimSplash(tAudioEvent AudioEvent)
{
    short SoundID;
    float fEventVolume;

    if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_SWIMMING, SND_BANK_SLOT_SWIMMING))
    {
        AEAudioHardware.LoadSoundBank(SND_BANK_GENRL_SWIMMING, SND_BANK_SLOT_SWIMMING);
        return;
    }

    fEventVolume = m_pAudioEventVolumes[AudioEvent];

    SoundID = m_nLastSwimSplashSoundID + 1;
    if (SoundID > 4)
        SoundID = 0;
    m_nLastSwimSplashSoundID = SoundID;

    ScratchSound.Initialise(SND_BANK_SLOT_SWIMMING, SoundID, this, m_pParentPed->GetPosition(), fEventVolume, 1.0f,
                            1.0f, 1.0f, 0, 0, 0.0f, 0);
    ScratchSound.SetFrequencyVariance(0.0588f);
    ScratchSound.SetIndividualEnvironment(128, TRUE);
    ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
    AESoundManager.RequestNewSound(&ScratchSound);
}

void CAEPedAudioEntity::HandleSwimWake(tAudioEvent AudioEvent)
{
    float fEventVolume;

    if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntityAndPhysical(AudioEvent, this, m_pParentPed))
    {
        if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_COLLISIONS, SND_BANK_SLOT_COLLISIONS))
        {
            if (!AudioEngine.IsLoadingTuneActive())
                AEAudioHardware.LoadSoundBank(SND_BANK_GENRL_COLLISIONS, SND_BANK_SLOT_COLLISIONS);
            return;
        }

        fEventVolume = m_pAudioEventVolumes[AudioEvent] + -20.0f;

        ScratchSound.Initialise(SND_BANK_SLOT_COLLISIONS, 3, this, m_pParentPed->GetPosition(), fEventVolume, 1.0f,
                                1.0f, 1.0f, 0, 0, 0.0f, 0);
        ScratchSound.SetRelativeFrequency(0.75f);
        ScratchSound.SetEnvironment(132);
        ScratchSound.SetAudioEvent(AudioEvent);
        ScratchSound.RegisterWithPhysicalEntity(m_pParentPed);
        AESoundManager.RequestNewSound(&ScratchSound);
    }

    m_nLastSwimWakeTriggerTimeMs = CTimer::GetTimeInMilliseconds();
}

void CAEPedAudioEntity::TurnOnJetPack()
{
    if (!m_pParentPed)
        return;

    if (m_bJetPackOn)
        return;

    if (m_pJetPackGasSound)
        return;

    if (m_pJetPackThrustSound)
        return;

    if (m_pJetPackRoarSound)
        return;

    m_bJetPackOn = true;

    m_fCurrentJetPackThrustVolume = AE_JETPACK_THRUST_MIN_VOLUME;
    m_fCurrentJetPackGasVolume = AE_JETPACK_GAS_MIN_VOLUME;
    m_fCurrentJetPackRoarVolume = AE_JETPACK_ROAR_MIN_VOLUME;
    m_fCurrentJetPackRoarFrequency = AE_JETPACK_ROAR_MIN_FREQ;

    ScratchSound.Initialise(SND_BANK_SLOT_VEHICLE_GEN, 26, this, m_pParentPed->GetPosition(), -100.0f, 1.0f, 1.0f, 1.0f,
                            0, 0, 0.0f, 0);
    ScratchSound.SetRelativeFrequency(1.0f);
    ScratchSound.SetEnvironment(4);
    m_pJetPackThrustSound = AESoundManager.RequestNewSound(&ScratchSound);

    ScratchSound.Initialise(SND_BANK_SLOT_WEAPON_GEN, 10, this, m_pParentPed->GetPosition(), -100.0f, 1.0f, 1.0f, 1.0f,
                            0, 0, 0.0f, 0);
    ScratchSound.SetRelativeFrequency(1.0f);
    ScratchSound.SetEnvironment(4);
    m_pJetPackGasSound = AESoundManager.RequestNewSound(&ScratchSound);

    ScratchSound.Initialise(SND_BANK_SLOT_FRONTEND_GAME, 0, this, m_pParentPed->GetPosition(), -100.0f, 1.0f, 1.0f,
                            1.0f, 0, 0, 0.0f, 0);
    ScratchSound.SetRelativeFrequency(1.0f);
    ScratchSound.SetEnvironment(4);
    m_pJetPackRoarSound = AESoundManager.RequestNewSound(&ScratchSound);
}

void CAEPedAudioEntity::TurnOffJetPack()
{
    StopJetPackSound();
    m_bJetPackOn = false;
}

void CAEPedAudioEntity::UpdateJetPack(float fThrust, float fAngle)
{
    float fThrustFrequency;
    float fGasFrequency;
    float fRoarFrequency;

    if (m_bJetPackOn && m_pJetPackGasSound && m_pJetPackThrustSound && m_pJetPackRoarSound)
    {
        if (fThrust > 0.5f)
        {
            m_fCurrentJetPackThrustVolume =
                MIN(m_fCurrentJetPackThrustVolume + AE_THRUST_INC, AE_JETPACK_THRUST_MAX_VOLUME);
            m_fCurrentJetPackGasVolume = MAX(m_fCurrentJetPackGasVolume + AE_GAS_DEC, AE_JETPACK_GAS_MIN_VOLUME);
            m_fCurrentJetPackRoarVolume = MIN(m_fCurrentJetPackRoarVolume + AE_ROAR_INC, AE_JETPACK_ROAR_MAX_VOLUME);
            m_fCurrentJetPackRoarFrequency =
                MIN(m_fCurrentJetPackRoarFrequency + AE_ROAR_FREQ_INC, AE_JETPACK_ROAR_MAX_FREQ);
        }
        else
        {
            m_fCurrentJetPackThrustVolume =
                MAX(m_fCurrentJetPackThrustVolume + AE_THRUST_DEC, AE_JETPACK_THRUST_MIN_VOLUME);
            m_fCurrentJetPackGasVolume = MIN(m_fCurrentJetPackGasVolume + AE_GAS_INC, AE_JETPACK_GAS_MAX_VOLUME);
            m_fCurrentJetPackRoarVolume = MAX(m_fCurrentJetPackRoarVolume + AE_ROAR_DEC, AE_JETPACK_ROAR_MIN_VOLUME);
            m_fCurrentJetPackRoarFrequency =
                MAX(m_fCurrentJetPackRoarFrequency + AE_ROAR_FREQ_DEC, AE_JETPACK_ROAR_MIN_FREQ);
        }

        fThrustFrequency = ABS(CMaths::Sin(fAngle)) * AE_JETPACK_THRUST_FREQ_RANGE + AE_JETPACK_THRUST_MAX_FREQ;
        fRoarFrequency = ABS(CMaths::Sin(fAngle)) * AE_JETPACK_ROAR_FREQ_RANGE_ANGLE + 1.0f;
        fGasFrequency = AE_JETPACK_GAS_MIN_FREQ;

        m_pJetPackThrustSound->SetEmittedVolume(m_fCurrentJetPackThrustVolume + AE_JETPACK_MASTER_VOLUME);
        m_pJetPackThrustSound->SetRelativeFrequency(fThrustFrequency);

        m_pJetPackGasSound->SetEmittedVolume(m_fCurrentJetPackGasVolume + AE_JETPACK_MASTER_VOLUME);
        m_pJetPackGasSound->SetRelativeFrequency(fGasFrequency);

        m_pJetPackRoarSound->SetEmittedVolume(m_fCurrentJetPackRoarVolume + AE_JETPACK_MASTER_VOLUME);
        m_pJetPackRoarSound->SetRelativeFrequency(fRoarFrequency * m_fCurrentJetPackRoarFrequency);
    }
}

void CAEPedAudioEntity::StopJetPackSound()
{
    if (m_pJetPackThrustSound)
    {
        m_pJetPackThrustSound->StopSoundAndForget();
        m_pJetPackThrustSound = NULL;
    }

    if (m_pJetPackGasSound)
    {
        m_pJetPackGasSound->StopSoundAndForget();
        m_pJetPackGasSound = NULL;
    }

    if (m_pJetPackRoarSound)
    {
        m_pJetPackRoarSound->StopSoundAndForget();
        m_pJetPackRoarSound = NULL;
    }
}

void CAEPedAudioEntity::PlayShirtFlap(float fVolume, float fFrequency)
{
    CAESound LocalSound;

    if (!m_ShirtFlapTwinLoopSound.GetCurrentlyInUse())
    {
        m_ShirtFlapTwinLoopSound.Initialise(SND_BANK_SLOT_WEAPON_GEN, 19, 20, this, 200, 1000, -1, -1);
        m_ShirtFlapTwinLoopSound.PlayTwinLoopSound(m_pParentPed->GetPosition(), fVolume, fFrequency, 2.0f, 1.0f, 0);
    }
    else
        m_ShirtFlapTwinLoopSound.UpdateTwinLoopSound(m_pParentPed->GetPosition(), fVolume, fFrequency);
}

void CAEPedAudioEntity::PlayWindRush(float fVolume, float fFrequency)
{
}
