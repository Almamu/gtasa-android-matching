# Index count guard tested as `3n - 6 >= 1` instead of `3n >= 7`

Family: 4.5

**Symptom:** a loop over a triangle fan's indices (`for (i = 0; i < count; i++) pIndex[i] = ShadowIndexList[i];`)
is guarded in the original by `subs r1, #6; cmp r1, #1; blt`, in ours by `cmp r1, #7; blt`; the rest of the function
(here a whole `RenderStaticShadows`) then shifts registers and spills, and the GOT address of the copied table is
loaded in a different place.

**Try:** write the count as `(NumPoints - 2) * 3`, not `NumPoints * 3 - 6`, in the loop and in the matching
`StartStoring` argument. InstCombine distributes the multiply into `3n - 6` but drops the `nsw` flag, so the rotated
loop's `3n - 6 > 0` guard isn't folded into `3n > 6`. Matched `CShadows::RenderStaticShadows`.
