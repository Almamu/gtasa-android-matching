# FrontEnd: names from the compile units' enum lists

Done (#2236, #2241): `tools/cuenums.py` over the FrontEnd units outside zyqvolt's chunks, then the literals each
original compile unit's enums point at. Frontend.cpp, hud.cpp, Telemetry, the widgets and loadingscreen now list
the same enums and constants as their original CUs; comments on hud.cpp's fading state machines, loadingscreen's
splashes and Frontend_PC's input.

Learned:
- **A missing declaration can be why a CU lacks an enum.** Thirteen units' original CUs had `TextureDatabaseFormat`
  and ours didn't, with no literal anywhere: the original's `TextureDatabaseEntry` declares six tool-side member
  functions taking that enum (`GetThumbFormat`...), and the struct is emitted whole in those CUs. Declaring them in
  `batexdb.h` (as the DWARF lists them, nothing defines them) closed all thirteen. When cuenums reports an enum only
  in the original and no expression fits, look for the enum as a parameter or member type in the original CU's
  DIEs (`grep -B1 '"EnumName"'` in its `llvm-dwarfdump --debug-info` slice).
- **Array subscripts and loop bounds name enums too**: Frontend_PC's `CONT_*` gap was its `ControllerList[N] = ...`
  table, Telemetry's float stats its `i < 82` loop. (Array bounds in declarations and `case` labels don't.)
- **The line table's columns can choose between a name and a literal**: `SaveSucessFull == 0 && (...)` has its `&&`
  at column 43 and `||` at 58 in the original, which `NO_ERR_SUCCESS` (14 characters) fits at the depth the
  neighbouring else-if's column gives, and `0` doesn't.
- Stat 336 has two DWARF names: `PASSED_SCRASH1` (the integer stats, Stats.h:189) and `GANG_MEMBER_COUNT` (Stats.h:476,
  stats worked out when shown). WidgetHelpText's CU has the second, which fits its use.

Left: Frontend_PC's CU still has `TI_*`, `MAX_WAYS_OF_CONTROL` and `NUM_OR_ORDER_STATES` that ours lacks (no literal
found); MobileMenu's DWARF-local differences (BackPressed's `virtualX`/`fBottomY` and others, from `tools/dwcmp.py`);
full intent reads of Frontend.cpp, Frontend_PC.cpp's controller screens, hud.cpp's drawing and Radar.cpp.
