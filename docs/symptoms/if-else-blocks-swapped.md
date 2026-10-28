# An if/else's two blocks laid out the other way round

Family: 4.2

**Symptom:** the same instructions, but the original branches `beq` over the `then` block to an `else` block placed
after it (with a `b` back), where ours has `bne` and the other block first; the function is the same size.

**Try:** swap the condition and the blocks. `CPathFind::FindNodeClosestToCoorsFavourDirection` normalises a direction
twice with `if (Length != 0.0f) { x /= Length; y /= Length; } else { x = 1.0f; }`; written `== 0.0f` with the
assignment first, both copies came out with the blocks the other way round. Related: a ternary as a call argument
(`RequestPathRegion(r, a ? 4 : 8)`) gave `it ne` where the original's `ite eq` came from an `if`/`else` of two calls
(`CPathFind::UpdateStreaming`).
