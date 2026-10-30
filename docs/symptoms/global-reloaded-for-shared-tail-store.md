# Global reloaded from the GOT for a store shared by two branches

Family: 4.3

**Symptom:** the same size, but ours saves one more register (`push {r4, r5, r6, r7, lr}` against
`{r4, r5, r7, lr}`). Ours keeps a global array's address in `r6` for its last two stores. The original reloads it
from the GOT and stores `r0` at `[r1, #4]` in a block that another branch reaches with `b` after `movs r0, #0`.

**Try:** the other branch also writes that element (`reflBuffer[1] = NULL;` next to `reflBuffer[0] = NULL;`). Branch
folding then merges both branches' last store into one block. If the line table puts the whole condition on one line,
write it as one `if` with `&&`/`||` and an `else if`. `CMirrors::CreateBuffer` (`specialfx.cpp`).
