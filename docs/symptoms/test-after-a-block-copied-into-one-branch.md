# A test after a block, copied into one branch at its closing brace

Family: 4.2

**Symptom:** a branch of an if/else ends with a compare and a select of the tests that, in the other branch, sit on
their own lines (`cmp r0, #0; it gt; addgt r1, #4; vldr s0, [r1]` on the branch's closing-brace line, 10200:3, in
`CAEVehicleAudioEntity::ProcessDummyHovercraft`; the other branch's copies on 10208:5 and 10210:5). It looks like the
tests are inside each branch, but written there they come out with another sign extension (`lsls #16` for the
`Int16`'s `sxth`), and the same tests shared after the if/else match but sit one tab too deep.

**Try:** read the tests' columns: `\tif(Gas > 0)` puts `Gas` at column 5, one tab, so the tests follow the whole
enclosing `if (GetStatus() == STATUS_PLAYER) { ... }` block, not just the if/else. Jump threading copies them into
the branch where the other variable is known to be 0, and the copy takes that branch's closing brace. ProcessDummyHovercraft
matched with `if (Gas > 0) FreqAdd = 0.1f; if (Brake > 0) FreqAdd = -0.05f;` after the status block (#733).
