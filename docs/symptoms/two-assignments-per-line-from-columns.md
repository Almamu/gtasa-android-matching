# Two assignments on one line, read off the columns

Family: 4.3

**Symptom:** a run of component stores (`mat.xy = A.x; ... mat.zz = B.z;`) assembles to the same instructions in
another order, and the difference shows up far away as two long-lived values (a parameter, a `this`) taking each
other's registers: `tools/idiff.py` reports only register names and 16/32-bit encodings. The original's line table
has fewer lines than statements, with two store columns per line, far apart (`311:12` and `311:60`).

**Try:** count the columns: a second `=` 48 characters to the right of the first is a second statement on the same
line, so the original interleaves the two vectors' components (`mat.xy = ...Front.x;  mat.xz = ...Up.x;` on line
311, `y` on 312, `z` on 313) where the draft wrote all of one vector first. `CProjectileInfo::AddProjectile`
(ProjectileInfo.cpp) matched with that order (plus `switch-first-case-block-is-tested-last.md`): the owner and `ProjType` had swapped
registers (r10/r5) over the whole function because of how those six stores in one branch were scheduled.
