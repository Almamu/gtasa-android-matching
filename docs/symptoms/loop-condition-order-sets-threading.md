# Loop condition order decides what jump threading folds

Family: 4.5

**Symptom:** a search loop (`while (a && b && !flag)`) comes out with its tests split between the top and the latch,
or a flag set inside the loop is tested again at the header where ours jumps straight out (or the other way round);
sizes differ by 10-30 bytes and the inner loop reloads a character the original carries in a register.

**Try:** every order of the `&&` operands. `CMessages::ClearThisPrint` matched only with
`while (Index < 8 && BriefMessages[Index].pMessage != NULL && !bStringsMatch)` (five other orders are 8-20 bytes
off), and the string compare inside both `ClearThisPrint` and `ClearThisBigPrint` only with the character compare
first (`while (*HandyBIGPointer == *HandyTextToClearPointer && !bStringsMatch)`, which the line table's columns
confirm). The flag the original keeps testing at the header (`movs r0, #1` then `lsls r1, r0, #31`) is the last
operand.
