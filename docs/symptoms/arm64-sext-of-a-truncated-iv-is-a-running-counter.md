# `lsl x12, x10, #32; add x12, x28, x12, asr #29`: a running int counter

Family: 4.5

**Symptom:** arm64 indexes an array with `lsl x, #32` and `asr #N`, then `sxtw x10, w10; add x10, x10, #3` for the next
step, where ours has a pointer walk from `array[i * 3 + j]`. Nothing in the loop's locals seems to hold that index.

**Try:** look at the location lists of the function's other locals (`tools/dwcmp.py --loclists`): a local with an `=0`
ours lacks is the counter. `RpGeometrySortByMaterial`: `currentIndex` starts at 0 and `sortVerts[currentIndex]` is bumped
in the unrolled inner loop, as a later loop also does with it; the column of `.matIndex =` leaves 12 characters for the
index. `(i * 3) + j` is the same array element, and gives another loop.
