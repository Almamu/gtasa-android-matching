# A pool lookup tests the handle with `cmp #-1; ble` and reloads the flags, where the original hoists the flags load

Family: 4.4

**Symptom:** after an inlined `CPool::GetAt`, the original loads `m_aFlags` before the handle test (`ldr rF,
[rPool, #4]; cmp rH, #0; blt`) and reuses that load in a later `GetIndex`; ours tests first (`cmp rH, #-1; ble`),
loads the flags after it and again on the failure path.

**Try:** the shape of the inline, not of the caller. `GetAt` had a `slot` local (`int32 slot = index >> 8;` inside
`if (index >= 0)`); the DWARF's `GetAt` has no locals and the line table puts the whole test on one line (pool.h:357:
the `&&` at column 17, `m_aFlags` at 20, the `==` at 41). Written as `if (index >= 0 && m_aFlags[index >> 8] ==
(index & 0xff)) return (T *)&m_aStorage[index >> 8];`, `ProcessCommands1800To1899` case 1891 (#96) matched and
nothing else in the build or the `wip/` drafts changed. Check an inline's locals with
`llvm-dwarfdump --name=MANGLED --show-children` before trusting a helper local in a header.
