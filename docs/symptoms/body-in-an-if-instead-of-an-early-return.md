# The body in an if instead of an early return

Family: 4.2

**Symptom:** Same code, but ours is smaller (68 bytes in `CHud::DrawCrossHairs`) and blocks are laid out
differently: a cold path (a `CameraMode == 16` vehicle check) sits right after the switch in ours but at the end
in the original. The switch's out-of-range default branches far away in ours.

**Try:** Check the DWARF for a lexical block around the locals that follow the test. In `DrawCrossHairs`,
`fCenterX` and `fCenterY` are inside one, so the rest of the function is the body of
`if (bOrig1stPersonMode || bExtraCrossHairMode || CTheScripts::bDrawCrossHair != SCRIPT_CROSSHAIR_OFF) { ... }`,
not after `if (!a && !b && !c) return;`. The columns of the `||` operators confirm the operand order. In the same
function, a bool declared on one line and set on another (`bool bExtraCrossHairMode = false;` then
`if (...) bExtraCrossHairMode = true;`, two different declaration and statement lines) had to be written that way,
not as `bool b = a || c;`.

A smaller case: in `COcclusion::AddOne` ours was 4 bytes short because the original has two `pop` blocks, one at the
end of the `!bInterior` path and one shared by every early return; ours had one. Writing both capacity checks as
`if (NumOccludersOnMap < 1000) { ... }` and `if (NumInteriorOccludersOnMap < 40) { ... }` instead of
`if (... >= 1000) return;` gave the second `pop` (only both together did).
