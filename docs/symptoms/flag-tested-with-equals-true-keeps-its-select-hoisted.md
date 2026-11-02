# A flag tested with `== true` keeps its select out of the loop

Family: 4.8

**Symptom:** in a loop, a flag bit is set only for one iteration of a loop-invariant `bool8` flag (`if (i == 0 &&
bDoFrontSkidSmoke) nWheelParticleFlags |= 4;`). The original computes `flag ? 4 : 0` once before the loop (`movs r1,
#4; cmp; it eq; moveq r1, #0`, kept on the stack) and ORs it in with an `it eq; orreq` on `i == 0`. Ours is 28 bytes
shorter, because both conditions fold into one select of their `and`, which can't be hoisted.

**Try:** compare the flag with `true` (`bDoFrontSkidSmoke == true`; `!= false` gives the same code). For a `bool8`
(an `unsigned char`) that's a `zext` and `icmp eq 1` instead of `icmp ne 0`, and the fold into the `and` doesn't happen.
The hoisted 4/0 select survives, as in the original. An inverted ternary (`!flag ? 0 : 4`) also keeps it but puts the
OR at the wrong line. `CBike::PreRender` (#1046): `nWheelParticleFlags = 0; if (i == 0 && bDoFrontSkidSmoke == true)
nWheelParticleFlags |= 4;` and then `if (bWheelBloody[i]) nWheelParticleFlags |= 1;`, as `CAutomobile::PreRender` writes
it. The `orreq` and the `i == 0` compare are then at the bloody test's condition column. The OR comes from that `if`'s
select, and ARM's ISel combines the earlier select into it, with the OR's location.
