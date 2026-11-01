# An empty `if` before an `else if` keeps a member reload

Family: 4.2

**Symptom:** the original tests `p->m_pMyVehicle && p->m_pMyVehicle->pDriver != p` (an `itt ne; ldrne; cmpne`),
then reloads `m_pMyVehicle` and tests it again with `== p` for the block, where the draft's single nested test
(`A && (!veh || veh->pDriver == p)` with an inner `if (veh && veh->pDriver == p)`) merges both into one chain; the
line table gives the second test its own line whose columns repeat the first operand (`bInVehicle` at the same
offset after `else if(`).

**Try:** two tests, the first with an empty body: `if (A && veh && veh->pDriver != p) {} else if (A && veh &&
veh->pDriver == p) {...}` (`CCam::Process_AimWeapon`, lines 2255/2259; the columns fit `else if(` and the repeated
`bInVehicle`, which leaves no code).
