# arm64: a `cmp` above the `csel`'s operands is one more cycle in the scheduler, a conversion written later

Family: 4.6

**Symptom:** arm64 only (armv7 already matches): every instruction aligns but `cmp; add; add; csel` comes out as
`add; add; cmp; csel`, in a small block that ends in float arithmetic (`CFont::GetStringWidth`'s inlined
`GetCharacterSizeFromScript`). Moving the `icmp`, the GEPs or a `sitofp` around *above* the `select` in the IR changes
nothing: SelectionDAG gives the compare the `select`'s order, and MachineScheduler keeps it next to the `csel` by
node order. A diamond doesn't help either: the backend's SimplifyCFG folds it, and early if-conversion puts the `cmp`
after the speculated code.

**Try:** give the scheduler one more cycle before it reaches the `csel`, which is what it needs to go over the critical
path (`-debug-only=misched`: `RemainingLatency 1 + 9c > CritPath 9`, then `Pick Bot BOT-PATH`): the `add`s then go before
the `cmp`. The `sitofp` after the `load`/`uitofp` does that, in the IR and in the source: `((float)Size[f].x[c] + edge)
* scale` for `(edge + (float)Size[f].x[c]) * scale`. InstCombine still gives `fadd (edge, x)`, so the `fadd`'s
registers don't show which way round it was written; `edge` written first is hoisted out of both arms of the `if`,
written last it is sunk with them. The same change put the `NonProportionalWidth` GEP first (its arm is the `select`'s
true value, the `if` folded after InstCombine had swapped the branch), which no spelling of the `if` had done. Other
units' `cmp x8, #0; add x8, x8, #0x30; ...; csel` got there by a larger block (`CCarCtrl::RemoveCarsIfThePoolGetsFull`).
