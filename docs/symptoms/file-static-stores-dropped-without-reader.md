**Symptom:** a draft function that fills a file-static array (`static RwIm2DVertex pe_vertex[4]`,
`static Int32 hpX[180]`) is far shorter than the original: all its stores to the array are gone.

**Try:** nothing in the function itself; the stores are dead because no function of the unit that reads the array is
drafted yet, so clang drops them. They come back once a reader exists (`CPostEffects::SetupBackBufferVertex` matched
once `ColourFilter` used `pe_vertex`, `HeatHazeFXInit` once `HeatHazeFX` read `hpX`/`hpY`/`hpS`). Draft a reader, even
a rough one, before working on the writer.
