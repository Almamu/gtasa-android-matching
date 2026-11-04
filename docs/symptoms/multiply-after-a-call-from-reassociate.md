# A local's last multiply runs after a later call: Reassociate rebuilt it at its one user

Family: 4.3

**Symptom:** a local is computed on its own line, but part of the arithmetic (`mul` by the last factor) sits after a
following `bl`, on the user's line and column; the local has no location in the DWARF.

**Try:** (mechanism inferred, not traced) give the local a single kind of use, so that CSE leaves one multiply using it: `offset * 2` in all three
arguments (`(char *)data + offset * 2`, not `data + offset`), with `offset` keeping every factor. Reassociate then
linearises `(a * b) * 2` at the outer multiply, moves the inner one there and drops the local's debug value.
`LoadTask::TryLoadSound`'s `new OALBuffer(...)`: its `new` comes first, so the `mul` lands after `_Znwm`.
