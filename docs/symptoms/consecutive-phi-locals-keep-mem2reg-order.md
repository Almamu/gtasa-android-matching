# Two locals declared one after the other can't swap phis through mem2reg's first batch

Family: 4.9

**Symptom:** IR surgery shows the original has two locals' phis in a block in declaration order (the earlier-declared
local's phi first), ours has the later one's first, and `tools/m2rorder.py --search` finds no change of the alloca
population that gives it. Both locals need phis (not mem2reg's quick path) and are declared on consecutive lines.

**Try:** stop changing locals, temporaries and initialisers: in the first SROA batch it can't happen. mem2reg
replaces each quick-path (or dead) alloca by the list's last entry, and the list ends with the first-declared
locals, so phi-path locals pulled in from the end are processed in declaration order and each later one's phis go
in front. Only the walk reaching both in place reverses them, which needs almost every quick-path local declared
after them gone. Look for a later origin of the phis instead: a later SROA batch (escaping until the inliner gives
the order but changes the early passes), or a pass that rebuilds the block's phis. `CEntity::ProcessLightsForEntity`
(Coronas.cpp, #69): ApplyOffVersion (2327) and UpdateCoors (2328) in the `if (ApplyLight)` merge block; swapping
them gives 0.944 by mnemonic, and no source has been found.
