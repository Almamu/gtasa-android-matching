# arm64-only code shows as line numbers armv7's line table lacks

Family: 4.11

**Symptom:** an arm64 function has extra or differently split statements (a field read in two calls instead of one,
an `add` armv7 doesn't have), and the arm64 line table's rows for them are on lines the armv7 line table never
uses (and the reverse), while the lines around them agree.

**Try:** an `#if defined(__aarch64__)` block with the arm64 statements on its lines and armv7's in the `#else`.
`RpHAnimKeyFrameStreamRead` (#1743): arm64 reads `time` (347) and `q`/`t` (350) apart, around the padding only its
`RpHAnimKeyFrame` has, and divides the offset by 36 signed (367); armv7 reads the 8 reals at once (354) and divides
by `sizeof(RpHAnimKeyFrame)` (369). `HAnimRead`: arm64's `maxInterpKeyFrameSize += 8` on line 723, between the read
(716) and the allocation (729). Compare the two builds' `tools/lines.py` row lists for the function first.
