# Switch cases that fill the same locals don't share tails, a few bytes too long

Family: 4.9

**Symptom:** a `switch` sets the same uninitialised locals in every case and a call after it uses them. The
original merges the cases' last instructions (a constant into `r0`, a copy into `r2` or `r3`) into tails that two
cases share, and keeps the value it passes on the stack in `r0`. Ours puts that value in a callee-saved register,
duplicates the tails and is 4 to 8 bytes longer, with other registers through the rest of the function. No order
of each case's statements changes it.

**Try:** permute the order of the locals' declaration (one line in the DWARF, so any order is the source's). The
order sets the `phi`s' order in the block after the switch, and with it which one the allocator gives `r0`.
`Interior_c::FurnishBedroom` (`src/Code/Interiors/InteriorBedroom.cpp`) matched with
`int32 infoType, infoPosX, infoPosY, infoDir;` in both of its switches, out of 576 orders tried (a script of 24×24
compiles). To see whether the order is the cause before searching the source, reorder the `phi`s in the IR
(`-S -emit-llvm`, rename the function's numbered values to named ones so they can move, compile back with
`tools/cc.sh --c`).
