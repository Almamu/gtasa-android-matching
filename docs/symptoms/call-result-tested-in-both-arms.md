# A call's result tested after an if/else is really tested in each arm

Family: 4.3

**Symptom:** both arms of an `if`/`else` call the same function and the code after the call is shared (the original's
line table gives it line 0); ours, with a `bool` local set in both arms and tested after them, is the same size but
the registers around the shared call differ (a zero kept in `lr` instead of `r6`, an address computed in another
place).

**Try:** if the DWARF has no such local, test the call in each arm: `if (!StoreStaticShadow(...)) { if (Type !=
SHAD_TYPE_SCRIPT_OIL) Type = SHAD_TYPE_NONE; }` twice; tail merging leaves one copy, with line 0. Matched
`CShadows::UpdatePermanentShadows`, with the loop's `if (Type != NONE) { ... if (UnderWay >= Duration) ... else if
... else ... }` nesting from the line table instead of `continue`s.
