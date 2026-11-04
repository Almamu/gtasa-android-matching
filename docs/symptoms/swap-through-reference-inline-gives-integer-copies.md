# Floats loaded and swapped as integers come from a swap through references

Family: 4.9

**Symptom:** the original loads float parameters as integers (`ldm`, `ldrd`; arm64 `ldp w`), orders each pair with
integer conditional moves (`movgt`, `csel w`) and only moves them to VFP registers for the compares (`vmov s, r`).
The line table has each one declared `float fX1 = *(float *)&ScriptParams[0];` and each swap as `if (a > b)` with a
one-line body; the DWARF lists no inlined call for the body. A float declaration with an open-coded swap (or a swap
macro) loads floats and swaps them with float selects.

**Try:** the swap as a call to an inline function that takes the floats by reference (`std::swap(fX1, fX2);`). The
references keep the floats' allocas until the inliner, so the pre-inline InstCombine first rewrites each parameter
load, used only by a store then, as an integer load and store; after inlining, SROA gives the swaps integer
selects. The call leaves no inlined-call entry (its code becomes the `if`'s selects), so the function's name can't
be recovered. `CRunningScript::ProcessCommands2400To2499` case 2499 (#1014): it matches armv7 and arm64 and fixes
the DWARF's local order and `fX1`'s location list, where the `*(Int32 *)&fX1 = ...` FAKEMATCH matched armv7 only.
