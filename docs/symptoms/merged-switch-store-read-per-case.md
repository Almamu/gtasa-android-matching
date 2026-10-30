# Merged switch store: read the value per case

Family: 4.1

**Symptom:** the cases of a `switch` all end in one store to the same global, with the value picked in small blocks
before it (`adds r0, #1`, `movs r0, #0`); ours is a few bytes longer, and `idiff.py` aligns those blocks with the
wrong cases, so the stored values look swapped or odd (a case seemingly storing its own case value).

**Try:** follow each case's branch target in the original before guessing a shape. In `CCutsceneMgr::Update_overlay`
the cases 2 and 3 branch into case 1's tail, `adds r0, #1` on the reloaded status (`ms_cutscenePlayStatus++`), and
case 4 to `movs r0, #0`; `case 2: case 3: ms_cutscenePlayStatus++; break; case 4: ms_cutscenePlayStatus = 0;`
matched, while what the misaligned diff suggested (`= 0` for 2/3, `= 4` for 4) was 4 bytes longer.
