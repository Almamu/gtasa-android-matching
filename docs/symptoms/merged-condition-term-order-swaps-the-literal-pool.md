# Merged condition's term order swaps the literal pool

Family: 4.1

**Symptom:** a unit that funcdiff calls fully matching relinks with 4 bytes different: two GOT words swapped in one
function's literal pool. The two globals are loaded for one `&&` of two negated flags, which SimplifyCFG merges into a
single `orr` and test, so the code is identical either way.

**Try:** the other term order; the line table's columns give it (`ms_disableStreaming` at column 6 and the `&&` at
column 26 of `if (!ms_disableStreaming && !CRenderer::IsLoadingPriority())` in `CStreaming::Update`). Only `make`
shows this: funcdiff ignores the bytes the linker fills in.
