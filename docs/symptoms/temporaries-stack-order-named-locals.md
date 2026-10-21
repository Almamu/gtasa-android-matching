**Symptom:** a function matches but for the stack offsets of its temporaries (the `CVector` arguments and results of
`*pMat * CVector(...)` calls swap places), or the operand registers that follow from them.

**Try:** declare the locals the DWARF lists, with its names and in its order, at the top of the function
(`CVector aCornerCoors[4]; float aCornerDist[4]; float NearestDist; Int32 NearestPoint; Int32 C;` in
`CFormation::FindCoverPointsBehindBox`), and use them as the DWARF's line table suggests (here a running minimum
in `NearestDist`). The order the frame gets its objects in follows the declarations.
