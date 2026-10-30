# Switch tested in reverse when one case falls into the next

Family: 4.1

**Symptom:** a compare chain on one line tests `cmp #8; beq`, `cmp #7; beq`, `cmp #6; bne default`, and the 6 block
follows. Ours, a `switch` whose case 7 falls through into case 8, tests 6, 7, 8 and puts a block that only loads
case 8's operands right after the chain. No case order or `default` changes it. With a fallthrough, GVN's load PRE
splits the switch-to-case-8 edge, and the new block lands right after the switch block. The lowering keeps the case
whose block comes next for last (`NextMBB`).

**Try:** separate `if (type == 6) {..} if (type == 7) {..} if (type == 8) {..}`, where type 7's block sets the type to
8 instead of falling through. SimplifyCFG and jump threading build the same switch and the same shared code without
the split edge. `CCheckpoints::Update` (`specialfx.cpp`).
