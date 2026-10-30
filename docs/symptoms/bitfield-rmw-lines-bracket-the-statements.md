# A merged bitfield write's lines bracket its statements

Family: 4.11

**Symptom:** a run of bitfield assignments compiles to one `ldrh`/`and`/`orr`/`strh`, and the zero stores around it
come out in another order or merge differently (an `strh` where the original has two `strb`, or the reverse).

**Try:** the merged load keeps the first bitfield statement's line and column, the store the last one's: read both
from the line table (column = the `=`, so the member name's length) and keep the other statements outside that
range. In `CPlayerPedData::SetInitialState` the store's column named `m_JustBeenSnacking` (after the D-pad timers),
which put two plain members after the first four bitfields; then all three of `SetInitialState`, `CPlayerPedData()`
and `CPlayerInfo()` matched. A script that tries every single move of one line in the body (n² compiles, a few
minutes in parallel) found each constraint faster than reasoning about the store merging.
