**Symptom:** `make` differs in `.dynsym`/`.symtab` sizes after a unit builds from source, and `llvm-nm` shows the
piece defining weak (`W`/`V`) copies of another class's virtuals and vtable that ours doesn't (`setpieces.o`: the
`CTaskComplexBeCop` vtable, its destructor, `Clone` and `GetTaskType`, `CTaskComplexWanderCop`'s D2).

**Try:** the class has no out-of-line key function in the original: every unit that constructs it emits the
vtable and its inline virtuals. Make the virtuals (and the constructor, if the DWARF puts it in the header)
inline, with the bodies from the piece's weak copies (`llvm-objdump -d` on the piece). Compare the unit with
`funcdiff`, which then counts the weak copies too.
