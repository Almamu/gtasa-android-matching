# A CVector2D built from a CVector's x and y stores in the other order

Family: 4.3

**Symptom:** a function of the right size where only two adjacent stores (a `CVector2D`'s `.y` and `.x`) are in the
other order.

**Try:** when the DWARF lists `CVector2D::operator=(const CVector &)` inlined at that line (`tools/locals.py`),
assign the `CVector` directly (`vec2d = vec3d;`) instead of `vec2d = CVector2D(vec3d.x, vec3d.y);`. That alone made
`CPad::GetFreeAimAssistance` match.
