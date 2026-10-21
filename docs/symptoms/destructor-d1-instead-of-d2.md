**Symptom:** the build differs only in the dynamic symbols: one more entry, a complete-object destructor (`...D1Ev`)
the original never references. Usually from a static object's destructor registered with `__cxa_atexit`: the original
passes the base-object destructor (`D2`).

**Try:** make the destructor inline in the header, with its body (`~CPtrListDoubleLink() { Flush(); }`). clang
references `D2` for an inline destructor and `D1` for one that is only declared. Check that some object of the
original defines the destructor as a weak symbol (`llvm-nm -D`), which is what an inline one leaves.
