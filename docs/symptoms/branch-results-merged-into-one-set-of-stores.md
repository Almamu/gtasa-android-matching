# Both branches' results stored by one shared block

Family: 4.3

**Symptom:** the two arms of an `if` each compute three values (a position or a constant vector) and jump to one
block that stores them (`strd; str`); ours stores in each arm, or goes through a stack temporary with `vldr`/`vstr`.

**Try:** assign a local in each arm (`TempCoors = pTagEntity->GetPosition();` / `TempCoors = CVector(-4000.0f,
-4000.0f, -4000.0f);`) and write the stores once after the `if`. The DWARF lists the `CVector` constructor inlined
in that case. Case 1958 of `ProcessCommands1900To1999` (`script10.cpp`): 32 bytes off the function.
