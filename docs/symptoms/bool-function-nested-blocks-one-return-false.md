# A bool function's tests nested to its end, with one return false

Family: 4.2

**Symptom:** a `bool` function whose draft returns `false` after each failed test has duplicated return blocks, or
keeps the result in a register, where the original has one `return false` path. The DWARF puts the locals declared
after the first tests in nested lexical blocks that run to the end of the function.

**Try:** nest the tests, `if (a) { T x = ...; if (b && c) { ...; return true; } } return false;`, following the
blocks' declaration lines (`CCarEnterExit::IsVehicleStealable`, `TaskCarUtils.cpp`: `upsideDownCarChecker` at 1264
and `pPedGroup` at 1278 in nested blocks). Related: a function whose DWARF has no result local returns from each
branch rather than setting one (`CTaskSimpleFightingControl::CalcMoveCommand`, 624 bytes against 612 with an
`nCommand` local, matching without it).
