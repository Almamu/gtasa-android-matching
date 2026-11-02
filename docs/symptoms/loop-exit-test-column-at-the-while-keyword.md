# Loop exit test at the `while` keyword's column

Family: 4.5

**Symptom:** a search loop (`while (n < 8) { if (p[n]) found = true; n++; if (found) break; }`) matches, but only
with two locals declared in the other order than the DWARF's (the order sets the loop's phi order), and the line
table puts the original's exit compare (`cmp r2, #6; bgt`) at the `while` keyword's column (`1246:4` at three tabs),
where ours has it on the `if (found)` line.

**Try:** move the flag into the loop's condition, `while (n < 8 && !found) { if (p[n]) found = true; n++; }`: the
exit test then takes the `while`'s column, and the DWARF's declaration order matches. `!found`, `found == false` and
either term order all match. `CPools::SaveVehiclePool` (`savegame_overlay.cpp`, #809). The keyword column is a
reliable depth marker, unlike `if (`/`if(` conditions (`docs/decompiling.md` §4.11).
