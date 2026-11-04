# A missing float local changes ARM64 fused-operation scheduling

Family: 4.6

**Symptom:** ARMv7 matches, but ARM64 schedules fused arithmetic differently and a fallback expression emits an
extra instruction. The source declares a DWARF float local but never assigns or uses it; the original line table
has a separate negation before the square root and separate numerator/denominator statements before `atan2`.

**Try:** Restore the scalar assignments at their original statement boundaries before changing declarations or
compiler flags. In `BoneNode_c::QuatToEuler`, `sy = -matrix[0][2]` precedes the square root and `atan2(sy, cy)`;
the fallback assigns `cx` and `sx` before `atan2(-sx, cx)`. Its denominator starts `1.0f - 2.0f * x * x`, rather
than `-2.0f * x * x + 1.0f`. Those forms matched ARMv7 alike but gave different ARM64 fused operations. The
fallback also assigns `cz = 1.0f`, `sz = 0.0f` and uses `atan2(sz, cz)`, as their original constant location lists
show. The resulting function matches both architectures without changing headers or declaration order.
