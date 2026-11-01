# An inlined call's line below its local's declaration

Family: 4.4

**Symptom:** a readnone call (`powf` from `CMaths::Pow`) runs before a branch in ours and only on one side of it in
the original, and JumpThreading duplicates the block holding it into a threaded path in ours where the original
shares one copy.

**Try:** compare the local's declaration line with the inlined call's call line (`tools/locals.py`): in
`CBike::ProcessRiderAnims` `fLeanFwdRate_Timed` is declared at 5775 and its `CMaths::Pow` is inlined at 5777, so the
local is declared first and assigned inside `if (bIsPlayer)`. With the call in the `if`, ProcessRiderAnims went from
0.72 to 0.96 (and matched after two condition orders and a reset from the columns).
