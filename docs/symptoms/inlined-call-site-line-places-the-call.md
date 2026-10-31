# An inlined call's site line says which statement it was in

Family: 4.11

**Symptom:** a value is sunk into a later block, or two adds come out with swapped operands, around a helper
that is inlined (`CMaths::Abs`, `Sqrt`): the draft applies it in a later condition, and the only shape that matches
is a different helper (an inline `DotProduct` for a macro) that the DWARF doesn't have.

**Try:** read the inlined records' call-site lines (`tools/locals.py`), not only the instructions' lines (which
are the helper's header): the call belongs on that line. `Interior_c::IsPtInside` (#451) has its three `Abs`
records on the dot products' declaration lines (315-317), so the source was
`float dotDepth = CMaths::Abs(RwV3dDotProduct(&vec, &m_mat.up));` with plain `dotDepth <= ...` tests; that matches
with the macro for all three.
