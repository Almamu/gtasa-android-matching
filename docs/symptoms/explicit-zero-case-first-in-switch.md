**Symptom:** a small `switch` lowered to a compare chain (or a `tbb` table) lays its case blocks out in another order,
or merges two cases' tails differently, in an unrolled loop's second copy only; the first copy matches.
`MatFXMaterialStreamGetSize` and `MatFXMaterialDataClean` in `rpmatfx.cpp`.

**Try:** an explicit `case rpMATFXEFFECTNULL: break;` as the first case (before the real ones and the `default`).
Reordering the cases, dropping or moving the `default` didn't help.
