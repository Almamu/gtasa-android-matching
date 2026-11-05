# arm64: two-instruction return blocks show separate case returns

Family: 4.1

**Symptom:** a `switch` returning float constants: armv7 matches, arm64 is longer in the original, with the same
`fmov s0, #15; ret` block three times (each reached by one jump-table entry and one compare), where ours shares one
block for every model returning 15.

**Try:** one `case X: return 15.0f;` per value, and search the case order. Each return is its own IR block (only the
first label's block folds into the join's phi, so the first case's value must be one the switch passes directly),
and on arm64 a two-instruction block is below the branch folder's tail-merge size unless one block falls through into
the other, so which copies merge depends on the layout; armv7's three-instruction blocks always merge. A one-function
file (the class reduced to the member the switch reads) compiles in ~0.3 s, so thousands of orders can be scored
against the original's bytes in a minute (about 2% matched). `CVehicle::GetPlaneGunsAutoAimAngle` matched with the
cases in ascending order of the returned angle (10, then the 15s, 20, 25, 30), the only regular order tried that
matches besides the gun-position statics' order.
