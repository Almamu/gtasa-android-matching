# An array initialised with `= {...}` gets an 8-aligned stack slot and no DWARF location

Family: 4.9

**Symptom:** the frame is 8 bytes larger than ours (`sub sp, #0x6c` against `#0x64`) and one stack slot (often one
StackColoring shares between two block-local objects) sits 4 bytes higher, at an 8-aligned offset, with a 4-byte
hole above it; everything else matches. The DWARF lists the local array that lives there with no location
(`[no location]` in `tools/locals.py`, `-` in `tools/dwcmp.py --loclists`), where ours has `sp+N`.

**Try:** initialise the array at its declaration (`RpAtomic *pAtomics[2] = {NULL, NULL};`, or `= {NULL}`, or a
`memset`) instead of element-wise stores (`pAtomics[0] = pAtomics[1] = NULL;`). Clang emits a `memset` for the
initialiser, and ARM's CodeGenPrepare raises the alignment of an alloca of 8 or more bytes passed to a `memset` or
`memcpy` to 8 (`shouldAlignPointerArgs`; why the location goes too is **unconfirmed**). All three spellings give the
same code (`strd r8, r8` either way). `CVehicleModelInfo::PreprocessHierarchy` matched this way (sweep 11).
