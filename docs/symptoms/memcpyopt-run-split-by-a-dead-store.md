# An address kept across a memset call: MemCpyOpt's run of zero stores is split in the original

Family: 4.3

**Symptom:** a constructor zeroes several member ranges; ours keeps one range's start address (`add x20, x19,
#0x124`) in a callee-saved register across the `bl memset` of an earlier range (one more register saved in the
prologue), the original computes it after the call. Moving that GEP after the memset calls in the optimised IR gives
the original byte for byte. The line table has a few empty lines between the last earlier range's statement and the
first statement of this range.

**Try:** something between the two groups of statements that ends MemCpyOpt's scan of zero stores (a bitfield write's
load, a store of a non-zero byte): its memsets are then created at two points, and the later range's GEP comes after
the first range's memset call. Any dead store there leaves no code (DSE removes it later), so the line table shows
nothing. `CPhysical::CPhysical()` on arm64 (lines 126-129, between the collision record loop and
`m_fDamageImpulseMagnitude`); the statement itself is unknown (FAKEMATCH #2009).
