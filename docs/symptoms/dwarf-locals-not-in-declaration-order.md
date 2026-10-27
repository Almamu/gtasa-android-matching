# The DWARF lists a scope's locals out of declaration order

**Symptom:** stack locals declared in the order the DWARF lists them (`tools/locals.py`) give a different stack
layout from the original's: the same frame size, but the locals at other offsets.

**Try:** declare them in the order of their declaration *lines*, not the DWARF's listing order. The listing order
isn't the declaration order, but each local's `DW_AT_decl_line` is accurate. In `CCutsceneObject::PreRender`
(`src/Code/Objects/CutsceneObject.cpp`) the source declares `TestCoors`, `TestColPoint`, `TestEntity`,
`ReturnValue` on lines 318–321, and the DWARF lists them as `TestEntity`, `ReturnValue`, `TestColPoint`, `TestCoors`;
`BreakObject_c::Init` (`src/Code/Objects/BreakObject.cpp`) lists `objPos` (985) before `testColPoint` (981) and `testEntity` (982). Where the DWARF records
no declaration lines (inlined copies), follow the same idiom in a matching unit, as `train.cpp`'s
`CTrainNode::GetLightingFromCollision` and `CTrain::IsInTunnel` do (#191, #544).
