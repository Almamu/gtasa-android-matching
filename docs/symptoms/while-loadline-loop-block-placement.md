# A `for` over `LoadLine` lays its blocks out differently from a `while`

**Symptom:** a file-reading loop has the original's instructions, but some branch bodies are placed before the loop
header in the original and after it in ours (or the other way round), so the whole function is laid out
differently; the line table has the `LoadLine` call on one line at both the top and the bottom of the loop.

**Try:** write the loop as `while ((pLine = CFileLoader::LoadLine(fid)) != NULL)` instead of
`for (pLine = CFileLoader::LoadLine(fid); pLine; pLine = CFileLoader::LoadLine(fid))`, or the other way round: in
`CStreaming::ReadIniFile` (`wip/Code/Core/Init_overlay.cpp`) only the `while` matched, while `CPedStats::LoadPedStats`
and `CWeaponInfo::LoadWeaponData` in the same unit match as `for` loops.
