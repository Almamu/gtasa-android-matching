# An unused local the DWARF lists changes the registers

Family: 4.9

**Symptom:** a pixel-conversion loop is the same size as the original's, but registers differ throughout (idiff
0.667). The DWARF lists one more local than ours, with no location.

**Try:** declare it, unused, on its DWARF line. `_rwImageSetFromRaster4444` (`imrascnv.cpp`) matched with
`RwUInt32 inPixel; RwUInt32 pixelAs8888;` (lines 508-509; `tools/dwcmp.py` reported `missing:inPixel,pixelAs8888`
against our `pixel`). Its 1555 and 565 siblings have no such local and match without it.
