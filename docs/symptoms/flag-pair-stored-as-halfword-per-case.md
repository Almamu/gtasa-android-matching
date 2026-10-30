# Flag pair stored as a halfword per case

Family: 4.3

**Symptom:** a switch whose cases all end by setting the same two adjacent `bool` members (one always `false`, the
other `true` or `false` per case) stores them in the original as one `strh` with a constant per case (`movs r0, #0` /
`mov.w r0, #0x100`) and a shared tail at line 0; ours stores two bytes once after the switch, the second from a phi
register (`strb r0, [r4, #9]; strb r6, [r4, #0xa]`, with `movs r6, #...` set early in each case).

**Try:** write the two assignments in one order in some cases and in the other order in the rest: SimplifyCFG only sinks
the stores into the join when every case ends with them in the same order, and the per-case constant stores are then
merged into a halfword by the DAG and tail-merged by the backend. `CTaskSimpleClimb::StartAnim` matched with
`m_bChangePosition` first in the grab and pull-up cases and `m_bChangeAnimation` first in the others (or the other way
round: either split matches, so which cases had which order is unconfirmed).
