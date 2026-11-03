# A dead copy keeps a join block for sunk stores

Family: 4.9

**Symptom:** an if / else-if / else chain stores the same vector in each branch. In the original, the stores are at
a line-0 join block. The register reloads that come before them belong to the join block itself. Each branch
computes the component the stores need first last: x in `FireInstantHitFromCar`. The global registers then follow x,
y, z (s0, s2, s4), and so does the code before the chain. Ours keeps the stores in each branch, which branch folding
merges later. Each branch computes the components in the stores' order (y, x, z), so the code before the chain and
the register allocation differ. The stores and the inlined calls' DWARF are the same in both, and rewriting the
expressions (`+=` shapes, a `?:` chain) changes nothing.

**Try:** add a statement after the chain that leaves no code. A copy into a local the DWARF lists with no location
is the evidence for it: `vecFlashOrigin = vecShotOrigin;` in `CWeapon::FireInstantHitFromCar`'s non-bike block. The
statement keeps the chain's end block from being empty when SimplifyCFG first runs. The branches' stores then sink
into that block with a phi per component (`-print-before=arm-prera-ldst-opt` shows the phis and stores), and the
copy itself disappears later. Check each block that has the shape: the same statement in the bike block breaks
it, so the original has it only in the non-bike one. The arm64 build (`lib/arm64-v8a/libGTASA.so`, with DWARF) can
show whether two blocks have the same source: `llvm-objdump -d -l --start-address=A --stop-address=B` prints its
line table in under a second. Here arm64 merged the bike and non-bike tails into one copy.
