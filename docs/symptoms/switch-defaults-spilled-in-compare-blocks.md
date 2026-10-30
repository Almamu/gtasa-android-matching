# Switch defaults spilled in the compare blocks

Family: 4.1

**Symptom:** a switch whose cases set a few locals: ours stores the default values (spills of the merge phis) in
the compare blocks before each `bne`, the original has a separate default block storing them and then branching
to the join. Another path stores one of those spill slots from an unrelated register (`str r0, [sp, #0x28]` right
after `adds r0, #1`), reached through a tail merge.

**Try:** the unrelated store marks a local that is undefined on that path: it is declared without an initialiser
and set in each case and a `default:`. `CRoadBlocks::GenerateRoadBlockPedsForCar` matched with
`eCopType copType;` (not `= COPTYPE_NORMAL`), `copType = COPTYPE_NORMAL;` in `case 599` and in `default:`; that
also moved the gang loop's unrolled blocks to the original's layout.
