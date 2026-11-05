#include "AEScriptAudioEntity.h"
#include "PC/GameAudioEvents.h"
#include "PC/SoundBankSlots.h"
#include "PC/SoundBanks.h"
#include "AEAudioHardware.h"
#include "AEAudioUtility.h"
#include "AESoundManager.h"
#include "AEAmbienceTrackManager.h"
#include "AEVehicleAudioEntity.h"
#include "AudioEngine.h"
#include "../Core/Physical.h"
#include "../Maths/Maths.h"
#include "../Core/Timer.h"
#include "../Core/localisation.h"
#include "../Peds/Ped.h"

void CAEScriptAudioEntity::Reset()
{
    for (int i = 0; i < 4; i++)
        ClearMissionAudio(i);

    m_bInACrane = false;
    m_bMiniGameOneShotTriggered = false;
    m_pCrane = NULL;

    m_fMissionSoundEnvelopePhase = 2.0f;
}

void CAEScriptAudioEntity::ClearMissionAudio(UInt8 Slot)
{
    if (Slot < 4)
    {
        AESoundManager.CancelSoundsInBankSlot(Slot + SND_BANK_SLOT_MISSION1, true);
        m_MissionSlotSettings[Slot].pAttachedPhysical = NULL;
        m_MissionSlotSettings[Slot].pSound = NULL;
        m_MissionSlotSettings[Slot].vAudioPosition = CVector(-1000.0f, -1000.0f, -1000.0f);
    }
}

void CAEScriptAudioEntity::Service()
{
    CVector vPosition(-1000.0f, -1000.0f, -1000.0f);

    if (m_pCrane && !AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(1019, this))
        PlayResidentSoundEvent(40, 44, 0, 1019, vPosition, m_pCrane, 0.0f, 1.0f, 0, 2.5f);
}

void CAEScriptAudioEntity::PlayResidentSoundEvent(Int16 BankSlotID, Int16 BankID, Int16 SoundID, UInt16 Event,
                                                  CVector &vPosition, CPhysical *pPhysical, float fVolumeOffsetdB,
                                                  float fFrequencyScaling, Int16 StartPercentage, float fRolloff)
{
    CVector vSoundPosition;
    Bool16 bFrontEnd;

    if (!AEAudioHardware.IsSoundBankLoaded(BankID, BankSlotID))
        return;

    float fVolume = m_pAudioEventVolumes[Event] + fVolumeOffsetdB;

    if (pPhysical)
    {
        vSoundPosition = pPhysical->GetPosition();
        bFrontEnd = false;
    }
    else if ((vPosition.x == -1000.0f && vPosition.y == -1000.0f && vPosition.z == -1000.0f) ||
             (vPosition.x == 0.0f && vPosition.y == 0.0f && vPosition.z == 0.0f))
    {
        vSoundPosition = CVector(0.0f, 1.0f, 0.0f);
        bFrontEnd = true;
    }
    else
    {
        vSoundPosition = vPosition;
        bFrontEnd = false;
    }

    ScratchSound.Initialise(BankSlotID, SoundID, this, vSoundPosition, fVolume, fRolloff, fFrequencyScaling, 1.0f, 0, 0,
                            0.0f, 0);
    ScratchSound.SetPlayTime(StartPercentage);
    ScratchSound.SetEnvironment(38);
    ScratchSound.SetIndividualEnvironment(1, bFrontEnd);

    if (pPhysical)
    {
        ScratchSound.SetIndividualEnvironment(128, true);
        ScratchSound.RegisterWithPhysicalEntity(pPhysical);
    }

    ScratchSound.SetAudioEvent(Event);
    AESoundManager.RequestNewSound(&ScratchSound);
}

void CAEScriptAudioEntity::AddAudioEvent(tAudioEvent AudioEvent)
{
}

void CAEScriptAudioEntity::UpdateParameters(CAESound *pSound, Int16 PlayTime)
{
    Int32 CurrentTimeMs;
    float fEventVolume, fOldEmittedVolume, fOldFrequencyScaling;
    CVector vNull(-1000.0f, -1000.0f, -1000.0f);

    if (!pSound)
        return;

    for (int i = 0; i < 4; i++)
    {
        if (pSound == m_MissionSlotSettings[i].pSound)
        {
            if (PlayTime == -1)
            {
                m_MissionSlotSettings[i].pSound = NULL;
                return;
            }

            if (m_MissionSlotSettings[i].pAttachedPhysical)
                pSound->SetPosition(m_MissionSlotSettings[i].pAttachedPhysical->GetPosition());
        }
        else
        {
            CurrentTimeMs = CTimer::GetTimeInMilliseconds();

            switch (pSound->GetAudioEvent())
            {
            case 1042:
            case 1167:
            case 1177:
                if (CurrentTimeMs > m_nLastMiniGameLoopTriggerTimeMs + 300)
                {
                    pSound->StopSoundAndForget();
                    m_nLastMiniGameLoopTriggerTimeMs = 0;
                }
                break;
            case 1086:
                if (CurrentTimeMs > m_nLastMiniGameLoopTriggerTimeMs + 4500)
                {
                    fOldEmittedVolume = pSound->GetEmittedVolume();
                    if (fOldEmittedVolume > -40.0f)
                        pSound->SetEmittedVolume(fOldEmittedVolume - 0.1f);
                    else
                    {
                        pSound->StopSoundAndForget();
                        m_nLastMiniGameLoopTriggerTimeMs = 0;
                    }

                    fOldFrequencyScaling = pSound->GetRelativeFrequency();
                    if (fOldFrequencyScaling > 0.0f)
                        pSound->SetRelativeFrequency(CMaths::Max(fOldFrequencyScaling - 0.001f, 0.0f));
                }

                if (CurrentTimeMs > m_nLastMiniGameLoopTriggerTimeMs + 4800 && !m_bMiniGameOneShotTriggered)
                {
                    PlayMissionBankSound(1160, vNull, NULL, CAEAudioUtility::GetRandomNumberInRange(1, 3), 3, false,
                                         0.0f, 2.0f, 1.0f);
                    m_bMiniGameOneShotTriggered = true;
                }
                break;
            case 104:
                if (CurrentTimeMs > m_nLastMiniGameLoopTriggerTimeMs + 300)
                {
                    pSound->StopSoundAndForget();
                    m_nLastMiniGameLoopTriggerTimeMs = 0;
                    PlayResidentSoundEvent(40, 44, 2, 1021, *pSound->GetpPosition(),
                                           (CPhysical *)pSound->GetpPhysicalEntity(), -12.0f, 1.0f, 0, 2.5f);
                }
                else
                {
                    pSound->SetEmittedVolume(m_fCraneVolume);
                    pSound->SetRelativeFrequency(m_fCraneFrequencyScaling);
                }
                break;
            case 1113:
                fEventVolume = m_pAudioEventVolumes[1113];
                if (m_fMissionSoundEnvelopePhase == 1.0f)
                {
                    if (pSound->GetEmittedVolume() < fEventVolume)
                        pSound->SetEmittedVolume(CMaths::Min(pSound->GetEmittedVolume() + 0.1f, fEventVolume));
                }
                else if (m_fMissionSoundEnvelopePhase == 2.0f)
                {
                    if (pSound->GetEmittedVolume() > fEventVolume - 18.0f)
                        pSound->SetEmittedVolume(CMaths::Max(pSound->GetEmittedVolume() - 0.1f, fEventVolume - 18.0f));
                    else
                        pSound->StopSoundAndForget();
                }
                break;
            case 1118:
                fEventVolume = m_pAudioEventVolumes[1118];
                if (m_fMissionSoundEnvelopePhase == 1.0f)
                {
                    if (pSound->GetEmittedVolume() < fEventVolume)
                        pSound->SetEmittedVolume(CMaths::Min(pSound->GetEmittedVolume() + 0.1f, fEventVolume));
                }
                else if (m_fMissionSoundEnvelopePhase == 2.0f)
                {
                    if (pSound->GetEmittedVolume() > fEventVolume - 18.0f)
                        pSound->SetEmittedVolume(CMaths::Max(pSound->GetEmittedVolume() - 0.1f, fEventVolume - 18.0f));
                    else
                        pSound->StopSoundAndForget();
                }
                break;
            case 1147:
                if (CurrentTimeMs > m_nLastMiniGameLoopTriggerTimeMs + 500)
                {
                    pSound->StopSoundAndForget();
                    m_nLastMiniGameLoopTriggerTimeMs = 0;
                }
                break;
            }
        }
    }
}

void CAEScriptAudioEntity::PlayMissionBankSound(UInt16 Event, CVector &vPosition, CPhysical *pPhysical, Int16 SoundID,
                                                UInt8 Slot, Bool8 bInhibitOverlap, float fVolumeOffsetdB,
                                                float fRolloff, float fFrequencyScaling)
{
    Bool8 bFrontend;
    float fEventVolume;
    CVector vSoundPosition;

    if (Slot != 2 && Slot != 3)
        return;

    if (bInhibitOverlap && AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(Event, this))
        return;

    if (!AEAudioHardware.IsSoundBankLoaded(m_MissionSlotSettings[Slot].BankID, Slot + SND_BANK_SLOT_MISSION1))
        return;

    fEventVolume = m_pAudioEventVolumes[Event] + fVolumeOffsetdB;

    if (pPhysical)
    {
        vSoundPosition = pPhysical->GetPosition();
        bFrontend = false;
    }
    else if (vPosition == CVector(-1000.0f, -1000.0f, -1000.0f) || vPosition == CVector(0.0f, 0.0f, 0.0f))
    {
        vSoundPosition = CVector(0.0f, 1.0f, 0.0f);
        bFrontend = true;
    }
    else if (vPosition == CVector(-1.0f, 0.0f, 0.0f) || vPosition == CVector(1.0f, 0.0f, 0.0f))
    {
        vSoundPosition = vPosition;
        bFrontend = true;
    }
    else
    {
        vSoundPosition = vPosition;
        bFrontend = false;
    }

    ScratchSound.Initialise(Slot + SND_BANK_SLOT_MISSION1, SoundID, this, vSoundPosition, fEventVolume, fRolloff,
                            fFrequencyScaling, 1.0f, 0, 0, 0.0f, 0);
    ScratchSound.SetEnvironment(6);
    ScratchSound.SetIndividualEnvironment(1, bFrontend);

    if (pPhysical)
    {
        ScratchSound.SetIndividualEnvironment(128, true);
        ScratchSound.RegisterWithPhysicalEntity(pPhysical);
    }

    ScratchSound.SetAudioEvent(Event);
    AESoundManager.RequestNewSound(&ScratchSound);
}

void CAEScriptAudioEntity::PreloadMissionAudio(UInt8 Slot, tAudioEvent ScriptSlotAudioEvent)
{
    if (Slot >= 4)
        return;

    if (IsMissionAudioSampleFinished(Slot))
    {
        if (CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
                &ScriptSlotAudioEvent, &m_MissionSlotSettings[Slot].BankID, &m_MissionSlotSettings[Slot].SoundID, Slot))
        {
            if (m_MissionSlotSettings[Slot].SoundID >= 0)
                AEAudioHardware.LoadSound(m_MissionSlotSettings[Slot].BankID, m_MissionSlotSettings[Slot].SoundID,
                                          Slot + SND_BANK_SLOT_MISSION1);
            else
                AEAudioHardware.LoadSoundBank(m_MissionSlotSettings[Slot].BankID, Slot + SND_BANK_SLOT_MISSION1);

            m_MissionSlotSettings[Slot].AudioEvent = ScriptSlotAudioEvent;
            m_MissionSlotSettings[Slot].pAttachedPhysical = NULL;
            m_MissionSlotSettings[Slot].vAudioPosition = CVector(-1000.0f, -1000.0f, -1000.0f);
        }
    }
}

Bool8 CAEScriptAudioEntity::IsMissionAudioSampleFinished(UInt8 Slot)
{
    if (Slot >= 4)
        return true;

    if (Slot >= 2)
        return !AESoundManager.AreSoundsPlayingInBankSlot(Slot + SND_BANK_SLOT_MISSION1);

    return m_MissionSlotSettings[Slot].pSound == NULL;
}

UInt8 CAEScriptAudioEntity::GetMissionAudioLoadingStatus(UInt8 Slot)
{
    if (Slot < 4 && m_MissionSlotSettings[Slot].BankID >= 0)
    {
        if (m_MissionSlotSettings[Slot].SoundID >= 0)
            return AEAudioHardware.GetSoundLoadingStatus(
                m_MissionSlotSettings[Slot].BankID, m_MissionSlotSettings[Slot].SoundID, Slot + SND_BANK_SLOT_MISSION1);
        return AEAudioHardware.GetSoundBankLoadingStatus(m_MissionSlotSettings[Slot].BankID,
                                                         Slot + SND_BANK_SLOT_MISSION1);
    }

    return 1;
}

void CAEScriptAudioEntity::PlayLoadedMissionAudio(UInt8 Slot)
{
    Bool8 bDialogue, bFrontend;
    float fEventVolume;
    CVector vPosition;
    CAESound newSound;

    if (Slot < 4 && m_MissionSlotSettings[Slot].BankID >= 0 && m_MissionSlotSettings[Slot].SoundID >= 0 &&
        GetMissionAudioLoadingStatus(Slot) == 1)
    {
        if (m_MissionSlotSettings[Slot].AudioEvent == 0xffff)
        {
            fEventVolume = -100.0f;
            bDialogue = false;
        }
        else
        {
            fEventVolume = m_pAudioEventVolumes[m_MissionSlotSettings[Slot].AudioEvent];

            if (Slot < 2)
            {
                if (m_pAudioEventVolumes[m_MissionSlotSettings[Slot].AudioEvent] == -128)
                    fEventVolume = 6.0f;
                bDialogue = true;
            }
            else
                bDialogue = false;
        }

        if (m_MissionSlotSettings[Slot].pAttachedPhysical)
        {
            vPosition = m_MissionSlotSettings[Slot].pAttachedPhysical->GetPosition();
            bFrontend = false;
        }
        else if (m_MissionSlotSettings[Slot].vAudioPosition == CVector(-1000.0f, -1000.0f, -1000.0f) ||
                 m_MissionSlotSettings[Slot].vAudioPosition == CVector(0.0f, 0.0f, 0.0f))
        {
            vPosition = CVector(0.0f, 1.0f, 0.0f);
            bFrontend = true;
        }
        else
        {
            vPosition = m_MissionSlotSettings[Slot].vAudioPosition;
            bFrontend = false;
        }

        newSound.Initialise(Slot + SND_BANK_SLOT_MISSION1, m_MissionSlotSettings[Slot].SoundID, this, vPosition,
                            fEventVolume, 2.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
        newSound.SetEnvironment(14);
        newSound.SetIndividualEnvironment(1, bFrontend);
        newSound.SetIndividualEnvironment(256, bDialogue);
        newSound.SetIndividualEnvironment(512, bDialogue);
        newSound.SetIndividualEnvironment(2048, bDialogue);
        m_MissionSlotSettings[Slot].pSound = AESoundManager.RequestNewSound(&newSound);
    }
}

tAudioEvent CAEScriptAudioEntity::GetMissionAudioEvent(UInt8 Slot)
{
    return m_MissionSlotSettings[Slot].AudioEvent;
}

CVector *CAEScriptAudioEntity::GetMissionAudioPosition(UInt8 Slot)
{
    if (m_MissionSlotSettings[Slot].pAttachedPhysical)
        return &m_MissionSlotSettings[Slot].pAttachedPhysical->GetPosition();

    if (m_MissionSlotSettings[Slot].vAudioPosition == CVector(-1000.0f, -1000.0f, -1000.0f))
        return NULL;

    if (m_MissionSlotSettings[Slot].vAudioPosition == CVector(0.0f, 0.0f, 0.0f))
        return NULL;

    return &m_MissionSlotSettings[Slot].vAudioPosition;
}

void CAEScriptAudioEntity::SetMissionAudioPosition(UInt8 Slot, CVector &vPosition)
{
    m_MissionSlotSettings[Slot].vAudioPosition = vPosition;
    m_MissionSlotSettings[Slot].pAttachedPhysical = NULL;
}

void CAEScriptAudioEntity::AttachMissionAudioToPhysical(UInt8 Slot, CPhysical *pPhysical)
{
    m_MissionSlotSettings[Slot].pAttachedPhysical = pPhysical;
    m_MissionSlotSettings[Slot].vAudioPosition = CVector(-1000.0f, -1000.0f, -1000.0f);
}

void CAEScriptAudioEntity::ReportMissionAudioEvent(UInt16 Event, CVector &vPosition)
{
    ProcessMissionAudioEvent(Event, vPosition, NULL, 0.0f, 1.0f);
}

void CAEScriptAudioEntity::ProcessMissionAudioEvent(UInt16 Event, CVector &vPosition, CPhysical *pPhysical,
                                                    float fVolumeOffsetdB, float fFrequencyScaling)
{
    CVector vSoundPosition;

    switch (Event)
    {
    case 1000:
        CAEVehicleAudioEntity::DisableHelicoptors();
        break;
    case 1001:
        CAEVehicleAudioEntity::EnableHelicoptors();
        break;
    case 1042:
        PlayMissionBankSound(1042, vPosition, pPhysical, 0, 3, true, 0.0f, 2.0f, 1.0f);
        m_nLastMiniGameLoopTriggerTimeMs = CTimer::GetTimeInMilliseconds();
        break;
    case 1043:
        PlayMissionBankSound(1043, vPosition, pPhysical, 2, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1044:
        PlayMissionBankSound(1044, vPosition, pPhysical, 1, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1045:
        PlayMissionBankSound(1045, vPosition, pPhysical, 5, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1046:
        PlayMissionBankSound(1046, vPosition, pPhysical, 4, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1047:
        PlayMissionBankSound(1047, vPosition, pPhysical, 3, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1048:
        PlayMissionBankSound(1048, vPosition, pPhysical, 7, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1049:
        PlayMissionBankSound(1049, vPosition, pPhysical, 6, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1050:
        PlayMissionBankSound(1050, vPosition, pPhysical, 9, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1051:
        PlayMissionBankSound(1051, vPosition, pPhysical, 10, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1041:
        PlayMissionBankSound(1041, vPosition, pPhysical, 8, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1068:
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(150);
        break;
    case 1069:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 1059:
        PlayMissionBankSound(1059, vPosition, pPhysical, 5, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1060:
        PlayMissionBankSound(1060, vPosition, pPhysical, 2, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1061:
        PlayMissionBankSound(1061, vPosition, pPhysical, 3, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1064:
        PlayMissionBankSound(1064, vPosition, pPhysical, 6, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1065:
        PlayMissionBankSound(1065, vPosition, pPhysical, 0, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1066:
        PlayMissionBankSound(1066, vPosition, pPhysical, 1, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1067:
        PlayMissionBankSound(1067, vPosition, pPhysical, 4, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1062:
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(153);
        break;
    case 1063:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 1120:
        PlayMissionBankSound(1120, vPosition, pPhysical, 0, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1121:
        PlayMissionBankSound(1121, vPosition, pPhysical, 1, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1122:
        PlayMissionBankSound(1122, vPosition, pPhysical, 2, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1123:
        PlayMissionBankSound(1123, vPosition, pPhysical, 4, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1124:
        PlayMissionBankSound(1124, vPosition, pPhysical, 5, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1158:
        PlayMissionBankSound(1158, vPosition, pPhysical, 3, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1142:
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(160);
        break;
    case 1143:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 1070:
        PlayMissionBankSound(1070, vPosition, pPhysical, 6, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1071:
        PlayMissionBankSound(1071, vPosition, pPhysical, 4, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1072:
        PlayMissionBankSound(1072, vPosition, pPhysical, 2, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1073:
        PlayMissionBankSound(1073, vPosition, pPhysical, 5, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1074:
        PlayMissionBankSound(1074, vPosition, pPhysical, 1, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1075:
        PlayMissionBankSound(1075, vPosition, pPhysical, 1, 3, false, 0.0f, 2.0f, 0.79f);
        break;
    case 1078:
        PlayMissionBankSound(1078, vPosition, pPhysical, 3, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1167:
        PlayMissionBankSound(1167, vPosition, pPhysical, 0, 3, true, 0.0f, 2.0f, 1.0f);
        m_nLastMiniGameLoopTriggerTimeMs = CTimer::GetTimeInMilliseconds();
        break;
    case 1076:
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(141);
        break;
    case 1077:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 1170:
        PlayMissionBankSound(1170, vPosition, pPhysical, 6, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1171:
        PlayMissionBankSound(1171, vPosition, pPhysical, 1, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1172:
        PlayMissionBankSound(1172, vPosition, pPhysical, 2, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1173:
        PlayMissionBankSound(1173, vPosition, pPhysical, 5, 3, false, 0.0f, 2.0f, 0.67f);
        break;
    case 1174:
        PlayMissionBankSound(1174, vPosition, pPhysical, 5, 3, false, 0.0f, 2.0f, 0.79f);
        break;
    case 1175:
        PlayMissionBankSound(1175, vPosition, pPhysical, 5, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1176:
        PlayMissionBankSound(1176, vPosition, pPhysical, 8, 3, true, 0.0f, 2.0f, 0.38f);
        break;
    case 1177:
        PlayMissionBankSound(1177, vPosition, pPhysical, 0, 3, true, 0.0f, 2.0f, 1.0f);
        m_nLastMiniGameLoopTriggerTimeMs = CTimer::GetTimeInMilliseconds();
        break;
    case 1178:
        PlayMissionBankSound(1178, vPosition, pPhysical, 3, 3, true, 0.0f, 2.0f, 1.0f);
        break;
    case 1179:
        PlayMissionBankSound(1179, vPosition, pPhysical, 4, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1180:
        PlayMissionBankSound(1180, vPosition, pPhysical, 7, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1181:
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(172);
        break;
    case 1182:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 1035:
    case 1153:
        if (pPhysical)
            m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_OPENING, pPhysical->GetPosition(), 0.0f, 1.0f);
        else
            m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_OPENING, vPosition, 0.0f, 1.0f);
        break;
    case 1036:
    case 1154:
    case 1166:
        if (pPhysical)
            m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_OPENED, pPhysical->GetPosition(), 0.0f, 1.0f);
        else
            m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_OPENED, vPosition, 0.0f, 1.0f);
        break;
    case 1157:
        if (pPhysical)
            AudioEngine.ReportWeaponEvent(AUDIO_EVENT_WEAPON_FIRE, WEAPONTYPE_M4, pPhysical);
        break;
    case 1132:
        if (pPhysical)
            AudioEngine.ReportWeaponEvent(AUDIO_EVENT_WEAPON_FIRE, WEAPONTYPE_CAMERA, pPhysical);
        else
            PlayResidentSoundEvent(5, 143, 45, 1132, vPosition, NULL, 0.0f, 1.0f, 0, 1.0f);
        break;
    // Two events the switch ignores (they go to the default in the original's jump table): SimplifyCFG drops the
    // labels, moving the last two cases (1150 and 1190) into their slots, which gives the original's literal pool
    // (the shared ReportFrontendAudioEvent block's AudioEngine entry). The values and the place are unconfirmed:
    // any two unused values here or a few cases later match, and the original's line table has one line with no
    // code between case 1132's break (line 745) and case 1159 (747).
    case 1037:
    case 1038:
        break;
    case 1159:
        if (pPhysical)
            m_ExplosionAudioEntity.AddAudioEvent(AUDIO_EVENT_EXPLOSION, pPhysical->GetPosition(), 0.0f);
        else
            m_ExplosionAudioEntity.AddAudioEvent(AUDIO_EVENT_EXPLOSION, vPosition, 0.0f);
        break;
    case 1145:
        PlayResidentSoundEvent(2, 39, 19, 1145, vPosition, pPhysical, 0.0f, 1.0f, 65, 1.0f);
        break;
    case 1100:
        if (m_nMeshGateTriggerCount == 0)
            PlayResidentSoundEvent(2, 39, 70, 1100, vPosition, pPhysical, 0.0f, 1.0f, 62, 1.0f);
        else
            PlayResidentSoundEvent(2, 39, 69, 1100, vPosition, pPhysical, 0.0f, 1.0f, 63, 1.0f);
        m_nMeshGateTriggerCount = (m_nMeshGateTriggerCount + 1) % 2;
        break;
    case 1101:
        if (m_nMeshGateTriggerCount == 0)
            PlayResidentSoundEvent(2, 39, 70, 1101, vPosition, pPhysical, 0.0f, 1.0f, 25, 1.0f);
        else
            PlayResidentSoundEvent(2, 39, 69, 1101, vPosition, pPhysical, 0.0f, 0.94f, 33, 1.0f);
        m_nMeshGateTriggerCount = (m_nMeshGateTriggerCount + 1) % 2;
        break;
    case 1131:
        PlayResidentSoundEvent(2, 39, 33, 1131, vPosition, pPhysical, 0.0f, 1.0f, 0, 1.0f);
        PlayResidentSoundEvent(2, 39, 50, 1131, vPosition, pPhysical, 0.0f, 0.79f, 22, 1.0f);
        break;
    case 1135:
        PlayResidentSoundEvent(5, 143, 34, 1135, vPosition, pPhysical, 5.0f, 1.0f, 0, 1.0f);
        PlayResidentSoundEvent(5, 143, 40, 1135, vPosition, pPhysical, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 1136:
        PlayResidentSoundEvent(5, 143, 82, 1136, vPosition, pPhysical, -3.0f, 1.0f, 0, 1.0f);
        break;
    case 1009:
    case 1148:
        PlayResidentSoundEvent(2, 39, CAEAudioUtility::GetRandomNumberInRange(20, 28), Event, vPosition, pPhysical,
                               0.0f, 1.0f, 0, 1.0f);
        break;
    case 1189:
        if (CLocalisation::Blood() && pPhysical && pPhysical->GetIsTypePed())
            ((CPed *)pPhysical)->m_PedAudioEntity.AddAudioEvent(AUDIO_EVENT_PED_CRUNCH, 0.0f, 1.0f, pPhysical, 0, 0, 0);
        break;
    case 1129:
        if (pPhysical)
            AESoundManager.CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(1128, this, pPhysical);
        else
            AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1128, this);
        PlayMissionBankSound(1129, vPosition, pPhysical, 3, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1130:
        PlayResidentSoundEvent(5, 143, 58, 1130, vPosition, pPhysical, 0.0f, 1.0f, 0, 1.0f);
        PlayResidentSoundEvent(5, 143, 40, 1130, vPosition, pPhysical, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 1161:
        PlayMissionBankSound(1161, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1162:
        if (pPhysical)
            AESoundManager.CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(1161, this, pPhysical);
        else
            AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1161, this);
        break;
    case 1087:
        PlayMissionBankSound(1087, vPosition, pPhysical, 3, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1089:
        PlayMissionBankSound(1089, vPosition, pPhysical, 0, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1088:
        if (pPhysical)
            AESoundManager.CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(1089, this, pPhysical);
        else
            AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1089, this);
        PlayMissionBankSound(1088, vPosition, pPhysical, 2, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1090:
        PlayMissionBankSound(1090, vPosition, pPhysical, 1, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1083:
        AudioEngine.ReportFrontendAudioEvent(1, 0.0f, 1.0f);
        break;
    case 1084:
        AudioEngine.ReportFrontendAudioEvent(2, 0.0f, 1.0f);
        break;
    case 1085:
        AudioEngine.ReportFrontendAudioEvent(4, 0.0f, 1.0f);
        break;
    case 1086:
        PlayMissionBankSound(1086, vPosition, pPhysical, 0, 3, false, 0.0f, 2.0f, 1.0f);
        m_nLastMiniGameLoopTriggerTimeMs = CTimer::GetTimeInMilliseconds();
        m_bMiniGameOneShotTriggered = false;
        break;
    case 1014:
        PlayMissionBankSound(1014, vPosition, pPhysical, 10, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1016:
        PlayMissionBankSound(1016, vPosition, pPhysical, 8, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1017:
        PlayMissionBankSound(1017, vPosition, pPhysical, CAEAudioUtility::GetRandomNumberInRange(3, 5), 3, false, 0.0f,
                             2.0f, 1.0f);
        break;
    case 1018:
        PlayMissionBankSound(1018, vPosition, pPhysical, 7, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1109:
        AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1108, this);
        PlayMissionBankSound(1109, vPosition, pPhysical, 2, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1010:
        PlayMissionBankSound(1010, vPosition, pPhysical, CAEAudioUtility::GetRandomNumberInRange(0, 2), 3, false, 0.0f,
                             2.0f, 1.0f);
        break;
    case 1011:
        PlayMissionBankSound(1011, vPosition, pPhysical, 3, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1012:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(1012, this))
            PlayMissionBankSound(1012, vPosition, pPhysical, 4, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1007:
        PlayMissionBankSound(1007, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1008:
        AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1007, this);
        break;
    case 1005:
        PlayMissionBankSound(1005, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1006:
        AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1005, this);
        break;
    case 1105:
        PlayMissionBankSound(1105, vPosition, pPhysical, 2, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1107:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_SCRIPT_BLACK_PROJECT, SND_BANK_SLOT_MISSION3))
            PlayMissionBankSound(1107, vPosition, pPhysical, 3, 2, false, 0.0f, 2.0f, 1.0f);
        else if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_SCRIPT_UNCLE_SAM, SND_BANK_SLOT_MISSION3))
            PlayMissionBankSound(1107, vPosition, pPhysical, 4, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1108:
        PlayMissionBankSound(1108, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        PlayMissionBankSound(1108, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1039:
        PlayResidentSoundEvent(5, 143, 65, 1039, vPosition, pPhysical, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 1164:
        vSoundPosition = CVector(-1.0f, 0.0f, 0.0f);
        PlayMissionBankSound(1164, vSoundPosition, NULL, 0, 3, false, 0.0f, 2.0f, 1.0f);
        vSoundPosition = CVector(1.0f, 0.0f, 0.0f);
        PlayMissionBankSound(1164, vSoundPosition, NULL, 1, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1165:
        if (pPhysical)
            m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_OPENING, pPhysical->GetPosition(), 0.0f, 0.79f);
        else
            m_DoorAudioEntity.AddAudioEvent(AUDIO_EVENT_GARAGE_DOOR_OPENING, vPosition, 0.0f, 0.79f);
        break;
    case 1163:
        PlayResidentSoundEvent(41, 0, 0, 1163, vPosition, pPhysical, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 1095:
        PlayResidentSoundEvent(2, 39, 65, 1095, vPosition, pPhysical, 0.0f, 1.0f, 16, 1.0f);
        break;
    case 1019:
        if (!AEAudioHardware.IsSoundBankLoaded(SND_BANK_GENRL_CRANE_P, SND_BANK_SLOT_PLAYER_ENGINE_P))
        {
            if (AESoundManager.AreSoundsPlayingInBankSlot(40))
                AESoundManager.CancelSoundsInBankSlot(40, false);
            AEAudioHardware.LoadSoundBank(SND_BANK_GENRL_CRANE_P, SND_BANK_SLOT_PLAYER_ENGINE_P);
        }
        m_pCrane = pPhysical;
        m_bInACrane = true;
        break;
    case 1022:
        if (m_bInACrane)
        {
            AESoundManager.CancelSoundsInBankSlot(40, true);
            PlayResidentSoundEvent(40, 44, 3, 1022, vPosition, pPhysical, 0.0f, 1.0f, 0, 2.5f);
            m_pCrane = NULL;
            m_bInACrane = false;
        }
        break;
    case 1020:
        if (m_bInACrane && !AESoundManager.AreSoundsOfThisEventPlayingForThisEntityAndPhysical(1020, this, pPhysical))
            PlayResidentSoundEvent(40, 44, 1, 1020, vPosition, pPhysical, 0.0f, 1.0f, 0, 2.5f);
        break;
    case 1021:
        if (m_bInACrane)
        {
            if (pPhysical)
                AESoundManager.CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(1020, this, pPhysical);
            else
                AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1020, this);
            PlayResidentSoundEvent(40, 44, 2, 1021, vPosition, pPhysical, 0.0f, 1.0f, 0, 2.5f);
        }
        break;
    case 104:
        if (m_bInACrane)
        {
            if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntityAndPhysical(104, this, pPhysical))
                PlayResidentSoundEvent(40, 44, 1, 104, vPosition, pPhysical, fVolumeOffsetdB, fFrequencyScaling, 0,
                                       2.5f);
            m_fCraneVolume = m_pAudioEventVolumes[Event] + fVolumeOffsetdB;
            m_fCraneFrequencyScaling = fFrequencyScaling;
            m_nLastMiniGameLoopTriggerTimeMs = CTimer::GetTimeInMilliseconds();
        }
        break;
    case 1027:
        PlayResidentSoundEvent(2, 39, 19, 1027, vPosition, pPhysical, 0.0f, 1.0f, 70, 1.0f);
        break;
    case 1113:
        PlayMissionBankSound(1113, vPosition, pPhysical, 0, 3, true, -18.0f, 2.0f, 1.0f);
        m_fMissionSoundEnvelopePhase = 1.0f;
        break;
    case 1115:
        PlayMissionBankSound(1115, vPosition, pPhysical, 2, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1116:
        PlayMissionBankSound(1116, vPosition, pPhysical, 3, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1117:
        PlayMissionBankSound(1117, vPosition, pPhysical, 7, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1118:
        PlayMissionBankSound(1118, vPosition, pPhysical, 1, 3, true, -18.0f, 2.0f, 1.0f);
        m_fMissionSoundEnvelopePhase = 1.0f;
        break;
    case 1028:
        if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_SCRIPT_KEYPAD, SND_BANK_SLOT_MISSION3))
            PlayMissionBankSound(1028, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        else if (AEAudioHardware.IsSoundBankLoaded(SND_BANK_SCRIPT_UNCLE_SAM, SND_BANK_SLOT_MISSION3))
            PlayMissionBankSound(1028, vPosition, pPhysical, 3, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1030:
        PlayMissionBankSound(1030, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1029:
        PlayMissionBankSound(1029, vPosition, pPhysical, 2, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1140:
        PlayResidentSoundEvent(2, 39, CAEAudioUtility::GetRandomNumberInRange(20, 28), 1140, vPosition, pPhysical, 0.0f,
                               1.0f, 0, 1.0f);
        break;
    case 1141:
        PlayResidentSoundEvent(2, 39, CAEAudioUtility::GetRandomNumberInRange(20, 28), 1141, vPosition, pPhysical, 0.0f,
                               1.0f, 0, 1.0f);
        PlayResidentSoundEvent(2, 39, 65, 1141, vPosition, pPhysical, 0.0f, 1.0f, 0, 1.0f);
        break;
    case 1102:
        PlayMissionBankSound(1102, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1103:
        PlayMissionBankSound(1103, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1002:
        PlayResidentSoundEvent(2, 39, 64, 1002, vPosition, pPhysical, 0.0f, 0.79f, 35, 1.0f);
        break;
    case 1125:
        PlayMissionBankSound(1125, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1104:
        PlayMissionBankSound(1104, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1155:
        PlayMissionBankSound(1155, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1156:
        PlayMissionBankSound(1156, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1126:
        PlayMissionBankSound(1126, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        PlayMissionBankSound(1126, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1127:
        AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1126, this);
        PlayMissionBankSound(1127, vPosition, pPhysical, 2, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1128:
        PlayMissionBankSound(1128, vPosition, pPhysical, 2, 2, false, 0.0f, 2.0f, 1.0f);
        PlayMissionBankSound(1128, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1032:
        PlayMissionBankSound(1032, vPosition, pPhysical, 1, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1033:
        PlayMissionBankSound(1033, vPosition, pPhysical, 0, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1034:
        if (pPhysical)
            AESoundManager.CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(1033, this, pPhysical);
        else
            AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1033, this);
        break;
    case 1031:
        PlayMissionBankSound(1031, vPosition, pPhysical, CAEAudioUtility::GetRandomNumberInRange(2, 6), 3, false, 0.0f,
                             2.0f, 1.0f);
        break;
    case 1147:
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(1147, this))
        {
            PlayResidentSoundEvent(17, 74, 7, 1147, vPosition, pPhysical, 0.0f, 1.0f, 0, 1.0f);
            m_nLastMiniGameLoopTriggerTimeMs = CTimer::GetTimeInMilliseconds();
        }
        break;
    case 1110:
        PlayMissionBankSound(1110, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1111:
        PlayMissionBankSound(1111, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1080:
        PlayMissionBankSound(1080, vPosition, pPhysical, 1, 2, true, 0.0f, 3.0f, 1.0f);
        break;
    case 1079:
        PlayMissionBankSound(1079, vPosition, pPhysical, 2, 2, true, 0.0f, 3.0f, 1.0f);
        break;
    case 1081:
        PlayMissionBankSound(1081, vPosition, pPhysical, 3, 2, true, 0.0f, 3.0f, 1.0f);
        PlayMissionBankSound(1081, vPosition, pPhysical, 0, 2, false, 0.0f, 3.0f, 1.0f);
        break;
    case 1082:
        AESoundManager.CancelSoundsOfThisEventPlayingForThisEntity(1081, this);
        PlayMissionBankSound(1082, vPosition, pPhysical, 4, 2, true, 0.0f, 3.0f, 1.0f);
        break;
    case 1026:
        PlayMissionBankSound(1026, vPosition, pPhysical, 0, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1025:
        PlayMissionBankSound(1025, vPosition, pPhysical, 1, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1151:
        PlayMissionBankSound(1151, vPosition, pPhysical, 1, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1152:
        PlayMissionBankSound(1152, vPosition, pPhysical, 0, 2, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1144:
        if (pPhysical)
            AudioEngine.ReportWaterSplash(pPhysical, -6.0f, false);
        else
            AudioEngine.ReportWaterSplash(vPosition, -6.0f);
        break;
    case 1168:
        PlayMissionBankSound(1168, vPosition, pPhysical, 0, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1169:
        PlayMissionBankSound(1169, vPosition, pPhysical, 1, 3, false, 0.0f, 2.0f, 1.0f);
        break;
    case 1097:
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(145);
        break;
    case 1098:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 1183:
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(149);
        break;
    case 1184:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 1185:
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(142);
        break;
    case 1186:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 1187:
        AEAmbienceTrackManager.PlaySpecialMissionAmbienceTrack(161);
        break;
    case 1188:
        AEAmbienceTrackManager.StopSpecialMissionAmbienceTrack();
        break;
    case 1138:
        AudioEngine.ReportFrontendAudioEvent(43, 0.0f, 1.0f);
        break;
    case 1137:
        AudioEngine.ReportFrontendAudioEvent(43, 0.0f, 1.12f);
        break;
    case 1139:
        AudioEngine.ReportFrontendAudioEvent(43, 0.0f, 1.26f);
        break;
    case 1052:
    case 1054:
        AudioEngine.ReportFrontendAudioEvent(40, 0.0f, 1.0f);
        break;
    case 1053:
    case 1055:
        AudioEngine.ReportFrontendAudioEvent(14, 0.0f, 1.0f);
        break;
    case 1133:
        AudioEngine.ReportFrontendAudioEvent(46, 0.0f, 1.0f);
        break;
    case 1134:
        AudioEngine.ReportFrontendAudioEvent(16, 0.0f, 1.0f);
        break;
    case 1056:
        AudioEngine.ReportFrontendAudioEvent(44, 0.0f, 1.0f);
        break;
    case 1057:
        AudioEngine.ReportFrontendAudioEvent(45, 0.0f, 1.0f);
        break;
    case 1058:
    case 1149:
        AudioEngine.ReportFrontendAudioEvent(43, 0.0f, 1.0f);
        break;
    case 1114:
    case 1119:
        m_fMissionSoundEnvelopePhase = 2.0f;
        break;
    case 1150:
        AudioEngine.ReportFrontendAudioEvent(7, 0.0f, 1.0f);
        break;
    case 1190:
        PlayResidentSoundEvent(5, 143, CAEAudioUtility::GetRandomNumberInRange(78, 80), 1190, vPosition, pPhysical,
                               0.0f, 1.0f, 0, 1.0f);
        break;
    }
}

void CAEScriptAudioEntity::ReportMissionAudioEvent(UInt16 Event, CPhysical *pPhysical, float fVolumeOffsetdB,
                                                   float fFrequencyScaling)
{
    CVector vPosition(-1000.0f, -1000.0f, -1000.0f);

    ProcessMissionAudioEvent(Event, vPosition, pPhysical, fVolumeOffsetdB, fFrequencyScaling);
}
