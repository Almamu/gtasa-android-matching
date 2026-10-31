# A reloaded field becomes the constant it was compared with on one path

Family: 4.2

**Symptom:** after `if (a && x->f == 101) ... else ...`, a later read of `x->f` comes out as a register that one path
sets with `movs rN, #0x65` (the compared constant) where the original reuses the register its test loaded.

**Why:** GVN's load PRE makes the later load a phi of the test's load (available on the paths through the test) and a
new load on the other path; on its next iteration `propagateEquality` sees the true edge of `icmp eq %f, 101` and
rewrites that phi incoming to 101. The original had no phi: its test's load already dominated the later load before
GVN (it was executed on every path), so the later load was simply replaced by it. Seen in
`CCarEnterExit::GetPositionToOpenCarDoor` (#171, `-print-after-all`, compare the dumps after GVN); a non-short-circuit
`a & (x->f == 101)` removes the constant but there the rest of the function still differs.

**Try:** a shape that loads the field on every path before the test (the field read first in the condition, a local
read before the `if`, `&` instead of `&&`), then check the line table: each of those changes the columns.
