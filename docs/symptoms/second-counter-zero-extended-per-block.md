# A narrow counter zero-extended again in each block

Family: 4.5

**Symptom:** a `uint8` loop counter. The original zero-extends it at some uses, in their own blocks (`uxtb rN, fp`
next to an `smlabb`/`smulbb` for a multiply), and uses the widened copy (the `uxtb` done in the latch) only at
others (stores, a table index). Ours uses the widened copy everywhere: a plain `mul` and no `uxtb` in the body.
Loop rotation turns the header's `zext` into an `i32` phi, so any use CSE'd with it before rotation gets the
phi; `smlabb` also needs the zero-extension in the same block.

**Try:** a second `uint8` counter that steps with the first. Look for an unused-looking local of the counter's type
whose DWARF has `DW_AT_const_value (0)` just like the counter's. IndVars merges the two counters after rotation,
and the second one's uses keep their own `zext`s. `CMenuManager::DrawControllerSetupScreen` matched with
`uint8 ypos = 0;`, `ypos * NewLineSize` in the row-Y expressions, `if (ypos != ListSelection)` and `ypos++` at the
end of the body. `i` stays in the stores and the table index. The line table agreed: the `uxtb` before the
`!= ListSelection` compare has the column of a 4-character name, with `ListSelection` 8 columns on. To check a
guess like this, edit the IR (`-S -emit-llvm`, give the uses a fresh `zext i8` in their block, then `tools/cc.sh
--c f.ll f.o -Xclang -disable-llvm-passes`): the size matched before any source did.
