# Swapped local names make the DWARF's declaration order look wrong

Family: 4.11

**Symptom:** a function matches only with its locals declared in an order the DWARF contradicts (stack slots shared
with an inlined function's locals, or which s registers two promoted vectors get), and a brute force over the orders
finds many that match but not the DWARF's own.

**Try:** check that each name is on the right variable before reordering anything. `tools/dwcmp.py OBJ -f MANGLED
--frame --loclists --inlined` names the local that owns each stack slot in the original (`frame original sp+0x24
ours - vec`, `original - ours sp+0x24 tempTrans`: the draft gave the slot to the other name), and an inlined
constructor's call line (`tools/locals.py`) is the declaration of the variable it initialises. In AnimBlendUpdate's
non-skinned frame callbacks and their three velocity-extraction functions (#804), `CQuaternion(0, 0, 0, 0)` is
inlined at `tempQuat`'s line and `vec` owns the 12-byte slot: the per-node outputs are `vec`/`quat` (`Update(vec,
quat, ...)`) and the zero-initialised sums `tempTrans`/`tempQuat`, the reverse of the draft. With the names swapped
all five functions match in the DWARF's order, with no reordering left (12/12 in the unit, frame and location lists
equal).
