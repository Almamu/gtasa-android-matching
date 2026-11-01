# Parameter kept in a register means a use of the merged local

Family: 4.9

**Symptom:** after an `if`/`else` that assigns a local from one of two parameters (`StartCoorsX = X1` or `X2`), the
original spills the first parameter at entry and later reloads the merged slot, where ours keeps the parameter in a
callee-saved register: every register after it shifts.

**Try:** a later use reads the parameter where the original reads the merged local. In
`CWaterLevel::RenderHighDetailWaterTriangle_OneLayer` the base texture coordinates are `StartCoorsX * 0.08f` and
`StartCoorsY * 0.08f`, not `X1`/`Y1` (a logic fix: the original starts the texture at the corner it starts from).
The DWARF's location list of `StartCoorsX` starting at the function's entry (`R0`) also showed it is initialised at
its declaration (`int32 StartCoorsX = X1, StartCoorsY;`).
