# An Int16 tested against a set of constants is loaded `ldrh`, ours `ldrsh`

Family: 4.7

**Symptom:** a jump table over an `Int16` member (`subs #base; cmp; tbb`) matches except for the load: the original
reads the member with `ldrh`, ours with `ldrsh.w`. The DWARF says the member is signed.

**Try:** write the tests as a chain of `==` compares joined with `||` instead of a `switch`. LLVM folds the chain into
a switch on the 16-bit value itself, which it can load zero-extended; a C++ `switch` promotes the value to `int` first,
so it needs the sign extension. `CControllerConfigManager::AffectControllerStateOn_ButtonDown`'s first-person camera
test (`TheCamera.Cams[TheCamera.ActiveCam].Mode == 7 || ... == 51`) matched this way.
