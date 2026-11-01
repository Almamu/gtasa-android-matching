# An unused const global the original exports is dropped, and the whole file shifts

Family: 4.10

**Symptom:** a unit whose functions all match makes `make` differ everywhere from `.hash` on: `.dynsym` and `.dynstr`
a symbol short, every later section moved (`.text` starting 0x20 earlier and 0x50 longer, from the alignment
padding), while every function keeps its size. Comparing `nm -S --defined-only` of the original and
`build/libGTASA.so` (name, type and size, counted with `uniq -c`) shows the missing symbol: here `ShowSaveLog`, an
`R` (global read-only) byte. A namespace-scope `const bool ShowSaveLog = false;` has internal linkage in C++, so an
unused one is never emitted; the original's DWARF has it `DW_AT_external`.

**Try:** give it external linkage, with an `extern` declaration in the header the unit's globals are declared in (or
`extern const ... = ...;` in the `.cpp`). `savegame_overlay.cpp` linked identically once `GenericGameStorage.h`
declared `extern const bool ShowSaveLog;`. An earlier reading of the same failure ("13 `::Serialize` COMDAT copies
inline `AddDataFence` where the original's call it, and win the link") was wrong: the copies that differ are
discarded ones, compared against other units' linked copies.
