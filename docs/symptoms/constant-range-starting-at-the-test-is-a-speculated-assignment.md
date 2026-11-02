# A constant range starting at a test is a speculated assignment

Family: 4.11

**Symptom:** a flag local's location list has a constant range (`=1`) that starts in the middle of a block, at the
compare of a test the source makes before the assignment (`cmn r0, r1` of `otherIsLast` in bameshop's
`TriStripFollow`, +0x206), where ours starts it at the first instruction of the block that assigns it (+0x210). The
flag may not be read at all afterwards, so the code is the same either way.

**Try:** assign the flag in a then-block of its own and test the flag afterwards: `if (!otherIsLast) { turnResult =
TRUE; } if (turnResult) { ... }`. The then-block holds only the `dbg.value`, and SimplifyCFG's
`SpeculativelyExecuteBB` splices it (debug intrinsics included, in LLVM 5) into the predecessor just before the
branch, so the range starts at the compare; the second test folds into the first. In `TriStripFollow` that gave the
original's turnResult ranges exactly (`tools/dwcmp.py --loclists` and the raw ranges from `llvm-dwarfdump`).
