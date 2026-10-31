# A function's place in the object follows its first reference

Family: 4.10

**Symptom:** every function of a unit matches with `tools/funcdiff.py`, but `make` isn't identical: one function
sits earlier in the unit's `.text` than in the original (here right after the destructor), so the deleting
destructor's `bl` to the base destructor resolves inside the object instead of through the PLT (`blx`), and every
later address moves.

**Try:** the module's function order is the order in which functions are first *referenced*, not defined. The
destructor called `Stop(true)` directly, which declared the out-of-line `Stop(bool)` while the destructor was
being emitted; calling the inline virtual `Stop()` (whose body is `Stop(true)`) gives the same code and leaves
`Stop(bool)` at its definition (`CAEStreamingChannel::~CAEStreamingChannel`). Compare the order of the unit's
`FUNC` symbols with the piece's (`readelf -sW build/split/obj/.../X.o`).
