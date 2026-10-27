// Work in progress: a partial draft, 13 of its 14 drafted functions match. Left:
// - Not drafted: UpdateParameters (716 bytes; for a sound that isn't a mission slot's it switches on the audio event,
//   inside the slot loop, for the crane and mini game sounds), PlayMissionBankSound (540), PlayLoadedMissionAudio
//   (440) and ProcessMissionAudioEvent (8652, one switch over the mission audio events).
// - GetMissionAudioPosition: 120 bytes against 124. The original keeps &m_MissionSlotSettings[Slot] in a register
//   from the start and computes the &vAudioPosition return before its zero test; tried one combined condition, a
//   "!= 0" form returning the position first and an else-if chain.
// The original emits its functions in this order: Reset, ClearMissionAudio, Service, PlayResidentSoundEvent,
// AddAudioEvent, UpdateParameters, PlayMissionBankSound, PreloadMissionAudio, IsMissionAudioSampleFinished,
// GetMissionAudioLoadingStatus, PlayLoadedMissionAudio, GetMissionAudioEvent, GetMissionAudioPosition,
// SetMissionAudioPosition, AttachMissionAudioToPhysical, ReportMissionAudioEvent (position),
// ProcessMissionAudioEvent, ReportMissionAudioEvent (physical): clang emits a function where it's first used when its
// definition comes later, so the definitions here follow the DWARF's lines (Service has line 0 there; it is last).
#include "AEScriptAudioEntity.h"
#include "AEAudioHardware.h"
#include "AEAudioUtility.h"
#include "AESoundManager.h"
#include "../Core/Physical.h"

void CAEScriptAudioEntity::Reset()
{
    for (UInt8 i = 0; i < 4; i++)
        ClearMissionAudio(i);

    m_fMissionSoundEnvelopePhase = 2.0f;
    m_pCrane = NULL;
    m_bMiniGameOneShotTriggered = false;
    m_bInACrane = false;
}

void CAEScriptAudioEntity::AddAudioEvent(tAudioEvent AudioEvent)
{
}

void CAEScriptAudioEntity::PreloadMissionAudio(UInt8 Slot, tAudioEvent ScriptSlotAudioEvent)
{
    if (Slot >= 4)
        return;

    if (Slot >= 2)
    {
        if (AESoundManager.AreSoundsPlayingInBankSlot(Slot + 26))
            return;
    }
    else if (m_MissionSlotSettings[Slot].pSound)
        return;

    if (CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
            &ScriptSlotAudioEvent, &m_MissionSlotSettings[Slot].BankID, &m_MissionSlotSettings[Slot].SoundID, Slot))
    {
        if (m_MissionSlotSettings[Slot].SoundID >= 0)
            AEAudioHardware.LoadSound(m_MissionSlotSettings[Slot].BankID, m_MissionSlotSettings[Slot].SoundID,
                                      Slot + 26);
        else
            AEAudioHardware.LoadSoundBank(m_MissionSlotSettings[Slot].BankID, Slot + 26);

        m_MissionSlotSettings[Slot].AudioEvent = ScriptSlotAudioEvent;
        m_MissionSlotSettings[Slot].pAttachedPhysical = NULL;
        m_MissionSlotSettings[Slot].vAudioPosition = CVector(-1000.0f, -1000.0f, -1000.0f);
    }
}

UInt8 CAEScriptAudioEntity::GetMissionAudioLoadingStatus(UInt8 Slot)
{
    if (Slot < 4 && m_MissionSlotSettings[Slot].BankID >= 0)
    {
        if (m_MissionSlotSettings[Slot].SoundID >= 0)
            return AEAudioHardware.GetSoundLoadingStatus(m_MissionSlotSettings[Slot].BankID,
                                                         m_MissionSlotSettings[Slot].SoundID, Slot + 26);
        return AEAudioHardware.GetSoundBankLoadingStatus(m_MissionSlotSettings[Slot].BankID, Slot + 26);
    }

    return 1;
}

Bool8 CAEScriptAudioEntity::IsMissionAudioSampleFinished(UInt8 Slot)
{
    if (Slot >= 4)
        return true;

    if (Slot >= 2)
        return !AESoundManager.AreSoundsPlayingInBankSlot(Slot + 26);

    return m_MissionSlotSettings[Slot].pSound == NULL;
}

tAudioEvent CAEScriptAudioEntity::GetMissionAudioEvent(UInt8 Slot)
{
    return m_MissionSlotSettings[Slot].AudioEvent;
}

CVector *CAEScriptAudioEntity::GetMissionAudioPosition(UInt8 Slot)
{
    if (m_MissionSlotSettings[Slot].pAttachedPhysical)
        return &m_MissionSlotSettings[Slot].pAttachedPhysical->GetPosition();

    if (m_MissionSlotSettings[Slot].vAudioPosition.x == -1000.0f &&
        m_MissionSlotSettings[Slot].vAudioPosition.y == -1000.0f &&
        m_MissionSlotSettings[Slot].vAudioPosition.z == -1000.0f)
        return NULL;

    if (m_MissionSlotSettings[Slot].vAudioPosition.x == 0.0f && m_MissionSlotSettings[Slot].vAudioPosition.y == 0.0f &&
        m_MissionSlotSettings[Slot].vAudioPosition.z == 0.0f)
        return NULL;

    return &m_MissionSlotSettings[Slot].vAudioPosition;
}

void CAEScriptAudioEntity::ClearMissionAudio(UInt8 Slot)
{
    if (Slot < 4)
    {
        AESoundManager.CancelSoundsInBankSlot(Slot + 26, true);
        m_MissionSlotSettings[Slot].pAttachedPhysical = NULL;
        m_MissionSlotSettings[Slot].pSound = NULL;
        m_MissionSlotSettings[Slot].vAudioPosition = CVector(-1000.0f, -1000.0f, -1000.0f);
    }
}

void CAEScriptAudioEntity::SetMissionAudioPosition(UInt8 Slot, CVector &vPosition)
{
    m_MissionSlotSettings[Slot].vAudioPosition = vPosition;
    m_MissionSlotSettings[Slot].pAttachedPhysical = NULL;
}

void CAEScriptAudioEntity::AttachMissionAudioToPhysical(UInt8 Slot, CPhysical *pPhysical)
{
    m_MissionSlotSettings[Slot].vAudioPosition = CVector(-1000.0f, -1000.0f, -1000.0f);
    m_MissionSlotSettings[Slot].pAttachedPhysical = pPhysical;
}

void CAEScriptAudioEntity::ReportMissionAudioEvent(UInt16 Event, CVector &vPosition)
{
    ProcessMissionAudioEvent(Event, vPosition, NULL, 0.0f, 1.0f);
}

void CAEScriptAudioEntity::ReportMissionAudioEvent(UInt16 Event, CPhysical *pPhysical, float fVolumeOffsetdB,
                                                   float fFrequencyScaling)
{
    CVector vPosition(-1000.0f, -1000.0f, -1000.0f);

    ProcessMissionAudioEvent(Event, vPosition, pPhysical, fVolumeOffsetdB, fFrequencyScaling);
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

void CAEScriptAudioEntity::Service()
{
    CVector vPosition(-1000.0f, -1000.0f, -1000.0f);

    if (m_pCrane && !AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(1019, this))
        PlayResidentSoundEvent(40, 44, 0, 1019, vPosition, m_pCrane, 0.0f, 1.0f, 0, 2.5f);
}
