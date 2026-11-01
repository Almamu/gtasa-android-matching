# A bool local's i8 phis sliced to i1: `lsls`/`moveq` and `cmp #1` where the original has `orn`/`and #1` and `cbz`

Family: 4.8

**Symptom:** a bool local set by several `if (...) b = true;` (one of them on a bitfield, `if (!flag) b = true;`) and
tested once at the end: the original folds the flag into the running value as byte arithmetic sunk into the last
block (`ldrb.w r3, [r5, #0x485]; orn r2, r2, r3; and r2, r2, #1`) and tests it with `cbz r2`; ours computes the
flag's negation early (`lsls r3, r3, #0x1f; mov.w r3, #0; it eq; moveq r3, #1`), ORs it later and tests it with
`cmp r2, #1; bne` (4 bytes longer). `CStuntJumpManager::Update`'s `bRestore` (stuntjump.cpp lines 294-323, #108).

**Why:** clang loads a bool through `trunc i8 -> i1`, so every user of the promoted `i8` phis is a trunc and the first
InstCombine's `SliceUpIllegalIntegerPHI` turns the whole web into `i1` phis (`-debug-only=instcombine`: `SLICING UP
PHI: %bRestore.0`); SimplifyCFG's selects then become `or i1` of an `icmp`, which instruction selection lowers to a
flag-setting `lsls` that MachineSink can't move. Kept `i8` (IR surgery: `phi i8`, `(zext(ps) | ~trunc(flags >> 8)) &
1`, `icmp ne i8 %phi, 0`), the selects fold through `transformZExtICmp` into byte arithmetic and everything matches.

**Try:** nothing found with a bool yet: `uint8 bRestore` matches (a FAKEMATCH, the DWARF says bool: #1162), `int32`
doesn't; value assignments (`b = b || !flag`, `b |= !flag`, a ternary), else-if chains and `b == true` don't. The
web is sliced from the first phi the walk reaches, so a shape whose first assignments aren't phis at the first
InstCombine (or whose phis have a non-trunc user) is the lead; see also
[bool-phi-web-sliced-from-a-later-merge.md](bool-phi-web-sliced-from-a-later-merge.md).
