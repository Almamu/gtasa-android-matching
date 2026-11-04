# Stack realigned for a vectorised copy

Family: 4.9

**Symptom:** the original realigns the stack (`mov r4, sp; bfc r4, #0, #4; mov sp, r4`) for a 16-byte local whose
DWARF type has no alignment beyond 4, and copies into it with `vld1.32 {d16, d17}, [rN]` then `vst1.64 {d16, d17},
[r4:0x80]`. A struct assignment (`sphere = *(RwSphere *)&src;`) gives the same pair of instructions but no realignment
and a `[r4]` store (12 bytes shorter). Declaring the local `__attribute__((aligned(16)))` matches, but it's invented.

**Try:** four scalar copies of the floats instead of the struct copy. The SLP vectorizer turns them into a `<4 x float>`
load and store, and InstCombine raises the destination alloca's alignment to the vector type's preferred alignment
(`v128:64:128` in ARM's datalayout, so 16). A `memcpy` never gets that, and neither does a temporary in between
(`RwSphere tmp = src; sphere = tmp;`). arm64 matches either way (its stack is always 16-aligned), so it can't tell them
apart. `CVisibilityPlugins::FrustumSphereCB` (#1713): `sphere.center.x = p[0]; ... sphere.radius = p[3];` matches both
builds without the attribute. The original's own spelling of the four copies is still open.
