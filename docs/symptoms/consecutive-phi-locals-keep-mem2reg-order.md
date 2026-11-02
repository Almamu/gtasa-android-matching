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
the order but changes the early passes), or a pass that rebuilds the block's phis. But first check that the swap
really is the original's: compare the registers the phis get, not just the ratio. In `CEntity::ProcessLightsForEntity`
(Coronas.cpp, #69), swapping ApplyOffVersion's (2327) and UpdateCoors's (2328) phis gave the original's loop layout
(0.944 by mnemonic) but scrambled the bools' registers, which the draft's order already had right. The function
matched with the draft's phi order (`and-operand-order-keeps-an-address-in-a-low-register.md`).
