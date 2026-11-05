# A constant's line and column show a test sunk from another statement

Family: 4.11

**Symptom:** a constant loaded right before a compare has another statement's line and column
(`RotCamIfInFrontCar`: the `fcmp` at 8639, its constant at `8608:19`), that line has no other code, and the DWARF has a
flag like `=0 =1` with no register, as if assigned unconditionally. The dependent code differs a long way before the
compare: an SLP `fmul v2.2s` for a dot product in the block above, where ours has scalar `fmadd`s and is 12 bytes longer.

**Try:** the column is the operator of a test written there: `if (ForwardResult > 0.1f) GoingForward = true;` at 8608,
and the later condition tests the flag, not the value. The flag folds into the compare and InstCombine sinks it, but
only after the SLP vectorizer has seen a compare in the dot product's block (compares are its roots). The speculated
`then` block leaves its `dbg.value`, the `=1`. A column is a position in the text: count it before believing a value is
tested where the `fcmp` is.
