# A range test's then-block is a select on armv7 but a predicated add in the original

Family: 4.2

**Symptom:** `if (c >= 'a' && c <= 'z') *dest = c - 32; else *dest = c;` on a 16-bit `c`. The original armv7 has
`cmp #0x19; it ls; uxtahls` (a branch IfConversion predicated), ours `cmp #0x1a; addlo` (a select). The original
arm64 code is `cmp #0x1a; csel lo`, and every spelling (`&&`, `&`, `(GxtChar)(c - 'a') <= 25`) matches arm64. So only
armv7 tells the forms apart (`GxtCharMakeUpperCase`, #465).

**Try:** what matters is where the store's `zext i16 to i32` is when the first InstCombine runs. With `&&`, EarlyCSE
gives the then-block the first test's zext. InstCombine narrows the compares to i16 but can't sink the zext, because
the then-block's sole predecessor is the second test's block. SimplifyCFG's SpeculativelyExecuteBB later sees
`add` + `trunc` (trunc is free: cost 1) and makes a select. With `&`, the test is one block whose sole successor is the
then-block, so the zext sinks into it, `zext` + `add` cost 2 on ARM and the branch stays. On arm64 zext is free, so all
forms are speculated. A source that keeps a then-block value EarlyCSE can't share with the condition's would let `&&`
match; none is known yet.
