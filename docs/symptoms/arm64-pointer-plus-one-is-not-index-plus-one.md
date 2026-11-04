# `&p[i + 1]` against `p + i + 1` in an inlined helper, inside a loop

Family: 4.5

**Symptom:** a loop calls an inlined `memmove(&p[i], &p[i + 1], ...)` (`OSArray::Remove`) and breaks out; on arm64 the
original computes the source as the destination plus the element size (`add x1, x0, #8`) after the loop, ours keeps a
second induction variable for `&p[i + 1]` (`add x1, x1, #8` in the loop) and is one instruction longer. armv7
matches either way.

**Try:** `p + i + 1`: the 32-bit `i + 1` (unsigned, zero-extended to 64 bits) can't be folded into `&p[i]`, the
pointer arithmetic can. `OSArray::Remove` in `LIBArray.h` fixed `OALSource::UnqueueBuffers` and both `OALSource`
destructors; the spelling is unconfirmed (the columns don't fit either form exactly).
