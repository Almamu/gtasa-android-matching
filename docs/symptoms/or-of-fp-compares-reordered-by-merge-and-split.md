# `||` of float compares tested in another order than the source's

Family: 4.2

**Symptom:** a condition like `A.MagnitudeSqr() > 3.0f*3.0f || CTimer::GetTimeStep() < 0.2f || ...` where the
binary tests the cheap time-step compare first, so the draft was written in that order and the blocks around it
don't match.

**Try:** order the operands by the inlined calls' `DW_AT_call_line`s and the columns, not by the binary's test order:
clang merges two cheap float compares into an `or` and splits it again, cheapest first. `CCam::Process`'s player
smoothing (the `operator-`/`MagnitudeSqr` records on line 629, `GetTimeStep` and the other calls on 630) went from 0.849
to 0.936 with the distance written first.

The same holds for integer tests: `CPedIntelligence::IsFriendlyWith` tests the respect bitmask (`tst`) before the
ped-type compare, but line 4864's columns (`m_pPed` at 11, the `||`s at 56 and 88, the last `&` at 106) give
`return ((m_pPed->GetPedType() == otherPed.GetPedType()) || (nBitFieldRespect & pedflag) || (nBitFieldLike & pedflag));`,
and only that order shares the `return true` block (86 bytes against 88; `AreFriends`, which inlines it twice, matches
with it).
