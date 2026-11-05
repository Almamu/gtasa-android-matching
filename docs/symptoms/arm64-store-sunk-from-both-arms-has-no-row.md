# arm64 store sunk from both arms has no row

Family: 4.11

**Symptom:** a store or a load of the original has no row of its own in the line table where the draft's single
statement before the `if` has one, or it's the block's first instruction with line 0, and the constants around it load
in another order. `CMenuManager::ProcessMenuOptions`, case 36: `m_previousLanguage = -99` in the `2081:10` run, the
`m_PrefsLanguage` load at `0:17`, registers rotated from there.

**Try:** an instruction SimplifyCFG hoists or sinks from two arms gets no location: it continues the row before it,
or gives line 0 at a block's start. Write the statement in both arms, at the end for a sink, as `m_previousLanguage =
-99;` at the end of each arm of `if (LeftRight > 0)`; at the start hoists it and keeps the first register but not the
others. The same statement once after the `if` gives the same bytes but a row of its own.
