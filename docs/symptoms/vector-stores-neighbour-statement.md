**Symptom:** a run of stores into a local array (`pszEntries[nEntries++] = "..."`) merged into `vst1.32` from
`d16`–`d19` matches except for which vector registers hold which half and the order of the two `vst1`s; the same
size, the line table the same.

**Try:** move an unrelated statement next to them: in `CCheat::HandleCheatMenu`, `CWidgetListText::SetScroll(0.0f)`
after the `WidgetPosition` declaration instead of before it.
