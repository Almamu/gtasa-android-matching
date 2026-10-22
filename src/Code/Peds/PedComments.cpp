#include "Ped.h"
#include "../Audio/AEPedSpeechAudioEntity.h"

// unconfirmed: the audio event names aren't in the DWARF; the values are the original's
enum
{
    AE_PED_SPEECH = 52,
    AE_SCRIPT_SPEECH = 53,
};

Bool8 CPed::GetPedTalking()
{
    return m_PedSpeechAudioEntity.GetPedTalking();
}

void CPed::DisablePedSpeech(Int16 Curtail)
{
    m_PedSpeechAudioEntity.DisablePedSpeech(Curtail);
}

void CPed::EnablePedSpeech()
{
    m_PedSpeechAudioEntity.EnablePedSpeech();
}

void CPed::DisablePedSpeechForScriptSpeech(Int16 Curtail)
{
    m_PedSpeechAudioEntity.DisablePedSpeechForScriptSpeech(Curtail);
}

void CPed::EnablePedSpeechForScriptSpeech()
{
    m_PedSpeechAudioEntity.EnablePedSpeechForScriptSpeech();
}

Bool8 CPed::CanPedHoldConversation()
{
    return m_PedSpeechAudioEntity.CanPedHoldConversation();
}

void CPed::SayScript(tAudioEvent ScriptID, Bool8 OverideSilence, Bool8 bForceAudible, Bool8 bFrontEnd)
{
    m_PedSpeechAudioEntity.AddScriptSayEvent(AE_SCRIPT_SPEECH, ScriptID, OverideSilence, bForceAudible, bFrontEnd);
}

Int16 CPed::Say(UInt16 Phrase, UInt32 StartTimeDelay, float Probability, Bool8 bOverideSilence, Bool8 bForceAudible,
                Bool8 bFrontEnd)
{
    if (Phrase == 0)
        return -1;

    return m_PedSpeechAudioEntity.AddSayEvent(AE_PED_SPEECH, Phrase, StartTimeDelay, Probability, bOverideSilence,
                                              bForceAudible, bFrontEnd);
}
