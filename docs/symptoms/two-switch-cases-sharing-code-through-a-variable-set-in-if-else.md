# Two switch cases share one copy of their code, entered with a constant the switch block sets

Family: 4.1

**Symptom:** one case's jump-table target sits inside another case's code: the switch block sets a register to a
constant before the `tbh` (`movs r0, #0x12`), the other case ends by setting it to a different constant
(`mov.w r0, #0xe`) and falls into the same block, which zero-extends it (`uxtb`) and uses it as a count. The shared
code's line rows are the second case's; a local the DWARF lists at function scope has `DW_AT_const_value` with only
the first constant (no location list). Two separate copies of the code (one per case, with literals) don't merge.

**Try:** both case labels on one body, `if (CurrCommand == FIRST) { ...first case's own code...; Var = 14; } else
{ Var = 18; }` followed by the shared code using `Var` (`UInt8 Var;` declared at function scope, not initialised).
Jump threading resolves the `CurrCommand` test per switch edge, so the switch's edge carries 18 into a phi; SimplifyCFG
folds the empty `else` block (only a `dbg.value` and a branch) into that edge and drops its `dbg.value`, which leaves
the single const 14 the DWARF shows. An initialised declaration (`= 18`) gives the same code but a location list with
both constants. `CRunningScript::ProcessCommands2100To2199`'s SWITCH_START/SWITCH_CONTINUED cases 2161/2162 (#99).
