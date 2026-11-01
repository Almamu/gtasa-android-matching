# `this` in a high register all through a function: check a condition's logic before the allocator

Family: 4.2

**Symptom:** a 2.5 KB function 48 bytes longer than the original, every `this` access a 32-bit `ldr.w r0, [fp, ...]`
where the original has 16-bit `ldr r0, [r5, ...]`; the first difference is a register copy at the entry.

**Cause:** near the end of `CPed::PositionPedOutOfCollision` (#154) the draft reset the vehicle's speeds under
`if (type == BIKE && bUseNodes)`; the original branches `cmp type, #9; bne reset` and then tests `bUseNodes`, so it
resets them when `type != BIKE || bUseNodes` (line 1189: the `||` at column 60). The wrong condition changed the
live ranges enough that the greedy allocator gave `this` `fp` instead of `r5`; with the condition fixed the function
went from idiff 0.84 to 0.99 at once.

**Try:** before chasing a register difference that runs through a whole function, walk the original's branches at
each test (which way `bne` goes, what the fall-through does) and compare the logic with the draft's.
