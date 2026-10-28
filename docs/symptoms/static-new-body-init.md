# Function statics as .body and .init symbols

Family: 4.10

**Symptom:** the original addresses local symbols named `_ZZ...E5xCoor.body` (an array) and `_ZZ...E5xCoor.init` (a
flag byte) for a function-static pointer, and has no call to `operator new` for it.

**Try:** a static pointer allocated once, `static RwInt32 *xCoor = NULL; ... if (xCoor == NULL) { xCoor = new
RwInt32[128]; ... }`: clang's GlobalOpt turns the single allocation into a static array (`.body`) and, only for the
pointer compared with `NULL`, a flag (`.init`). Initialise the arrays with a loop of element stores; a loop turns into
`__aeabi_memclr8`/`memset8` calls, and a `RwUInt8` element store keeps the `vcvt.u32.f32` that a `memset` argument
wouldn't (`CWeather::RenderRainStreaks`).
