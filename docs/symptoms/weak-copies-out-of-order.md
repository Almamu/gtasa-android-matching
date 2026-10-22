**Symptom:** every function of the unit matches and the main `.text` is in the right order, but `make` differs in
`.text` from the first weak (COMDAT) function on: the inline virtuals' copies (destructors, `Clone`, `Serialize`)
come in another class order than the piece's sections (`llvm-readelf -SW` on the piece lists the groups in order).

**Try:** an explicit inline virtual destructor in the class whose copies come too early in the original
(`virtual ~CTaskSimpleRunNamedAnim() {}`, when its siblings' destructors are implicit). The class's vtable is then
used as soon as the header is read, and its inline virtuals are emitted first. With all the siblings' destructors
explicit the order is the classes' header order.

A constructor defined inline in a header can reorder another unit's copies even when that unit never calls it:
defining it marks the class's vtable used. `CTaskSimpleLookAbout`'s inline constructor in `TaskAnims.h` moved
`CTaskSimpleRunAnim`'s copies in `TaskAnims.cpp` (its other macro-made members are still declared out of line
there), so for now it's defined `inline` in `taskallocator.cpp`, its only user. Compare the units that include a
header you changed, not just the one you're working on (`make` names the section and address).
