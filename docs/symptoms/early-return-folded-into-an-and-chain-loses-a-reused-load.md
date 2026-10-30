# An early return folded into an `&&` chain loses a reused load

Family: 4.2

**Symptom:** a flags word loaded earlier stays in a callee-saved register in the original and is reloaded only on
the path through a call (`ldr r5, [sl]` right after the call, then `ands r0, r5, r8` after a float test); ours
reloads it after the float test on every path, and later registers and the size drift (4 bytes in
`CObject::ProcessControl`).

**Try:** read the condition's columns: the original's `ands` row had the column of a `||` 13 characters into an
`if` on its own line, three lines before the float test's `if`. It was `if (GetIsStatic() || GetIsStuck()) return;`
followed by `if (CMaths::Abs(f) < 0.01f && (...))`, not one `&&` chain: with the flags test in its own block right
after the merge, GVN's load PRE inserts the reload in the call's block; inside a chain behind the float test it
can't (PRE won't hoist a load above a block with two successors).
