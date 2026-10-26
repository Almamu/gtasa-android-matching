**Symptom:** a small `bool` helper (`UseSkinning` in `skinmbr.cpp`: three tests in turn) is inlined into several
callers. In one of them (`openglSkinAllInOneAtomicInstanceCB`'s `emu_ArraysStore(!UseSkinning(geometry), ...)`) the
original evaluates the last two tests without a branch (`movgt`/`moveq` then `orrs`), while its own out-of-line copy
and the other callers branch. Ours either branches everywhere or speculates everywhere, depending on how the helper
is written.

**Try:** no form found that reproduces both; `if (skin) { if (numBones > max) return false; return gpu != 0; }`
matches the out-of-line copy and the reinstance callback, `if (!skin || numBones > max) return FALSE; return
UseGpuSkinning;` with an `RwBool` return makes the instance callback the right size but the reinstance one 8 bytes
short. Unsolved: the caller's own shape around the call is the likely difference.
