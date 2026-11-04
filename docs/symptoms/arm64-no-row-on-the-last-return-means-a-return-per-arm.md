# arm64: no line-table row on the last `return` means a `return` in each arm

Family: 4.11

**Symptom:** every instruction lines up but the register allocation differs from the first `mov`, and the function is
a size or two off through spill code alone (a stack parameter or `x2`/`x3` in another register, a reload where the
original has a `mov`). Sweeps of branch weights get nowhere, and `tools/idiff.py -m` finds nothing missing. At the end
of the function, `tools/lines.py --cols` shows the original's `return`'s compare carrying on the previous `file:0`
row with no row of its own, where ours has one at the `return`'s line.

**Try:** a separate `return` in each arm (`if (a) {...; return ret;} else if (b) {...; return x < 1.0f;} else if (c)
{...; return x < 1.0f;} else {...} return x < 1.0f;`). SimplifyCFG sinks the copies into one block with line 0, so the
code is the same, but the return block's phi and the sinking leave different frequencies and live ranges, and greedy's
region split picks other registers. armv7 matched either way. `CWorld::ProcessLineOfSight` (#1861): ours picked `x20`
for `refEntityPtr` at 169.08 against `x27`'s 169.58 (`-debug-only=regalloc`, `total =`), the original `x27`.
