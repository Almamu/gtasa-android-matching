**Symptom:** a minimum or maximum of three values: the original picks between the first two by address (`cmp`;
`it lt; movlt r0, r4`, then one load through the chosen pointer) and takes the third with `vmin.f32`/`vmax.f32`.
Ours does both with `vmin`/`vmax`, or both by address.

**Try:** a ternary on the first two inside a value `Min`/`Max`: `CMaths::Min(a.x < b.x ? a.x : b.x, c.x)`
(`ProcSurfaceInfo_c::AddObjects`). A ternary on lvalues compiles to an address select; `CMaths::Min` takes values.
Two nested `CMaths::Min`, two nested ternaries and the `Min` on the inner pair all differ.
