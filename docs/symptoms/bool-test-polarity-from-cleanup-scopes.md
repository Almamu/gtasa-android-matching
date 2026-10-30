# Bool test polarity set by the enclosing scopes' cleanups

Family: 4.2

**Symptom:** An inlined bool helper's last call is tested with `cmp r0, #1; bne` in ours where the original has
`cmp r0, #0; beq` (or `cbz`), only in some of the loops that call it; `== false`, `!= true`, `continue`, an empty
`if` branch and the like change nothing. The polarity is fixed at ISel by the IR's block order (whether the
return-false block or the loop latch follows the test), which jump threading sets while threading the cleanup-dest
switches clang emits for a `return` out of nested scopes with locals.

**Try:** Declare the locals in the scope the DWARF puts them in: a local hoisted one scope out (shared by both
halves of an `if`) adds a cleanup level to every `return` below it. `CWorld::GetIsLineOfSightClear` matched once
`float DiCo` was declared in each diagonal half (the DWARF has a `DiCo` in each half's block) instead of once before
the `if`.
