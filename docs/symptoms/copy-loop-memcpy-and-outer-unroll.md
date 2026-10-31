# A short array copy: memcpy through a d register, or word copies

Family: 4.5

**Symptom:** a small array copy (`for (C = 0; C < 6; C++) dst[C] = src[C];` of 16-bit values) comes out as a
NEON `vldr d16`/`vst1.16` plus a word, where the original has three `ldr`/`str` word pairs; writing the copies out
gives the word pairs but an enclosing loop (two iterations) is no longer fully unrolled and the function shrinks.

**Try:** LoopIdiomRecognize turns a one-element-per-pass copy into `memcpy`, and the backend copies 8 bytes or more
through a d register. A loop that copies two elements a pass (`C < 3`, `dst[C * 2]`, `dst[C * 2 + 1]`) isn't an
idiom; unrolled, DAGCombiner merges the halfword pairs into words. `CMirrors::RenderMirrorBuffer`: the original's
`C` location list (constant 1, 0, 1 over the same ranges) and the second copy leaving no line rows agree with that
form. The enclosing loop's full unroll then needs a body a few instructions cheaper
(`-mllvm -unroll-threshold=N` finds the margin: it unrolled at 157, the default is 150); stepping a pointer instead
of indexing `p[Screen].field` was enough there (marked FAKEMATCH: nothing says which cheaper form the original had).
