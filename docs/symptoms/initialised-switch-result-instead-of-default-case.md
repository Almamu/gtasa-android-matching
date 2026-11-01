# Each case's constant in its own block: the switch result is initialised, with no `default:`

Family: 4.1

**Symptom:** a `switch` that only picks a value (`nCommand = 1; break;`) has a small block per case in the original
(`movs r5, #1; b join`), with the default's own block too; ours sets one case's values in the switch block itself,
before the `tbb`, so the case jumps straight to the join, and the registers around it shift.

**Try:** initialise the variable at its declaration (`int16 nCommand = GCOMMAND_NONE;`) and drop the `default:`
case. The switch block then reaches the join directly (the default edge) with its own phi values, so SimplifyCFG
can't fold another empty case block into it, and codegen gives each case its block
(`CTaskSimpleGunControl::ProcessPed`).
