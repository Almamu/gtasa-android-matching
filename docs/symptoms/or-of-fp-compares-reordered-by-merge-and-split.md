# `||` of float compares tested in another order than the source's

Family: 4.2

**Symptom:** a condition like `A.MagnitudeSqr() > 3.0f*3.0f || CTimer::GetTimeStep() < 0.2f || ...` where the
binary tests the cheap time-step compare first, so the draft was written in that order and the blocks around it
don't match.

**Try:** order the operands by the inlined calls' `DW_AT_call_line`s and the columns, not by the binary's test order:
clang merges two cheap float compares into an `or` and splits it again, cheapest first. `CCam::Process`'s player
smoothing (the `operator-`/`MagnitudeSqr` records on line 629, `GetTimeStep` and the other calls on 630) went from 0.849
to 0.936 with the distance written first.
