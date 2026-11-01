# A local read in one arm only has no DWARF location

Family: 4.11

**Symptom:** a local the code clearly uses (`quadSizeX = RsGlobal.screenWidth`) is `[no location]` in the original's
DWARF, and in the original the global's GOT load carries the assignment's line while the `vldr`/`vcvt` that read it
sit in a loop preheader with no line of their own; in ours the load stays before the branch (one `ldrd`), and a
second loop shares it.

**Try:** the local is only read on one side of a later branch: InstCombine sinks the load into that successor (keeping
its line), LICM hoists the conversion out of the loop (dropping its line), ISel folds the two into a `vldr`, and the
`dbg.value` left above the sunk load is dropped. The other loop reads the global itself (its own load, hoisted with
no line). `CPostEffects::Radiosity`: the non-strip loop uses quadSizeX/Y, the strip loop `RsGlobal.screenWidth/
Height`.
