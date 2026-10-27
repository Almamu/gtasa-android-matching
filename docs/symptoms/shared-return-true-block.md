**Symptom:** a function with several early `return true`s and a final test matches in size, but the original
branches every early exit to one shared `movs r0, #1` block. The final test is `bne` to that block, then
`movs r0, #0`. Ours duplicates the epilogue or selects with `it ne; movne r0, #1`.

**Try:** one `return true` at the end, with the early exits as nested `if`s that only `return false` inside:
`if (!forceCreation) { if (sphere) { ...; if (!IsCollision(...)) return false; } } return true;`
(`FxManager_c::ShouldCreate`). Rewriting the final test as `!`, `!= 0` or a ternary doesn't help.

The same goes for a final bit test after an early `return true`: the original's `if (race == 0) return true;` then
`lsls`/`bne` to the shared block came from `if (PedRace != 0 && !(mask & (1 << (PedRace - 1)))) return false;
return true;` (`CPopCycle::PedIsAcceptableInCurrentZone`). The positive tests, `||` and returning the bit test
directly all gave `ands`/`movne`.

The negated form works for a whole `||` chain too: `CTaskSimpleDuck::CanPedDuck` ends with five tests (fire type,
weapon type, a weapon-info flag) whose last one is a flag bit. Written as `if (a || b || c || d || flag) return true;
return false;` (or with a ternary) ours returned the bit (`ubfx`) and gave each earlier `return false` its own
conditional `pop`; `if (!(a || b || c || d || flag)) return false; return true;` branched to one shared `movs r0, #0`
block like the original.
