# An inlined setter's call line orders it among bitfield stores

Family: 4.3

**Symptom:** same size, one scratch register differs (`movw r2`/`r3` for a bitfield mask) and a vtable load is
scheduled one instruction earlier, in a block of flag stores followed by a setter call
(`CObject::ProcessControl`'s explosion block).

**Try:** the setter left no line of its own in the line table (its code is the header's), but its inlined
subroutine's `DW_AT_call_line` (`llvm-dwarfdump --name=MANGLED --show-children`) says where the call stands:
`SetMoveSpeed(0, 0, 0)` was line 701, before `m_nPhysicalFlags.bIgnoresExplosions = true;` at 702, and that
order matched (the permuter found it too).

Also `CPhysical::RemoveAndAdd`: the DWARF's inlined `SetSectorPtr` (line 384) comes before `SetListPtr` (385);
swapping the two calls matched it, a 32-byte difference that looked like register allocation.
