# SLP store chains split by the stores' types (float against i32)

Family: 4.3

**Symptom:** a constructor that assigns many constant `CVector2D`s (33 stores in a row to one object) has fewer
`vld1`/`vst1` pairs in the original than ours, and they start at odd places (a `.y` followed by the next entry's
`.x`). No order of the assignments gives the original's: LLVM 5's SLP vectorizer takes a block's stores to one object
in chunks of 16 in program order and only chains neighbours of the same type (`isConsecutiveAccess` compares the
pointer types), so the vector stores fall where the store types change.

**Try:** look at the stores' IR types before SLP (`-mllvm -print-after-all -mllvm -filter-print-funcs=...`, the dump
before "SLP Vectorizer"). An inlined `CVector2D::operator=` copies through `i32` (InstCombine turns its load/store
pair into integers before it's inlined), so a component that is a constant by then is an `i32` store; one computed
from a member load (`-m_fScale`, `m_fScale + offset`) stays a `float` store, because InstCombine turns
`store (bitcast float %x)` into a float store before GVN folds `%x` to a constant. `Set()` or a direct member store
is always `float`. `CFollowLeaderOffSets::CFollowLeaderOffSets` (TaskSeekEntity.cpp) matched with every non-zero
coordinate written in terms of `m_fScale` (assigned first, line 118) and the zeros as literals; writing the values
as literals (all `i32`) or with `Set` (all `float`) gives seven vector stores instead of four. A probe that stores
chosen components through `*(int *)&` finds the type pattern first; a small simulation of the chunking
(`vectorizeStoreChains`/`vectorizeStores` in `build/clang-r15c-src/llvm/lib/Transforms/Vectorize/SLPVectorizer.cpp`)
narrows the candidates.
