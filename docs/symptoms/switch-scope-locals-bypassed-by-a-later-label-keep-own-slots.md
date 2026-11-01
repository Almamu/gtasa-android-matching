# A switch's frame is smaller than the original's: the last case's locals need a label after them

Family: 4.9

**Symptom:** a function with a big `switch` whose cases declare locals has a smaller frame than the original
(`sub sp` and every stack offset above some point shifted by a constant), and `tools/dwcmp.py --frame` shows the last
case's locals at their own offsets in the original but sharing slots with other cases' locals in ours. The DWARF
puts those locals in the switch's own scope (declared after a `case` label without braces), as the draft has them.

**Try:** another label after them (`default: break;`, or an empty case). Clang gives no lifetime markers to a
variable whose declaration a jump can bypass (`VarBypassDetector`, `CGDecl.cpp`), so stack colouring can't share
its slot; the locals of the switch's last case are bypassed by no later label, so they get markers and are coloured
into other cases' slots. `CFileLoader::Load2dEffect` (#137): the escalator case's nine `Crs*` floats and `GoingUp`
(declared at the switch's scope, lines 2165-2166) took the original's slots, and the frame grew by 0x28 bytes, with
a `default: break;` after the case. An empty label for one of the values the jump table sends to the end, placed
before the trigger-point case, then moved the escalator into its slot in the case list and gave the original's
literal pool order (`case-label-to-default-reorders-literal-pool.md`).
