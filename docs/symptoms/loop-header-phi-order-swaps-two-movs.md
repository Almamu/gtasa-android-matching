# Two `movs rX, #0` swapped before a loop: the rotated header's phi order

Family: 4.5

**Symptom:** a function matches but for two adjacent constant moves before a loop (`movs r5, #0; movs r0, #0` in
the original, the other order in ours): the incoming values of the loop counter and a flag tested at the top of the
body (`for (int32 i = 0; ...) { if (bOK) break; ... }`).

**Try:** check the phi order in the optimised IR's loop header: the copies follow it. Swapping the two phis by hand
(`-S -emit-llvm`, edit, `tools/cc.sh --c f.ll f.o -Xclang -disable-llvm-passes`) makes `CCam::Process_DW_BirdyCam`
match. LoopRotate's SSAUpdater creates the rotated header's phis in reverse of the old header's order, which comes from
SROA (the counter's phi first in ours, although the flag is declared first, as the DWARF says). No source shape
found yet: `bOK == true`, a split declaration, `++i`, `if (!bOK) {...} else break;` don't change it; `bOK` in the
`for` condition or the counter declared outside the loop change the code.
