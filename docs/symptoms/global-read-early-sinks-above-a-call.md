# A global the original loads before a call in one branch is read before the branch in the source

Family: 4.3

**Symptom:** Same size, same instructions; in one arm of an `if`/`else` the original loads a global (a function-scope
static, often an `i1` after GlobalOpt, so with no debug location) *before* the arm's call (`ldrb r5, [r2]` among
`sprintf`'s argument setup), ours loads it after the call and the store that follows, where the source tests it.
LLVM never moves a load above a call that may write memory, and GlobalsAA can't help with a libc call, so no
spelling of the later test moves it.

**Try:** Read the global before the `if`, in a statement that leaves no code of its own: `if (ReadApkAsZip)
checkAPK = false;` at the top, the later test reading `checkAPK` instead (`checkAPK = checkAPK && !ReadApkAsZip;`
gives the same code). The load sits in the entry block with its only use in that arm, and InstCombine sinks it to
the start of the arm, before the call. Check it first in the IR: move the load above the call in `-S -emit-llvm`'s
output and compile the `.ll` (`tools/cc-debug.sh --c f.ll f.o`; strip `nnan ninf` from calls, which LLVM 5's parser
rejects on non-float calls); if that matches, look for a source that reads it early. The line table agrees when the
lines before the `if` have no rows. `NvFOpen` (nv_file.cpp, OSWrapperInt.cpp's unity build).
