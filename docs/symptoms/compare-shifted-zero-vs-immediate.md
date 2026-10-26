**Symptom:** the original tests a value's high half as `cmp.w rZ, rX, lsr #16` against a zeroed register (and still
extracts bits with `ubfx` in the other branch), where ours tests `cmp.w rX, #0x10000` or shifts once with `lsrs` and
masks with `and`. One test leads into two blocks that each store both outputs.

**Try:** an if/else on the mask with the zero case first, each branch assigning every output:
`if (!(id & 0xffff0000)) { old format } else { new format }` (`_rwStreamReadChunkHeader`, babinary.cpp). Two ternaries
of RenderWare's `RWLIBRARYIDUNPACK*` macros, `>> 16` as the test, or the new format first each gave one of the other
shapes.
