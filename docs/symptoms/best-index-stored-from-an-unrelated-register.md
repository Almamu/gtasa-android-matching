# A "best so far" index starts with an unrelated value

Family: 4.9

**Symptom:** before a search loop, ours stores 0 to the slot of the index of the best candidate found so far
(`movs r0, #0` or a spare zero register). The original stores whatever register happens to be free there (the loop
count `nNum`, a GOT pointer), and the function is otherwise one instruction shorter.

**Try:** leave the index uninitialised (`int16 nNum, i, BestOne;`). It's only read when the best distance has
changed, so the original never initialised it. `CWeapon::DoDoomAiming`, `DoTankDoomAiming` and `DoDriveByAutoAiming`
(`Weapon.cpp`) all store garbage into `BestOne` before their loops.
