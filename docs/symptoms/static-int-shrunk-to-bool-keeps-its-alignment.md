# A one-byte static at a four-byte aligned address

Family: 4.10

**Symptom:** moving a unit to `src/` gives `.bss` offsets one to three bytes off from some static on: in the
original a function-local static has symbol size 1 but sits at a four-byte boundary after another one-byte static
(`DrawBackground`'s `dir` at `+4` from `GetNewTime`), ours packs it right after. The DWARF types it `int` and gives it
no location.

**Try:** declare it `int` (`static int dir;` in `CMenuManager::DrawBackground`, set to `true`/`false`): GlobalOpt
shrinks a static that only ever holds two constants to an `i1` global, keeping the `int`'s alignment and dropping its
debug location. A `bool` static shrinks the same way but packs.
