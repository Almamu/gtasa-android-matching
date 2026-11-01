# Two calls sunk into one give a two-armed `ite`

Family: 4.4

**Symptom:** a call's argument is picked by a condition: ours materialises one constant and overwrites it under
`it hi`, the original sets both under `ite hs` (`movhs r1, #43; movlo r1, #199`), and the second `mov` has another
source line than the call (the line table shows two calls, at two lines, for one `blx`).

**Try:** two calls in an `if`/`else` (each with its own follow-up), which SimplifyCFG sinks into one call with a phi
for the differing argument, instead of a `?:` in the argument. The phi's copies are if-converted into the two-armed
`ite` (`CTaskComplexKillPedOnFootArmed::CreateSubTask`'s `Say(43)`/`Say(199)`).
