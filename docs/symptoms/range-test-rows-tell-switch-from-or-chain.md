# A range test's rows tell a switch from an `||` chain, and i32 from i8

Family: 4.11

**Symptom:** A two-value test on a byte field (`subs rN, #15; cmp rN, #1; bhi`) where the spellings that match the
bytes put the rows in the wrong place, or a `uxtb` appears after the `subs`. Three rows decide it: all of `subs`,
`cmp` and `bhi` on one column means SimplifyCFG built the range from a single instruction's location (a `switch`
gives its keyword's column, an `||`/`&&` chain the operator's), while a `subs` at a `-` means the source wrote the
subtraction. The `ldrb`'s column says whether the compare stayed 32-bit: at the start of the field expression it
carries the `zext`'s location (folded into the load at isel, so the compare was i32), at the member name the plain
load's (InstCombine narrowed `icmp eq (zext X), C` to i8 and removed the zext; the i8 range then needs the `uxtb` on
armv7, not on arm64).

**Try:** Read the three rows before choosing between `switch`, `||` and an explicit `X - 15u <= 1`. An `if`/`else`
on an `||` also changes hoisting: the first SimplifyCFG hoists code common to both arms only when both have a
single predecessor, which an `||`'s then-block hasn't; a `switch` or an arithmetic range test lets it hoist the
arms' identical first instructions (two fire tests' `icmp ne` in `CGroupEventHandler::ComputeResponseLeaderExitedCar`,
#1422, which then keep `ne` where the original has InstCombine's `eq`). There the original's rows (`ldrb` at the
field's start, all three range instructions at the `||`'s column 71) ask for an `||` chain whose compares were still
i32 when SimplifyCFG merged them; `X == 15 || X == 16` matches arm64 and is one `uxtb` off on armv7, and what kept the
compares from being narrowed is still open.
