# A helper called before its definition moves in the object

Family: 4.10

**Symptom:** every function of a unit matches, but the relink differs in `.text`: a function sits earlier in our
object than in the original (right after the first function that calls it). LLVM keeps a function where it was
first mentioned, so a call before the definition places it there.

**Try:** check the callers' DWARF for an inlined copy of the helper. If there's none, the original wrote the helper's
body out in those callers instead of calling it; write it out too. `CTouchInterface::CreateListTextWidget` and
`CreateShopWidget` (the delete-and-clear of `DeleteWidget`). The same goes for globals: define them in the DWARF's
order (`.data` order follows it).
