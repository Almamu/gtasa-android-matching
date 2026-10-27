**Symptom:** the same instructions, but a check's failure block is laid out elsewhere: the original keeps
`ldrb; cmp; bne.w ret` inline where ours branches out to a block at the end (or the shared return block sits early in
one and late in the other), and the function comes out a few bytes off from short versus `.w` branches.

**Try:** swap the operands of the `&&` even when the generated test order stays the same:
`if (m_bSpeechDisabled && !OverideSilence) return;` matched where `!OverideSilence && m_bSpeechDisabled` did not, in
`CAEPedSpeechAudioEntity::AddScriptSayEvent` and `CAEPedlessSpeechAudioEntity::AddSayEvent`. The order changes the
branch weights clang gives the edges, and with them the block placement. The same goes for a select's polarity:
`PainVoice = !m_bFemale ? 2 : 1;` and `if (i != 0) {...} else {...}` gave the original's `movs; it ne; movne` where
the other polarity gave `moveq` (`GetSoundAndBankIDs`, `SetUpConversation`).
