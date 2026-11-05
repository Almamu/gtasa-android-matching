# arm64: a second `sxtw` of a parameter is a flag still true on the path that skipped the block

Family: 4.2

**Symptom:** armv7 matches, but arm64's original sign-extends a parameter twice (`sxtw x20, w19` inside `if (x)`, then
`sxtw x19, w19` before the loops, with the parameter kept in `w19`) and ours keeps the first one. The test between
them has a row at an `&&`'s column, and a `bool` local has `DW_AT_const_value` 1 where ours (set to `true` in one arm,
tested later) has 0: a flag's single constant is its first dbg.value, so the DWARF gives its initialiser.

**Try:** initialise the flag the other way and clear it on the failing arm, doing the work in the `else`: `bool
FileIsValid = true; if (FileHandle) { ...; if (strncmp(...) == 0) { FileIsValid = false; } else { Seek; ReadEndian; }
} if (FileIsValid && SettingsVersionNumber >= 8) { ... }`. The path with `FileHandle == 0` keeps the flag true, so it
reaches the `>= 8` test while GVN runs: the block with the loops isn't dominated by the first `sxtw`, and only the
later JumpThreading threads that path away. `CControllerConfigManager::LoadSettings` (#1848). The columns don't tell
it all: the original's `&&` is one column later than this spelling's (148:19 against 18), unexplained.
