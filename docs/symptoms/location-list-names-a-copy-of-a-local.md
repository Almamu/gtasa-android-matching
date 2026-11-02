# A location list names a copy of a local

Family: 4.11

**Symptom:** a declared local that ours never uses (`dwcmp --loclists`: `ours -`) has a register location in the
original that starts exactly where ours gives another local the same register (often right after a `select` built
from several `if (...) x = 0;` tests), and that other local's last location in the original is a constant (a value
hoisted out of a speculated block). The code matches either way.

**Try:** a copy into the unused local after the tests (`Allowed = ReqNumHelis;`) and the later uses on the copy: the
copy has no code and no row, the `select`'s DBG_VALUE goes to the copy, and the location lists then agree; where the
copy stands can't be told from the DWARF. `CHeli::UpdateHelis` (`Allowed`, decremented in the last loop). Initialisers
that only set constants (`NumRandomHelis = 0`, `bWeHaveAPoliceHeli = false`) moved to the declarations put their
constant locations at the prologue and the DWARF's local order right in the same function.
