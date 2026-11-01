# A retry loop's last pass after `if (attempt < N) continue;` shares the loop test

Family: 4.5

**Symptom:** a loop over attempts (`switch (attempt++)` at its top) does its final work only in the last pass. The
original tests the pre-increment counter (`cmp rI, #N-1; blt header`) at the `if`'s line, and both arms skip the
loop's own test: the non-final arm branches straight to the loop body, the final arm falls into the work and then
leaves the loop. Ours, with `if (attempt == N) { ...final... }`, compares the incremented counter (`cmp rA, #N; bne`)
and keeps a separate latch with `cmp rI, #N-1; blt` (larger code, idiff 0.64).

**Try:** `if (attempt < N) { continue; }` followed by the final work at the same depth: the line table puts the
final block's statements at the `if`'s column, not one level deeper. `TriStripStripTris` (bameshop.cpp, inlined in
`TriStripMeshGenerate`): idiff 0.64 -> 0.82. `if (attempt >= N)`, `if (attempt > N - 1)` and a `do`/`while` were
worse; `if (!(attempt < N)) { ... }` was as close but contradicts the columns.
