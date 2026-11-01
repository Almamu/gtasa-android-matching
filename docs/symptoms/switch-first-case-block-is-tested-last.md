# A small switch tests the case whose block comes first last

Family: 4.1

**Symptom:** a three-case switch with identical bodies (tail-merged into one line-0 block afterwards) compares the
values in another order than ours: the original `cmp r0, #2; it ne; cmpne r0, #3; beq X; cmp r0, #4; bne skip`, ours
`cmp r0, #4; ...; cmp r0, #2`.

**Try:** move the case whose value the original tests last to the top of the switch. `lowerWorkItem` (r300080's
`SelectionDAGBuilder.cpp`, "Rearrange the case blocks so that the last one falls through") swaps the cluster whose
block follows the switch block, the first case written, into the last place when the probabilities are equal. In
`CProjectileInfo::AddProjectile` the `switch (pEntProjOwner->GetType())` had to start with `case ENTITY_TYPE_OBJECT`
(VEHICLE first put VEHICLE's compare last). A switch, not an `||` chain, because the original has a single inlined
`GetType`, every compare on the `switch` line's column and the bodies merged into line 0; the `||` chain folds into
a range check (`subs r0, #2; cmp r0, #2; bhi`).
