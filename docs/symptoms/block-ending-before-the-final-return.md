# A block that ends before the final return keeps a clamp's own return

Family: 4.11

**Symptom:** a function ending in `if (x > 1.0f) { x = 1.0f; if (d > 0.0f) d = 0.0f; } return true;` if-converts the
inner store in ours (`itt gt`), where the original branches to a block with its own `movs r0, #1; pop` (4 bytes
longer). The function's first local is in a `DW_TAG_lexical_block` covering the whole body but the final return's
instructions (`+0xa..+0x8a +0x90..+0xa8` around the `return true` at `+0x8a`).

**Try:** wrap everything but the final `return` in a bare `{ }` block, as the DWARF's ranges say. The block's end
gives the clamp's store its own path out, so tail duplication copies the return into it before if-conversion.
`CAnimBlendAssociation::UpdateBlend` matched this way and lost its `__builtin_expect` FAKEMATCH.
