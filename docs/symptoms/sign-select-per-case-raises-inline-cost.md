# A helper the original never inlines, written with `?:` per case

Family: 4.4

**Symptom:** a small helper is inlined into its callers in ours, but the original keeps it out of line (and its own
code is a few bytes longer, with the cases laid out in another order). Marking it `noinline` only hides it.

**Try:** read the helper's DWARF before anything else (`llvm-dwarfdump --name=X --show-children`; `tools/locals.py`
may print "no DWARF" for a function without parameters it can parse). The inlined-subroutine list and the call
lines give the statements. `CalculateColPointInsideBox` (`Collision.cpp`) listed `SetNormal` at five call lines and
`operator/` on the box centre: each normal case was an `if (d > 0.0f) SetNormal(CVector(1, 0, 0)); else
SetNormal(CVector(-1, 0, 0));` followed by its own `SetDepth`, and the centre `(max + min) / 2.0f`. Our draft had a
`?:` inside one `SetNormal(x, y, z)` per case. The `if`/`else` form matched byte for byte and costs more, so the
inliner leaves it alone, which also made `ProcessSphereBox` match without the FAKEMATCH.
