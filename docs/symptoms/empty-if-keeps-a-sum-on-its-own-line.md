# An empty `if` shows as one line's arithmetic between two statements

Family: 4.11

**Symptom:** the line table has a row on a line of its own between two statements, holding only arithmetic that a
later statement uses (`FxMemoryPool_c::GetMem`: `m_currByte + numBytes` at line 123, between the alignment at 120 and
`pMem` at 132; the store of the sum is at 133), and on arm64 that arithmetic is scheduled before the later
statement's own loads while ours does it after (armv7 matches either way).

**Try:** a check whose body compiles to nothing, on that line: `if (m_currByte + numBytes > m_size) { }` (the
branch goes, the sum stays and the later `+=` reuses it, keeping the earlier line and position). Likewise a check
armv7 folds away can survive on arm64: `CGridRef::GetArtistBugstarID`'s line 153 `if (x == 255 || y == 255)` (as
`GetAreaName` has) is only visible in the arm64 code.
