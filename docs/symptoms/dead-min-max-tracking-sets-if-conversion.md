# A loader's "end" test if-converted differently: dead min/max tracking of the loaders' return values

Family: 4.11

**Symptom:** a `LoadLine` loop with a `switch(status)` of loader calls, same size as the original, where the
`*pLine == 'e' && *(pLine+1) == 'n' && *(pLine+2) == 'd'` test is if-converted the other way (the original compares
`pLine[0]` and `pLine[1]` in one it-block and `pLine[2]` after it; ours `pLine[0]` alone, then the other two). The
DWARF lists locals that are constants (`index` -1, `minIndex` 0x7ffffff, `maxIndex` -1) and the loader calls that
return a model index sit 8 columns right of their statement's start (`index = `), the ones returning nothing don't.

**Try:** give the locals their dead uses back: `index = -1;` before the switch, `index = LoadObject(pLine);` in
the cases, and after the switch `if (index > maxIndex) maxIndex = index; if (index < minIndex) minIndex = index;`.
Nothing reads the minimum and maximum, so the code goes away, but the phis it adds to the loop live long enough to
change the CFG passes' decisions. Where `index = -1` stands sets its place in the DWARF's listing (the original has it
last, after `pathId`: it isn't initialised on its declaration). `CFileLoader::LoadObjectTypes` (#137); the
`ReloadPaths` copy of the same loop (no `index` in its DWARF) still misses something dead of the same kind.
