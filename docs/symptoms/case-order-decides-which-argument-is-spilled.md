# Case order decides which argument is spilled

Family: 4.1

**Symptom:** a function that inlines a long helper in one `switch` case is 4 bytes bigger, and the difference is
only which incoming argument gets a callee-saved register: ours copies one argument (`mov r8, r3`) at the entry
and keeps it there, the original leaves it in `r3` until the case and spills it there (`strd r3, r5, [sp]`), with
a 16-bit `ldr`/`cbz` test later where ours has `cmp.w` and the flag-free `add.w` that follows. The blocks, the
instructions and the line table agree otherwise.

**Try:** reorder the cases of the `switch` (the case labels share one call, so the line table can't show their
order). `OpenGLRasterRenderFunc` in `RWMBR/SDK/driver/mbr/basprigl.cpp` matched with the inner switch's
`rwRASTERTYPECAMERA` case written first, as the outer switch already was. Writing the switch as an `if` chain
also matched; the block placement (camera case first in the outer switch) was already right before.
