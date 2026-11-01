# A free-slot search loop that stays unrotated tests the slot before the bound

Family: 4.5

**Symptom:** a short search loop (`while (i < N && a[i] >= 0) i++;`) is rotated and fully unrolled in ours (several
times the size), while the original keeps a two-block loop: the header computes `i + 1` and tests `i > N - 1`, the
latch loads the slot (`ldrsb`, `cmp #-1; bgt`) and loops. Every instruction of the loop has the `while`'s line and
column, the load included (it is the sext the promoted `BR_CC` built, not the load's own location); the store after
the loop indexes with `i + 1 - 1`. `-rotation-max-header-size=0` gets close, so something keeps LoopRotate away.

**Try:** the slot test first: `while (a[i] >= 0 && i < N) i++;` (it reads `a[N]` when every slot is used, as the
original does). `CPathFind::AddInteriorLink`: the first SimplifyCFG merges `i++` into the bound test's block, so the
loop's latch already exits and `LoopRotate::rotateLoop` gives up (`L->isLoopExiting(OrigLatch) && !SimplifiedLatch`,
`-debug-only=loop-rotate` prints nothing for it), and the compare stays in i8 with the branch's location. With the
bound first, the latch is the separate `i++` block and the loop rotates.
