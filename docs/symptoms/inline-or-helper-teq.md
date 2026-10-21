**Symptom:** a test of two mutually exclusive bitfield values compiles in the original to two flag materialisations
compared with `teq` (`cmp #0x800; movne r2, #1; cmp #0x1000; moveq r1, #1; teq r1, r2`). Ours compares twice and
branches (`cmp; it ne; cmpne; bne`).

**Try:** the inline helper that `||`s them instead of spelling the `||` out: `pAtomic->GetIsAnyTree()` rather than
`GetIsTree() || GetIsPalmTree()` (`CObject::Init`). The helper's body is the same `||`; going through it changes how
the two compares are combined. `!=`, `^` and `|` of the two getters were further off.
