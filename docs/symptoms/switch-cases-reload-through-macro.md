# Each case of a switch reloads a pointer the switch already loaded

Family: 4.1

**Symptom:** the original loads a pointer once to compute the switch index (`ldr r2, [r0, r1]; cbz r2; ldr r2, [r2,
#0x30]; ... tbb`) and loads it again at the start of every case (`ldr r3, [r0, r1]`); ours loads it once and keeps
it in a register for the cases, a few bytes shorter.

**Try:** in each case, read the data through the accessor macro again instead of the local the switch used:
`&(*MATFXMATERIALGETDATA(instanceData->material))->data[rpSECONDPASS].data.bumpMap` rather than
`&matfxData->data[...]` (`_rpMatFXOpenGLAllInOneRenderCB`, effectPipesMBR.cpp). The local stays for the effect type,
as the DWARF has it; RenderWare's per-effect `...GETDATA` macros do the same re-read.
