# arm64: a compare before a `sinf` means an `if`/`else`, not a ternary

Family: 4.2

**Symptom:** a statement looks like `x += Sin(a) * (c ? k1 : k2)` (armv7 can even match it), but on arm64 the compare and
its `cset` sit before `bl sinf`, the two constants come from a `.rodata` pair, and the size is right only by accident
of the allocation: a value stays in a callee-saved register for the `cset`, the rest of the function reallocates and
a whole block moves. Writing the ternary first gives the compare's place and breaks armv7, where `vmul` swaps operands.
The line table shows the shape: the `Sin` call's `DW_AT_call_line` is one line below the compare's, and the merged
`fmadd`/`str` carry the condition's column, not an operator's.

**Try:** read the condition's column as an `if`: `C3dMarkers::PlaceMarker`'s 3343:9 is `pMarker` after `\t\t\t\tif (`, so
```cpp
if (pMarker->m_roofHeight < 65535.0f)
    vecPosition.z += 0.15f * CMaths::Sin(m_angleDiamond * PI / 180.0f);
else
    vecPosition.z += 0.3f * CMaths::Sin(m_angleDiamond * PI / 180.0f);
```
The code fits SimplifyCFG sinking both arms into the join with a phi of the two constants (inferred, not traced): the call comes after the test and the
multiply keeps `Sin` on the left. Only one inlined `Sin` is left in the DWARF.
