# Two arms' stores to different members come out as predicated stores

Family: 4.3

**Symptom:** an `if`/`else` that stores the same value to a different member in each arm (`((CAutomobile *)v)->
m_BlowUpTimer = 0` / `((CBike *)v)->m_BlowUpTimer = 0`) is `ite ne; strne; streq` in the original, while ours
selects the address and stores once (`addeq r1, ...; str r8, [r1]`), with registers shifted around it. The line
table puts the call after the `if`/`else` on the arm's last line, with no row of its own.

**Try:** the statement that follows was written in both arms (`FindPlayerVehicle()->Fix();`). SimplifyCFG sinks
the identical calls into the join block, which stops its sinking at the calls, so the stores stay in their arms.
`CGarage::Update`'s respray case matched this way.
