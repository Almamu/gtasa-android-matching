# The arm64 build's add order shows a narrowing cast

Family: 4.7

**Symptom:** `int += long long expression` matches on armv7 (Thumb's `add r0, r1` hides operand order), but the arm64
build (`lib/arm64-v8a/libGTASA.so`, same compiler) has `add w8, w10, w8` with the loaded value first where ours has
it second.

**Try:** cast the right-hand side, `x += (int)(...)`: the add is then an i32 add of the load and a `trunc`, which
InstCombine keeps load-first, where an i64 add puts the division first and the `zext`ed load second. Compiling the
function for aarch64 (cc.sh's flags with `-target aarch64-none-linux-android`, the aarch64 sysroot headers) and
diffing it against the arm64 original is a quick check of a shape the armv7 code can't tell apart. `updateUsage`
(Telemetry.cpp, #1211).
