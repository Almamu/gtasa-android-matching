# Recomputed plane distance sets vector-add order

Family: 4.6

**Symptom:** A vector clipping routine matches except for the operands of six
floating-point additions. Reusing an earlier plane-distance local makes
Reassociate put the scaled direction before the vector's freshly loaded components.

**Try:** Check the line-table columns of the clipping parameter expression.
`CPedGeometryAnalyser::GetIsLineOfSightClear` matched with
`-(DotProduct(v1, normals[i]) + ds[i]) / fDot` in both branches instead of
`-f1 / fDot`. The repeated loads make the scaled direction rank after `v1` during
Reassociate; GVN removes the repeated calculation later. The original's unary minus
and division are 36 columns apart, supporting the longer expression. Fresh loads
in the same block can work: arithmetic ranks are not universally capped at the
block's base rank.
