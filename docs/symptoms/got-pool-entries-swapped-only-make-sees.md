# Two GOT literal pool entries swapped where funcdiff says the function matches

Family: 4.10

**Symptom:** every function of a unit matches by `tools/funcdiff.py` (which ignores relocated bytes), but `make`
differs in a few bytes of `.text`: two words of a literal pool are swapped, and `tools/anno.py --obj` shows the same
instructions loading the other globals' GOT offsets.

**Try:** the order of two calls to inlined setters that store to different globals (the pool entries follow the
order their loads are created in). `CPad::Initialise` (Pad.cpp) called `SetDebugCamPC(false)` before
`SetMapPadOneToPadTwo(false)`; `tools/locals.py` gives the inlined calls' lines (166 for `SetMapPadOneToPadTwo`,
167 for `SetDebugCamPC`), and the other order is identical. When a unit moves to `src/`, check the swapped words'
targets with `tools/anno.py MANGLED --obj our.o`.
