# An unrolled loop repeats the same columns

Family: 4.5

**Symptom:** a run of near-identical tests (each wheel's status, each array element) all carry the same line and the
same columns in the line table, and the `orr`/`add` accumulating them takes the new value first (`orr w21, w8, w21`)
where our hand-unrolled `if`s give `orr w21, w21, w8`, or load the elements in the other order.

**Try:** a loop over a function-scope counter the DWARF lists (`loop`), fully unrolled by the compiler:
`LatestCmpFlagResult = FALSE; for (loop = 0; loop < 4; loop++) if (...GetWheelStatus(loop) == 1) LatestCmpFlagResult
= TRUE;` (`CRunningScript::ProcessCommands1100To1199`, case 1174, bikes and cars; both builds match).
