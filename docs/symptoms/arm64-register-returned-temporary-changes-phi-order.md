# A vector operator's temporary turns the phis round on arm64 only

Family: 4.9

**Symptom:** armv7 matches, and on arm64 a loop's two copies come in the other order and two float registers swap. The
copies' block has its phis the other way round in the optimised IR, from the first SROA on. `tools/dwcmp.py` reports
`calls-extra:operator-`, and the original's loads and `fsub` have the `.cpp`'s lines, not `Vector.h`'s.

**Try:** Spell the operator out by component. On arm64 a `CVector` comes back in registers, so the temporary is an
alloca SROA splits in its first run. Its parts take mem2reg's quick path, and each one moves the end of the list to
the front (`docs/symptoms/mem2reg-phi-order.md`), which puts the first declared local first whatever else is declared.
On armv7 the temporary is an sret argument that escapes, so it isn't in that list and the bytes can't tell.
`CPhoneInfo::FindNearestFreePhone` (#1818): `vecOffset.x = ...x - vecPos->x;` and the same for `y`, on the original's
lines 189 and 190. `tools/m2rorder.py` only models armv7; read the arm64 list from `tools/cc.sh --arch arm64 ...
-mllvm -print-after-all`.
