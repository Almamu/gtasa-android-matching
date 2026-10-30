# Jump-table case blocks laid out by how many labels reach them

Family: 4.1

**Symptom:** a big `switch` lowered to a jump table has the original's case blocks in another order, or one case
group's shared block loads two fields with `ldrd` where the original has two `ldr`.

**Try:** block placement orders the targets by weight, the number of case labels reaching each: more labels first,
ties in case-value order, then single-label cases by value. Split a label into its own identical body, or merge
labels, until the counts give the original's order; identical bodies written per case (then tail-merged) also give
the two `ldr`s. `CCarCtrl::SteerAICarWithPhysics_OnlyMission` needed case 0 apart from 10/11 and 9/13/24 as three
identical bodies.
