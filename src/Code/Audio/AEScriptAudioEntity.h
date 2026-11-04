// Partial: from the DWARF; declarations are added as decompiled units need them.
#pragma once

#include "AEAudioEntity.h"
#include "AEBasicDefinitions.h"
#include "AEDoorAudioEntity.h"
#include "AEExplosionAudioEntity.h"
#include "../Core/dma.h"
#include "../Maths/Vector.h"

class CAESound;
class CPhysical;
class CVector;

typedef struct
{
    CVector vAudioPosition;
    CPhysical *pAttachedPhysical;
    CAESound *pSound;
    tAudioEvent AudioEvent;
    int BankID;
    int SoundID;
} tMissionSlotSettings;

class CAEScriptAudioEntity : public CAEAudioEntity
{
    Bool8 m_bMiniGameOneShotTriggered;
    Bool8 m_bInACrane;
    Int8 m_nMeshGateTriggerCount;
    UInt32 m_nLastMiniGameLoopTriggerTimeMs;
    float m_fCraneVolume;
    float m_fCraneFrequencyScaling;
    float m_fMissionSoundEnvelopePhase;
    tMissionSlotSettings m_MissionSlotSettings[4];
    CPhysical *m_pCrane;
    CAEDoorAudioEntity m_DoorAudioEntity;
    CAEExplosionAudioEntity m_ExplosionAudioEntity;
public:
    // FAKEMATCH (#442): the statement order is the one that gives the original's store order in _GLOBAL__sub_I; the
    // DWARF puts these on AEScriptAudioEntity.h lines 65 (mesh gate, mini game time, crane volume), 66 (the two flags)
    // and 67 (crane frequency, envelope phase, crane)
    // Ruled out (2026-10-31): all 180 orders that keep that line grouping (each line's statements in every order, the
    // flags chained either way or as two statements); every one differs only by the m_pCrane store, which comes out
    // after the second strd instead of between the mesh gate and the flags. These stores all go to one object (the
    // AudioEngine global), so the DAG unchains them (docs/symptoms/store-order-from-unchained-stores.md) and their
    // order is the scheduler's: look for a difference in the stores before them (the other members' constructors)
    // Found (2026-11-04): arm64 tells the orders apart. With the line grouping kept, the 24 orders with the time first on
    // line 65 and the crane before the envelope phase on line 67 match arm64's _GLOBAL__sub_I_AudioEngine.cpp, and this
    // order doesn't (4 bytes longer). All 24 give the same armv7 code, the crane store out of place. In the IR of
    // `time, mesh gate, volume / flags / frequency, crane, envelope`, all 40320 orders of the eight stores miss armv7
    // (the use-list directives left as emitted)
    // (docs/symptoms/arm64-confirms-natural-store-order.md)
    CAEScriptAudioEntity()
    {
        m_nMeshGateTriggerCount = 0;
        m_nLastMiniGameLoopTriggerTimeMs = 0;
        m_fCraneVolume = 0.0f;
        m_fCraneFrequencyScaling = 1.0f;
        m_pCrane = NULL;
        m_bMiniGameOneShotTriggered = m_bInACrane = false;
        m_fMissionSoundEnvelopePhase = 0.0f;
    }
    ~CAEScriptAudioEntity() {}
    void Initialise();
    void Reset();
    void Service();
    void AddAudioEvent(tAudioEvent AudioEvent);
    virtual void UpdateParameters(CAESound *pSound, Int16 PlayTime);
    void PreloadMissionAudio(UInt8 Slot, tAudioEvent ScriptSlotAudioEvent);
    UInt8 GetMissionAudioLoadingStatus(UInt8 Slot);
    void PlayLoadedMissionAudio(UInt8 Slot);
    Bool8 IsMissionAudioSampleFinished(UInt8 Slot);
    tAudioEvent GetMissionAudioEvent(UInt8 Slot);
    CVector *GetMissionAudioPosition(UInt8 Slot);
    void ClearMissionAudio(UInt8 Slot);
    void SetMissionAudioPosition(UInt8 Slot, CVector &vPosition);
    void AttachMissionAudioToPhysical(UInt8 Slot, CPhysical *pPhysical);
    void ReportMissionAudioEvent(UInt16 Event, CVector &vPosition);
    void ReportMissionAudioEvent(UInt16 Event, CPhysical *pPhysical, float fVolumeOffsetdB, float fFrequencyScaling);
    tMissionSlotSettings *GetMissionSettings(int i) { return &m_MissionSlotSettings[i]; }
private:
    void ProcessMissionAudioEvent(UInt16 Event, CVector &vPosition, CPhysical *pPhysical, float fVolumeOffsetdB,
                                  float fFrequencyScaling);
    void PlayResidentSoundEvent(Int16 BankSlotID, Int16 BankID, Int16 SoundID, UInt16 Event, CVector &vPosition,
                                CPhysical *pPhysical, float fVolumeOffsetdB, float fFrequencyScaling,
                                Int16 StartPercentage, float fRolloff);
    void PlayMissionBankSound(UInt16 Event, CVector &vPosition, CPhysical *pPhysical, Int16 SoundID, UInt8 Slot,
                              Bool8 bInhibitOverlap, float fVolumeOffsetdB, float fRolloff, float fFrequencyScaling);
};
