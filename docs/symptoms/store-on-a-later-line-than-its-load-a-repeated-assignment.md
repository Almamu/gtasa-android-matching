# A store on a later line than its load: the assignment was written twice

Family: 4.3

**Symptom:** a run of stores to one object (vertex set-up, a struct being filled) matches instruction for
instruction but its registers and literal pool come out in another order. In the original's line table one field's
global is loaded on its statement's line, but the store of that value sits several lines further on (after the
following statements' stores), with a few lines between that have no code at all.

**Try:** the same assignment a second time on the later line. GVN reuses the first load (which keeps its line) and
DSE removes the first store (the later one, with its line, survives), which moves the store and with it the order
the set-up is scheduled and allocated in. `CSprite2d::DrawCircleAtNearClip`: `RwIm2DVertexSetRecipCameraZ(&maVertices[0],
RecipNearClip)` on line 948 and again on line 953, before the colour (the load stays on 948, the `rhw` store is on
953); the function matched with it (and its locals declared at the top, `float AngleWeAreAt = 0.0f;` as the
DWARF's location list starts with a constant 0).
