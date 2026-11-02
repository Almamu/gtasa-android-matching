# One copy of a macro is vectorised (NEON), the original's is scalar

Family: 4.9

**Symptom:** a code block written twice the same way, here the `RtQuatSlerp` macro's blend at the end of two branches,
matches in one copy. The other copy is NEON vector code in ours (`vld1.32 {d16,d17}`, `vmul.f32 q8, q8, d0[1]`,
`vld1.64 {d0,d1}` for the plain copies) where the original has scalar `vldr`/`vmul.f32 s..` code and four separate
loads. The original's half-vectorised sine pair has its lanes the other way round in that copy (`d0` = {sclFrom, sclTo}
against {sclTo, sclFrom}). The DWARF gives it away: in the original, the scalar copy's result quaternion has a
location (register pieces) and the quaternions it reads have stack locations, while the vectorised copy's have none.
In ours, none of the copies have one.

**Try:** the SLP vectoriser tries each block's phis as one list (`vectorizeChainsInBlock`). It vectorises the merge
block's four `rwQuatSlerp` slice phis only when they come in offset order (x, y, z, real). That order is mem2reg's
(`tools/m2rorder.py`; §4.9's mem2reg rows). SROA's first run passes the allocas from the last declared to the first,
and each quick-path alloca is replaced by the list's last entry. So a group of phi-path allocas declared late (behind
19 quick-path macro locals) keeps its own order only when enough phi-path allocas are declared before it to fill
those slots. Count them with the real list: `-mllvm -debug-only=sroa` prints each `Rewriting alloca partition` in the
order SROA hands them on, slices of split aggregates included (m2rorder's model leaves those out). Then simulate the
walk. `CTaskUtilityLineUpPedWithCar::ProcessPed` (#171): the DWARF's four unused `const 0` flags
(`bBlendUpToGround`...`bBlendToPosition`), declared `= false` and stored again in any block but the entry, are the four
extra phi-path allocas. The getout copy went scalar and the function went from 4164 to 4252 bytes, the original's
size. The second store's real place is unknown (FAKEMATCH #1277). `-fno-slp-vectorize` is a quick way to check that a
copy differs only by vectorisation: the DWARF locations then match the original's.
