# A vectorized loop differs: read its scalar remainder first

**Symptom:** a loop the original vectorized comes out a different size, and the NEON code is hard to map back to
source. The scalar remainder loop next to it (the `ldrb`/`strb` copy that handles the last elements) is plain code:
compare it first. In `RQTexture::ConvertToRaw32` it showed that the original reads `srcData[2]` (the next pixel's first
byte) for the 4444 and 5551 alpha bytes, a bug the vector code only showed as an extra load at `src + 1` and a forced
scalar epilogue (`ands r0, n, #0xf; it eq; moveq r0, #0x10`). It also showed the 5551 alpha as `-(x & 1)` (`rsb`,
`vneg`), not `x & 1 ? 0xff : 0` (which vectorizes to `vshl` pairs).

**Try:** make the scalar remainder identical first (byte offsets, operation forms), then compare the vector body.
Still open there: the original computes some 565/5551 channels at 16 bits where ours uses 32 (`wip/`).
