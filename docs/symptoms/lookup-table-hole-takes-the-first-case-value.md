# A switch lookup table's hole holds another value than the original's

Family: 4.1

**Symptom:** a `switch` that sets a value per case (with a `default` that errors out) becomes a lookup table guarded
by a hole bitmask (`movs r2, #0x37; lsr.w r1, r2, r1; lsls r1, r1, #0x1f`) in both, and the code matches, but one
word of the table differs: the entry for a value no case lists (masked out by the bitmask) is `2` in ours and `4` in
the original.

**Try:** reorder the cases. With a hole bitmask, SimplifyCFG fills the holes with the result of the switch's *first*
case, so the hole's value names the case the source lists first. In `_rwOpenGLRasterLock` (baintogl.cpp) the
bytes-per-pixel switch has `case rwRASTERFORMAT8888: bytesPerPixel = 4;` before the 1555/565/4444 group; the LUM8
hole then reads 4 as in the original.
