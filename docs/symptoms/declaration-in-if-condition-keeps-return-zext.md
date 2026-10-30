# Returned bool zero-extended in every return block

Family: 4.8

**Symptom:** every return of a `bool` function is `movs r0, #c; movs r1, #1; ands r0, r1` (or the constant in the
other register): the return value is a phi the backend zero-extends after tail-duplicating the return block. Ours
returns `movs r0, #0; pop` directly, and the function (and its inlined copies) come out a few bytes shorter.

**Try:** the pointer the function tests declared in the `if` condition, as the DWARF's lexical block around it says:
`if (CWidgetRegionLook *pWidgetRegionLook = (CWidgetRegionLook *)CTouchInterface::GetWidget(...)) { ... } return
false;` instead of `CWidget *pLook = ...; if (!pLook) return false;` (`IsPinchZooming`, and its inlined copies in
`CPad::SniperZoomIn/Out`). The local's declaration line sits on the `if` line in the line table.
