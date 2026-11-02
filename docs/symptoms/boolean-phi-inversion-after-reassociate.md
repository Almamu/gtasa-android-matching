# A loop's boolean tests decide an earlier OR's operand order

Family: 4.2

**Symptom:** a function matches except for the two inputs of one commutative instruction before a loop.
`CControllerConfigManager::AffectPadFromKeyBoard` (396 bytes) had `orrs.w r9, r1, r0` where the original has
`orrs.w r9, r0, r1`. Both load the menu stack count first and pending screen second. Reordering the shared
`MobileMenu::IsActive` implementation fixes this copy but breaks other inlined copies.

**Try:** inspect the later uses of the local boolean that receives the expression. In this function, the original
line table puts the key-down branches at the start of the outer conditions (2079:7 and 2091:7), fitting nested
conditions rather than flattened `&&` tests. The function also has an existing `RsKeyStatus ks` with no DWARF
location. The reconstructed key-down blocks are:

```cpp
if (GetIsKeyboardKeyDown((RsKeyCodes)KeyFromArrayZero))
{
    if (ProcessKeyDown == false)
        ks.keyCharCode = KeyFromArrayZero;
    else
        AffectControllerStateOn_ButtonDown(KeyFromArrayZero, KEYBOARD);
}
```

The optional-key block has the same structure. The status writes optimize away; the negative equality's polarity
and integer promotion matter. Both flag tests need this form. A truth test, `== true`, `!= false`, `!flag`, or
changing only one key block retains the mismatch.

The baseline's first InstCombine makes an i1 phi for ProcessKeyDown. Before Reassociate the menu test has become
an OR of nonzero comparisons, so Reassociate sorts it as `or(count_nonzero, pending_nonnull)`.

With the nested negative equality, the first InstCombine instead leaves an i32 phi. Around Reassociate, its menu
input is the zero extension of `and(count_zero, pending_null)`. Reassociate sorts that AND by rank, but a later
InstCombine folds the comparison of the phi with zero into its incoming values. The inversion creates
`or(pending_nonnull, count_nonzero)` **after Reassociate**, leaving the original's order for code generation.
The earlier expression does not have to stay branch-shaped until after Reassociate.

The original Windows compiler matches all 58 functions in ControllerConfig.o. Grafting the rebuilt object into
an independently verified matching build and relinking produces a byte-identical ARMv7 library, without changing
Pad.h or MobileMenu.h.
