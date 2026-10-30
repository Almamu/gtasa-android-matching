# Common code of an inlined helper not hoisted above an if/else

Family: 4.4

**Symptom:** a long function calling the same helper (inlined) in both arms of `if/else` blocks with different
arguments comes out some bytes short or long, with registers shifted from the first such `if`: the original
computes the part of the helper's body that doesn't depend on the differing argument before the branch, ours in
both arms. The helper itself matches out of line. The helper's local in the original's DWARF has a location in every
inlined copy (ours has none) and covers the value that is finally stored.

**Try:** give the helper's local the value it's finally used with, in its initialiser, with the DWARF's type:
`CControllerConfigManager::SetControllerKeyAssociatedWithAction` matched in `InitDefaultControlConfiguration`
(7808 bytes against 7836) with `UInt32 SetOrder = GetNumOfSettingsForAction(Action) + 1;` and
`m_uiSetOrder = (eContSetOrder)SetOrder;` instead of `Int32 SetOrder = ...;` and `(eContSetOrder)(SetOrder + 1)` at
the store. With the `+ 1` at the store InstCombine places the reassociated adds after the first (differing) store of
the body, which stops SimplifyCFG's hoisting of the identical leading instructions of both arms.
