# A live pointer's register zeroed in an error path

Family: 4.2

**Symptom:** an error path (`RWERROR`) zeroes the register that holds a parameter (`mov.w sl, #0`, used for the
error struct's zero field) and then joins code that still dereferences and returns that register; ours keeps the
parameter and spills another pointer instead, a few bytes longer.

**Try:** the source sets the parameter to NULL on the failure and carries on: `if (!ImageConvertDepth(destImage,
sourceImage)) { destImage = NULL; }` before `destImage->flags &= ...; return destImage;` (`RwImageCopy`,
`src/RWMBR/SDK/src/baimage.cpp`; the original really writes through NULL there). The helper's `result` local was
DWARF `const 0` only: `RwBool result = FALSE;`, `return result;` in the error case and `return TRUE;` at the end.
