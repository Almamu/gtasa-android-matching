# arm64: a vtable weak where armv7's is strong (an inline key function)

Family: 4.4

**Symptom:** armv7 matches, but on arm64 our unit emits a class's vtable strong (`D`, its key function being the
first out-of-line virtual in our `.cpp`) where the arm64 original has it weak (`V`) in every unit that constructs the
class, with its inline virtuals and destructors (`Clone`, `D0`, `GetEventType`) as weak copies there; classes nobody
constructs have no vtable or inline virtuals at all on arm64 (funcdiff's "not in original"). 18 event classes in
`Events.h` (`CEventOnFire`, `CEventEscalator`, `CEventSoundLoud`...).

**Try:** an earlier virtual declared in the class and defined `inline` outside it. The C++ ABI makes the first
non-inline-at-declaration virtual the key function; 32-bit ARM's ABI skips it when it's later defined inline (clang's
`canKeyFunctionBeInline() == false`), AArch64's doesn't, so on arm64 the key function is inline and the vtable is
emitted wherever it's used, while armv7 keeps it with the next out-of-line virtual. The DWARF shows where: a
definition DIE with `DW_AT_specification` and its own `DW_AT_decl_line` (a line other than the declaration's) is a
body outside the class. In `Events.h` every `GetEventPriority` (vtable slot 3) is defined at lines 3532-3612, after
the `eEventPriorityList` enum; moving them there fixed all 18 classes with no armv7 change.
