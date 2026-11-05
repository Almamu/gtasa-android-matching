# arm64: a `bl memset` after an address computed for a later statement is a store merged into the loop's memset

Family: 4.3

**Symptom:** armv7 matches, but arm64's original computes an address of a later statement (its row is that statement's,
or an inlined call's) before `bl memset`, keeping it in a callee-saved register, and ours saves the arguments across
the call instead (a bigger frame, the address after the call). Moving the `llvm.memset` after the GEP in the IR gives
the original's bytes. The memset's row isn't the zeroing loop's body: it's the `=` of a plain store (`ActionText[0] = 0`
at 3947:16, one tab deep, where the loop's body would be two).

**Try:** look for a zeroing store next to the loop, and write it: `ActionText[0] = 0;` before `for (i = 0; i < 50;
i++) ActionText[i] = 0;`. LoopIdiom makes the loop a memset in the preheader; MemCpyOpt then merges the store and that
memset (`tryMergingIntoMemset`) into a new one placed where its scan stopped, at the first instruction that touches
memory (the load), so after the pure `zext`s and GEP, with the store's location. arm64 schedules from source order
(`src_ls_rr_sort`, IR order decides around a call: `-debug-only=pre-RA-sched`), so that position shows; armv7 expands
the memset to stores and doesn't care. `GetControllerSettingTextKeyBoard` (ControllerConfig.cpp, #1848). The loop's
first index is told by `i`'s `DW_AT_const_value`: `i = 1` gives the same bytes, but `const=1`.
