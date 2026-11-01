# A "register allocation only" near miss hides a missing operation

Family: 4.11

**Symptom:** a long straight-line function is a few bytes off and the difference reads as register allocation: a
constant kept in a callee-saved register in one build and rematerialised in the other, two float constants swapped
between `s18` and `s20`. Ours also has an extra `vmul` here and there that idiff shows as a one-sided line among the
register differences, easy to miss.

**Try:** count each call's operations in the original's line table (`tools/lines.py --cols`): every binary operator
has its own row (line and column). In `CAEWeatherAudioEntity::AddAudioEvent` the left thunder sounds' frequency had
two `*` rows (`0.4f *` and `* 0.8909f`) and the right ones a single one, so the right ones are `0.4f *
gfThunderFrequencyVariations[...]` with no `0.8909f`. The draft multiplied all four: the extra multiplies lengthened
`0.8909f`'s live range and set the allocation off. Without them, the function matches (a real logic fix). The
`-debug-only=regalloc` trace had shown the symptom only (two local ranges of equal weight and size, the lower vreg
number winning `r8`).
