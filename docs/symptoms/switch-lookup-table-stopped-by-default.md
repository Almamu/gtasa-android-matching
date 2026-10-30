# A small switch of constant stores becomes a lookup table

Family: 4.1

**Symptom:** ours loads the stored value from a constant table indexed by the switch value (a `.rodata` array and
one store); the original compares each case (`cmp r0, #2; beq`, `cmp r0, #1; beq`, `cbnz`) and stores each
constant from its own block, with the shared case-0 blocks tail-merged. Fewer bytes in ours.

**Try:** an explicit `default: break;` after the last case of each such switch (`CRenderer::PreRender`, two
`FadeDistMult` switches; with it on only one of them the function was 4 bytes over).
