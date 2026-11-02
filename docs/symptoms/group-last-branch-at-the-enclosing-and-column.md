# A test's last branch past its own text: the `&&` that ends the line

Family: 4.11

**Symptom:** a run of lines, each an `!a || b` test (the `||` column and the operands' columns fit the text), whose
last branch sits at a column past the end of that line's condition (`95:68`, `97:71` in
`CCarEnterExit::GetNearestCarPassengerDoor`), where a plain `if (!a || b)` puts it at the condition's first column.
Draft as nested `if`s, every line's last branch comes out at the condition's start.

**Try:** one condition of bracketed groups chained with `&&`, a group per line, the `&&` at the end of the line:
`if ((!bRequireSeatNotBeingUsed || !vehicle.pPassengers[0]) &&` / `(!bRequireDoorNotBeingUsed || ...) &&` /
`(...))`. Clang emits an `&&`'s left side under the operator's location, so the inner `||`'s last branch (which has no
location of its own) takes the `&&`'s column; only the last group's falls back to the condition's start. The bytes
were the same as the nested `if`s for four doors of that function and its `case 15/16` door, so only the columns tell
them apart. A last group whose branch is also past its text has something after it on that line (an operator whose
right side left no code: not decoded there, #1285).
