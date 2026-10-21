**Symptom:** a `switch` of `return constant;` cases becomes one lookup table over the whole range in ours, while
the original builds a table for most of the cases and tests one case value separately afterwards (`mov r0, #-1;
cmp r1, #0xe; moveq r0, #...`).

**Try:** take that case out of the `switch` into an `if` after it, before the default return.
`CTaskComplexPlayHandSignalAnim::GetAnimIdForPed` (`PEDTYPE_GANG8`); its inlined copy in `CreateFirstSubTask`
still gets one table, as in the original.
