# A switch of returned strings is a jump table in the original, a lookup table in ours

Family: 4.1

**Symptom:** a function returning a string per weapon (or other enum) value is a `tbb` jump table in the original,
each case loading its string and branching to a shared `mov r0, r1; pop`, but a `.Lswitch.table` of string pointers
in ours, whatever the `switch`'s shape (returns, a variable per case, empty cases, `default: break;`). The original
also has two blocks loading the same string for two values (the cases weren't grouped), one string hoisted before the
`tbb` for the cases that reach the join directly, and a dead block loading the default.

**Try:** an `if`/`else if` chain of `==` tests, each reading the value again (`pPlayer->GetWeapon()->GetWeaponType()
== WEAPONTYPE_X`), with `||` for values that share a string. SimplifyCFG only merges the chain into a switch after
GVN has removed the repeated loads, which is after the pass that builds lookup tables, so it stays a jump table. The
first test's string is the hoisted one (only the first position matched), and the chain's order is the order of the
unit's strings in `.rodata.str1.1` (the piece in `build/split/obj` keeps the ones not merged with other units') and
the reverse of the literal pool's. `CWidgetButtonAttack::GetTextureName` (#51): the throw group first, then an order
no enum or table gives.
