# `cmp #0; beq` instead of `cbz` around a debug value

Family: 4.2

**Symptom:** The original tests a pointer with `cmp rN, #0; beq` where ours has `cbz rN` (2 bytes shorter), with
everything else the same: `CTaskComplexSeekEntity<T>::CreateNextSubTask`'s STAND_STILL case
(`pPed->m_pAttachToEntity`) and `ControlSubTask`'s last `m_pEntity` test, in every instance.

**Try:** The reverse of `nested-inline-getter-blocks-cbz.md`: the original probably calls an inline (or a nested
one) there that ours lacks. Clang 5 doesn't fold a compare and branch into `cbz` when a `DBG_VALUE` sits between them (visible in our own
`-S` output elsewhere: `cmp r0, #0 / @DEBUG_VALUE: ... / beq`). An inlined callee's parameter whose `dbg.value` comes
before its first use in the block is emitted just before the block's terminator. So the original's block probably
carried an inline's prologue debug values (the original's DWARF has `iSubTaskType` of the inlined `CreateSubTask`
copies with no location where ours has `DW_AT_const_value`). Unsolved: swapped branches, `?:`, early returns,
fallthroughs, `default` cases and extra locals all kept `cbz`. Compare the inlined subroutines' variable locations
(`llvm-dwarfdump`) of ours and the original's to find which statement shape leaves the debug value there.

**Mechanism (from MIR dumps):** a `dbg.value` whose value isn't available yet in its block (an argument not yet used
there) is "dangling" and gets resolved in whichever block next uses the value, in instruction-selection order
(reverse post-order: a switch's successors visited in reverse, else-branches before then-branches). Resolved in a
later block, it's emitted just before that block's terminator, the only way one lands between `cmp` and `b<cc>`. A
dangling `null` resolved at a compare against an immediate is dropped and never blocks `cbz`. So look for a source
difference that leaves a pending `dbg.value` of the tested block's operand (`pPed`, `this`) from the block selected
just before it. Unrelated, also from `CreateNextSubTask`: two removed no-op cases before `TASK_SIMPLE_TIRED`
reproduced the original's location lists exactly (SimplifyCFG's `removeCase` reorders the switch), but not the bytes.
