# A small conditional store if-converted in ours only

Family: 4.2

**Symptom:** At the end of a function, ours predicates a two-instruction store (`itt gt; movgt r0, #0; strgt`) and
falls into the shared `movs r0, #1; pop`; the original branches to a block that stores and has its own copy of the
return (4 bytes longer). Every rewrite of the condition gives the same IR.

**Try:** The difference is the IR's block order: late tail duplication only copies the return into a block that
doesn't fall through into it, and once the store's block ends in a return the if-converter finds it unprofitable.
Check it with an IR experiment: `tools/cc.sh ... -S -emit-llvm`, move the block, rename the numbered values
(`%N` → `%vN`, labels too) and compile with `tools/cc.sh --c f.ll f.o -Xclang -disable-llvm-optzns`. Without that
flag the optimised IR is optimised again and other code changes, which hides the result.
`CAnimBlendAssociation::UpdateBlend` matched in the experiment with the clamp's `m_fBlendDelta = 0.0f` block moved
before its test's block; no source shape found does that yet (FAKEMATCH, `config/nonmatching.csv`).
