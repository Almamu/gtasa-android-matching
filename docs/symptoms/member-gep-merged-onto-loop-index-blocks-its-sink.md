# A member read on an indexed element keeps the loop's index sext in the header

Family: 4.5

**Symptom:** a loop over `m_List[i]` with a 16-bit `i` comes out with a pointer induction variable (`adds r4, #0x74`
per iteration, the element addressed from it) where the original keeps the counter and recomputes the element
address with `sxth` + `smlabb` in the body (its `sxth` on the `for` condition's `i` column), and the function is
tens of bytes shorter or longer. The trace (`-print-after-all`) shows the index `sext` still in the loop header when
LoopRotate runs, which makes it an `i32` phi that LSR turns into a pointer.

**Try:** read the element's fields through its inline accessors (`m_List[i].GetSoundID()`) instead of directly
(`m_List[i].m_SoundID`). InstCombine only sinks the header's `sext` into the body while it has one use, and the
module-level InstCombine, which runs before inlining, folds a direct member GEP (`gep(gep(this, list, sext), 0, 1)`)
into one GEP on that `sext`, giving it a second use; an accessor is still a call then, so its GEP is folded after the
`sext` has been sunk. Accessors whose loads merge with others leave no inlined-subroutine DIE, so the DWARF can't tell
the two apart. `CAESoundManager::RequestNewSound` (with `break;` and a post-loop `if (i < 300) return
&m_VirtuallyPlayingSoundList[i];`, whose `return` reuses the loop's `sext` and needs the later function-level sink).
