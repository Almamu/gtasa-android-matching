# A cleared flag computed after the old flags' test

Family: 4.3

**Symptom:** a flag cleared and then other flags tested (`info.ClearFlag(A); if (!(info.m_flags & B)) ...; else if
(!(info.m_flags & C))`): the original computes the cleared value first (`ldrb r2; and r3, r2, #0xfd; tst r2, #4;
strb r3`) and tests C later on the stored value (`lsls r1, r3, #0x1c`); ours tests first (`tst r2, #4; and r3, ...`)
and tests C on the old value. The IR order is the same in both; the difference is which value crosses into the
other block. Editing the IR to test C on the stored value matched, and so did a reload after the store that the IR
keeps but instruction selection forwards.

**Try:** look at the line table for a condition split over two lines (`&&` starting the continuation line, so the
surviving test's branch has the `&&`'s column, 3 for `\t\t&&`): the original tested both "required" flags, one of
them the flag just cleared. `CStreaming::SetModelIsDeletable` and `SetMissionDoesntRequireModel` matched with
`!(GetModelFlags(index) & GAME) && !(GetModelFlags(index) & MISSION)` and `GetModelFlags` for the C test too
(all-`IsFlagSet` also matches; plain `m_flags` reads don't), which fixed their ~10 inlined copies at once.
