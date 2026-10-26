**Symptom:** a test or argument reloads a local from the stack (`ldrb r2, [sp, #9]`, `ldrb r1, [sp, #4]`) where the
original uses a register it already holds, or the other way round. The local's address was passed to a stream read, so
it escaped; the value the original uses is one it just stored into a struct member.

**Try:** use the member the value was copied into, not the escaped local: `RwStreamRead(stream,
multiTexture->coordMap, multiTexture->numTextures)` rather than `header.numTextures` (`MultiTextureStreamRead`), and
`pHierarchy->flags & rpHANIMHIERARCHYNOMATRICES` rather than `flags` (`HAnimRead`). Where the original reloads, the
source used the local (`if (header.numTextures)` in the same function).
