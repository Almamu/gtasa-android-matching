**Symptom:** `tools/funcdiff.py` says a function matches, but the build differs inside it by one call: the original
calls `__aeabi_memcpy` where ours calls `__aeabi_memcpy4` (or the other way round). funcdiff masks relocations, so it
doesn't see the target symbol; `make`'s compare does (`emu_ArraysLock`, `ImplArrays.cpp`).

**Try:** clang takes `memcpy`'s alignment from the argument expressions' types. Casting an integer handle to the
struct type (`(ArrayState *)arrayRef`) gives 4-byte alignment and `__aeabi_memcpy4`; a `(void *)` cast gives
`__aeabi_memcpy`. When a unit matches in funcdiff but not in `make`, compare the relocations
(`readelf -r`) of our object against the piece.
