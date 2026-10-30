# A bool result kept in a callee-saved register

Family: 4.2

**Symptom:** a function returning `bool` is the original's size, but ours keeps the result in a callee-saved
register (`movs r5, #0` before each exit, `mov r0, r5` at the end) where the original materialises it in `r0` at a
shared return block (`movs r0, #1`) reached by most exits, with one `movs r0, #0; b` block.

**Try:** check what each exit returns in the original before rearranging the source: the shared block is the value
most exits return. `CControllerConfigManager::LoadSettings` returns `true` when the file is missing, invalid or older
than version 8 and `false` only when an action number doesn't match; with the body in `if (FileIsValid) { ... if
(SettingsVersionNumber >= 8) { ... } }` and one `return true;` at the end it matched.
