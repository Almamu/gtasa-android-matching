# Common tail of an if/else not sunk in an inlined copy

Family: 4.4

**Symptom:** an inline function's two branches end with the same operation (a subtraction and a store to one
member); the original does it once after the branches join, in every copy, but ours repeats it in each branch in
one caller (the out-of-line copy can still match).

**Try:** check the DWARF's declaration lines of the inline's locals: when they're all declared at the top (before
the `if`), declare them there and write the shared step once after the `if`/`else` (`m_ListenerVolume -=
GetHeadroom();`). `CAESound::CalculateVolume` matched that way, and with it the copy inlined into
`CAESoundManager::Service`; the DWARF also lists one inlined `GetHeadroom` against two `GetEmittedVolume`.
