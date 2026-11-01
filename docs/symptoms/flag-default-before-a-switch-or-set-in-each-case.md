# A flag set true before a switch, or in each case: the location list and the line gaps say which

Family: 4.11

**Symptom:** a flag local is set by a `switch` over several modes (`ApplyOnVersion` over a light's flashiness). The
draft sets it `true` before the `switch` and clears it in the cases that turn it off (`if (... == 0) { on = false;
update = true; }`, `default: on = false;`). The code is nearly the same, but `dwcmp.py --loclists` shows ours with
many more ranges (`=0 =1 =0 =1 =0 =1 =0` against `=0 =1 =0`), the original has no `=1` where the `switch` starts,
and a second flag set in the cases (`UpdateCoors`) is `const=0` in the original but `=0 =1` in ours.

**Try:** read the line table around the `switch`: `if(ApplyLight)` on one line, `{` on the next and the `switch` on
the one after left no room for `on = true;` before it. Start the flag `false` with the others and set it `true`
where each case turns it on, with the tests written the way their columns say (`if ((t + C * 128) & 512) { on =
true; } else { update = true; }`: the `+` at the column a two-parenthesis test puts it, no `== 0`; a cycle case's
`on = true;` before its own `switch (Zone)`, where the original's only `=1` range starts). The cases fold to the same
selects, so the constant `dbg.value`s that survive are the original's. `CEntity::ProcessLightsForEntity`
(`Coronas.cpp`): with the cases rewritten, every flag's location list matched and the function went from 3392 to
3368 bytes (3388 in the original; the rest is register allocation and layout).
