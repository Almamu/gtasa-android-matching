# new[] with an int size adds a check

Family: 4.7

**Symptom:** around a `new unsigned char[size]` the original has no compare and branch on `size`, but ours tests it
(clang's negative-size check, which picks -1 as the size) before calling `_Znaj`.

**Explained (2026-10-30):** the game is C++14; `tools/cc.sh` passes `-std=gnu++14` now, and clang only adds the
check up to C++11 (`docs/toolchain.md`). The workaround from before:

**Try:** give `new[]` an unsigned size: `new unsigned char[(unsigned int)size]`. In `war_game_service.cpp` the
DWARF types the locals as `int`, so the original either cast the size or took it from an unsigned expression; the
cast is unconfirmed.
