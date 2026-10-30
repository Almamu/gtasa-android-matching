# A flag set only when clear, through a 64-bit read-modify-write

Family: 4.8

**Symptom:** the original tests a flag bit (`ldr.w r0, [sb]; tst.w r0, #1; ittt eq`) and only then loads the next
word too and stores both (`ldreq.w r1, [sb, #4]; orreq r0, #1; strdeq r0, r1, [sb]`), where ours calls the inline
setter (`SetUsesCollision(true)`: a 32-bit `orr`/`str`), and the DWARF lists no inlined setter there.

**Try:** write the test and the store on the bitfield itself: `if (... && !m_nFlags.bUsesCollision)
m_nFlags.bUsesCollision = true;`. Clang accesses a run of `uint32` bitfields through one storage unit as wide as the
run (64 bits for `CEntity`'s flags), so a direct store reads and writes both words; the inline setter's store was
narrowed. `CPlayerPed::SetInitialState` (#160): the columns put `m_pAttachToEntity &&` and the flag on line 430 and
`m_nFlags.bUsesCollision = true` on 431; the two stores after it (`m_pAttachToEntity = NULL`, ammo `= 0`) were
outside the `if` (one tab, unconditional in the original).
