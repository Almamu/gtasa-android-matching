# A one-line wrapper laid out far from its definition

Family: 4.10

**Symptom:** a small wrapper (`bool CCam::LookLeft() { return LookRight(false); }`) is laid out much later in the
original than its definition line would put it (after functions defined thousands of lines later), and only its tail
call's `b`/`b.w` differs.

**Try:** clang lays functions out in the order their `llvm::Function` is first created, at the first reference or
the definition. If ours is laid out early, an earlier function references it that didn't in the original: there
the caller called the target directly (`CCam::Process` calls `LookRight(false)`, with no inlined `LookLeft` record),
so the wrapper's position is its definition's.
