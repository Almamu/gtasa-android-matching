# arm64 tells a store-order FAKEMATCH from the real order

Family: 4.3

**Symptom:** a run of stores to one object only matches armv7 in an order the line table contradicts. Every order
the line table allows differs from the original by one store's position or by a merged store's halves. On armv7
those stores' order is the DAG scheduler's (`store-order-from-unchained-stores`).

**Try:** compile the line table's order for arm64 (`tools/cc.sh --arch arm64`, funcdiff against
`lib/arm64-v8a`). arm64's store merging (`str x` pairs, `strh` of two flags) and scheduling differ from armv7's, so
the orders that match arm64 narrow the source down, and a FAKEMATCH order that misses arm64 is wrong.
`CAEScriptAudioEntity`'s constructor (#442): only the 24 orders with `m_nLastMiniGameLoopTriggerTimeMs` first on its
line and `m_pCrane` before `m_fMissionSoundEnvelopePhase` match arm64's `_GLOBAL__sub_I_AudioEngine.cpp`. The
FAKEMATCH order doesn't (4 bytes longer). All 24 give the same armv7 code, one store off. The pedless
`CAEPedSpeechAudioEntity::Initialise` (#530): the line table's order matches arm64 exactly. On armv7 its IR only
matches with the 5-byte bool `memset` replaced by a word store and then a byte store. Then the armv7 difference is
in the IR or the DAG, so go to §5 with the natural source.
