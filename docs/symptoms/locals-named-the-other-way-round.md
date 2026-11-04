# Two locals named the other way round

Family: 4.11

**Symptom:** a loop header's two phis (or two registers) come out swapped, every instruction aligns, and no
declaration order, quick-path alloca or `if` shape fixes it. The DWARF can't tell the two apart: both locals have
only `DW_AT_const_value 0` (or no location), so it names them without saying which register is which.

**Try:** the line table's columns. `CMenuSystem::FillGridWithCarColours` (arm64): `while (X < 64)` has its `<` at
column 13, so `X` is three letters (`num`), and the colour index's `++` is at 1088:16 (`colour_count++` at three
tabs). Our draft had the roles the other way round (`colour_count` the grid count, `num` the table index); swapping
the names swaps the allocas, which is the phi order the original has. mem2reg's processing order
(`tools/m2rorder.py`) only says which alloca has to come first, not that the names were wrong.
