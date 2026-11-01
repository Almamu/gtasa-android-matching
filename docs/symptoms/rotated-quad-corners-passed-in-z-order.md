# sinf/cosf calls of an unrolled loop come out in another order: check the order the results are passed on

Family: 4.4

**Symptom:** a fully unrolled loop computes four rotated corners with `CMaths::Cos`/`Sin` (readnone `cosf`/`sinf`
with `-fno-math-errno`); the instructions are the same but the calls come out in another order (the original's cos3,
sin3, sin0, cos2, sin2, cos1, sin1, cos0 against ours cos0, sin0, cos1, sin1, sin2, cos3, sin3, cos2) and the
registers differ throughout. Statement order, operand order and spacing inside the loop change nothing.

**Cause:** readnone calls aren't chained in the SelectionDAG, so the pre-RA list scheduler (bottom-up) orders them
from their users: the call that consumes the corners decides it. Map each argument of the final call back to its
corner (which `vadd` of the base angle and which constant feeds it): the original passes them in another order.

**Try:** `CRadar::DrawRotatingRadarSprite` (#59): the quad goes to `CSprite2d::Draw` in Z order,
`Draw(verts[3], verts[2], verts[0], verts[1])` (top-left, top-right, bottom-left, bottom-right of the rotated
square), not 0, 1, 2, 3: a logic fix, the sprite was drawn with crossed corners.
