**Symptom:** a two-part condition tests its parts in the other order: the original `tst.w r2, #0x84; it ne; cmpne
r5, #0`, ours `cmp r5, #0; it ne; andsne r0, r2, #0x84`, and swapping the `&&` operands changes nothing.

**Try:** nest the tests with the `else` written twice: `if (flags & mask) { if (texture) {...} else A; } else A;`.
The duplicated `else` is tail-merged, and the outer test comes first (`_rpMatFXOpenGLDefaultRender`).
