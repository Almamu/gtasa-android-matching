# arm64: weak vtables and their inline virtuals in the wrong order, every function matching

Family: 4.4

**Symptom:** every function of the unit that the original keeps there matches, the sizes add up, yet the unit doesn't
link alone on arm64: COMDAT functions sit at other addresses inside the unit and a `.data.rel.ro` table moves (the
first byte that differs is an `add` after an `adrp` in a function funcdiff calls equal). `PedGroup.o` had the allocators'
`GetType`s before `CEventCreatePartnerTask`'s and `CEventPlayerCommandToGroupAttack`'s `D0`, `GetEventType`..., and the
same order in `.data.rel.ro`. armv7 can't show it: those two vtables are strong in `Events.o` there.

**Try:** the order in which the classes' headers are parsed. Moving the variables or adding an early use in the `.cpp`
changed nothing; dropping the allocators' in-class constructors in a scratch header gave the original's order, so the
position comes from the in-class constructor (**unconfirmed:** no clang sources were read for this). The fix was to
parse the two event classes first: `Events.h` includes `PedGroup.h` at its end, and `PedGroup.cpp` includes `Events.h`
first. To find such a case, relink the unit alone and diff the function addresses against the original's; funcdiff
won't show it. funcdiff's differing COMDATs at addresses outside the unit's ranges in `config/units-arm64.csv` are
someone else's copy and don't matter.
