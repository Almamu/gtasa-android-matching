# An arm64-only comparison is a 64-bit constant armv7 folds away

Family: 4.7

**Symptom:** arm64's original compares a pointer with a 64-bit constant (`mov x9, #-0x3333333333333334; cmp x8,
x9`) and branches on it. armv7's original has no such test at all, and our draft matches armv7 without it.

**Try:** a comparison that is always false on a 32-bit build, i.e. the pointer converted to a 64-bit integer against
the 64-bit constant: `(u_native)p != 0xCCCCCCCCCCCCCCCCULL`. A 32-bit `u_native` is zero-extended and can never
equal it, so armv7 drops the test, and one source gives both builds. `CCustomCarEnvMapPipeline::
CustomPipeMaterialSetup` skips an env map texture equal to MSVC's fill for uninitialised memory this way. The cast
and literal are unconfirmed (only the code is), so say so in a comment. An `#if defined(__aarch64__)` would also
work, but nothing in the line tables shows one: both builds have the same lines.
