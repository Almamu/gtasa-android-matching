# A unit's strings in .rodata in another order while every function matches: functions out of source order

Family: 4.10

**Symptom:** a unit moved to `src/` matches function by function, but `make` differs in `.rodata` (a run of the
unit's strings shifted) and in the literal pools that point at them. The original's functions are laid out in an
order that isn't their DWARF line order.

**Try:** define the functions in the order of their DWARF lines (`tools/locals.py` prints each function's line), not
in `.text` order. Clang places each function where it is first referenced (a forward declaration or a call in an
earlier function), but emits a body's string literals when it compiles that body, in definition order.
`CObjectData::Initialise` (line 3431) is laid out after `MatchAllModelStrings` (3632) because `LoadLevel` calls it
later, but its sscanf format precedes `MatchAllModelStrings`' names (#137).
