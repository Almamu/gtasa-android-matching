# Identical case bodies keep separate compares

Family: 4.1

**Symptom:** two adjacent case values that do the same thing are compared one by one in the original
(`cmp r0, r1; it ne; cmpne.w r0, #0x2c0`) but come out as a range check in ours (`subw r2, r0, #0x2bf; cmp r2, #2`),
and the switch's pivot (the binary split of the cases) differs from there on.

**Try:** give each case its own copy of the body (`case A: return f(...); case B: return f(...);`) instead of
stacking the labels: SelectionDAG only clusters cases with the same destination, and the copies are merged after
that. `CTaskComplexDestroyCar::CreateNextSubTask` (`TASK_COMPLEX_DRAG_PED_FROM_CAR`/`TASK_COMPLEX_LEAVE_CAR`, and
`TASK_COMPLEX_FALL_AND_GET_UP` apart from the bit-tested group).

**Also:** separate case bodies only survive to SelectionDAG when SimplifyCFG can't fold the empty case blocks into
the switch. When each case only sets a local the join's phi reads (`format = TF_RGBA_4444; break;`), they fold
unless the switch block already reaches the join with another value: write the local initialised at its
declaration and leave out the `default` (the `default: format = TF_RGB_565;` that matches the initialiser gives
the select of a range test back). The two compares come out in the reverse of the source's case order.
`wrapped_glCompressedTexImage2D(RQTexture *&, ...)` (`DXTTextureSwizzler.cpp`): `format`'s location list starts at
const 2 from its block's start, and the UNC switch lists DXT5 then DXT3, to give the original's
`cmp`/`itt ne`/`cmpne` on 0x83f2 then 0x83f3.
