# 2026-10-30: AEPoliceScannerAudioEntity.cpp from source (closes #38)

**Done:** the last two functions of `Code/Audio/AEPoliceScannerAudioEntity.cpp` match and the unit moved from `wip/` to
`src/` (16/16; `make` identical), which completes chunk #38.

- `Service` (literal pool order): the line table orders the cases LOADING (line 1257), WAITING_TO_PLAY (1273),
  WAITING_TO_PLAY_SPEECH (1297), with seven lines between the `switch` (1249) and the first case's code. In that order
  plus one empty `case X: break;` before them the blocks are selected as in the original. Any single empty case there
  matches; `AE_PS_IDLE` is a guess (unconfirmed, the source comment says so).
- `AddAudioEvent` (`cmp #-1; bgt` against `cmp #0; bge`): the line table puts the direction test (1021, four tabs)
  inside the area loop's `if` (1018-1019, three tabs) and on the found branch, so the rest of the function is inside
  the loop's `if`, ending with `break`. The final call's column (1179, five tabs) says it's nested deeper still; which
  other blocks enclose it is unconfirmed.
- Two things the draft had wrong that only showed once it linked: `gbColouredVehicleTypeLookup` had six transposed
  values (it's promoted into AddAudioEvent's literal pool, so it's inside the function's bytes; the original's
  `_ZL27gbColouredVehicleTypeLookup` symbol is there), and `.rodata` had `gnPlayerVehicleColourLookup` before
  `gnPlayerVehicleTypeLookup`. The vehicle-type test was `gnPlayerVehicleTypeLookup[type] != -1`, not `type != 5`:
  InstCombine folds the table load into the index compare (5 is the only -1), and the reference puts the table first.

**Learned:** (symptoms staged in `docs/symptoms/`) a static's `.rodata` position is the order of its first reference,
so a misplaced table can point to a test folded from a load of it; and a search loop's `x >= 0` found test comes out
as `cmp #0; bge` only when ISel inverts the branch, which the nesting of the code after it decides.

**Also looked at (no change):** #40's `CAESoundManager::RequestNewSound` (the original's epilogue has line 0, the found
path's `mov r0, r8` the `return` line 1535:6 and the not-found `movs r0, #0` the closing brace 1566:1: two return
blocks tail-merged by the backend; the host-qsort preload doesn't change it) and `CAEStreamingChannel::FillBuffer`
(writing one of IsBadSample's two high-byte masks as `(value >> 8 << 8)` or `(value & ~0xff)` keeps the compares
unfolded and gives 456 bytes, but compares `value` instead of the masked byte: not the original's).
