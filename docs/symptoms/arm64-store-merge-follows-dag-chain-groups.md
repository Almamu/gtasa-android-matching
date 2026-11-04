# Which constant stores merge on arm64 follows a memset's chain group

Family: 4.3

**Symptom:** arm64 merges a different pair of adjacent constant stores than the original (ours `str x8, [x0, #0x98]`
for two `-100.0f` floats, the original `stur x8, [x0, #0x94]` for an `int` 0 and the first float), with the same
stores otherwise.

**Try:** look for a memset that MemCpyOpt made from zero stores between them (two `NULL` pointers next to each other):
it becomes a TokenFactor in the DAG, and stores on either side of it can't merge. Interleave the statements so the
zero stores aren't consecutive (`m_pJetPackThrustSound = NULL; m_fCurrentJetPackThrustVolume = -100.0f;
m_pJetPackGasSound = NULL; ...`): no memset, all the stores in one chain group, and DAGCombiner merges the `int` store
it visits first with the float after it (an integer store takes float candidates, a float store doesn't take integer
ones). `CAEPedAudioEntity::Initialise` (both builds; the lines the original shows agree).
