# A vector kept in memory because a later call takes its address

Family: 4.9

**Symptom:** a local `CVector` the original keeps on the stack (a struct copy from it is a 12-byte `vldr d16`/`ldr`
copy, its fields stored right after they're computed) where ours keeps it in registers, while another vector of
the function is the other way round (ours copies it in with a memcpy the original doesn't have); both share one
stack slot in the original.

**Try:** find which variable's address the later call really takes. The line table's columns show the assignments'
variable: in `CWeather::AddRain`, the rows of the last block's `+=` statements (column 11 at four tabs) fit
`Pos.x +=`, not `RoughPos.x +=`, so the block copies `Pos = RoughPos;`, adds to `Pos` and passes `&Pos` to
`AddParticle` (as `AddSandStormParticles` does). With that, `Pos`'s address escapes (so SROA leaves it in memory
for the splash loop) and `RoughPos` is promoted: 1664 bytes (idiff 0.80) to the original's 1660 (0.98).
