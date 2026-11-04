# `and wN, wN, #0xffff` in the middle of an `or` chain: shifted `Bool16` getters

Family: 4.7

**Symptom:** arm64 only. The original has a redundant `and w8, w8, #0xffff` after a chain of flag terms and before the
last `orr`; each term is `lsr` then `and`, sharing the shifts; ours has the same terms with no mask.

**Try:** each term is a `Bool16`-returning getter, shifted: `pSound->GetRolledOff() << 6` rather than `(m_Environment &
0x400) >> 4`. The inlined getters are `i16`; probably (**unconfirmed**, inferred, not traced) InstCombine folds the zexts of the `or`s into one zext of an `i16` `or`,
and the chain is deeper than the DAG's known-bits limit, so the mask stays. A term that isn't a getter (the last one in
`CAESoundManager::Service`'s `PlaySound` flags) ends the chain, which is where the mask sits. `cond ? 8 : 0` gives
`and` then `lsr` instead. Armv7 can't tell these apart. The columns line up with the getters' name lengths.
