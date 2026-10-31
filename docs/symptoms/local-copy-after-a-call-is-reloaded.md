# A local copied after a call: reloaded and duplicated instead of kept in callee-saved registers

Family: 4.9

**Symptom:** after a call (here `w.Normalise()`), ours reloads a vector from the stack and copies it register to
register (`vldr` then `vmov.f32` per component), and the next loop keeps both copies; the original loaded the same
values before the call into callee-saved `s20`-`s24` and the function is 12-16 bytes shorter, with register
differences spread over the rest of the function.

**Try:** move the copy (`v = vPos1;`) before the call. A line table with no row for the copy between the call and the
loop (`w = vPos2 - vPos1;` at 894, `w.Normalise();` at 895, the `for` at 897) is the hint: the copy's loads were
hoisted into an earlier block, which only happens when the copy precedes the call.
`CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox` (4456 -> 4444 bytes).
