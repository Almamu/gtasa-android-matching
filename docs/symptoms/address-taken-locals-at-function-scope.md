# Address-taken locals in an inner block share stack slots

Family: 4.9

**Symptom:** the frame is smaller than the original's (0x90 against 0xd8) and every stack offset differs: ours
reuses the slots of a `CColLine`/`CColSphere`/`CColPoint` declared in an inner `{}` block for the outer locals.

**Try:** declare them at function scope (`CCarCtrl::DragCarToPoint`). Objects whose address escapes keep their
own slots only when their lifetimes overlap the others'.
