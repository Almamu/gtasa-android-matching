# A few literal tests come out in value order in the original

Family: 4.1

**Symptom:** tests of one value against two or three character constants match except that the compares come out in
another order: the original tests the smaller constant first (`cmp #0x20; beq`, then `cmp #0x2a; bne`) although the
line table puts the larger constant's statement first; ours follows the `if` order.

**Try:** a `switch` with just those cases. Clang lowers a small switch to a compare chain sorted by value, whatever
the case order. Leave out a test with an extra condition: it goes after the switch as an ordinary `if`.
`CControllerConfigManager::GetControllerSettingTextKeyBoard` matched with `switch (AsciiText[0]) { case '*': ...;
case ' ': ...; }` followed by `if (AsciiText[0] == '^' && ...)`. A three-case switch that also had the `'^'` case put
that compare in the middle.

**Unconfirmed exception:** in `CEventHandler::ComputePedThreatBadlyLitResponse` and `ComputePedSoundQuietResponse`
(chunk #116) the two cases `TASK_NONE` (200) and `TASK_COMPLEX_INVESTIGATE_DISTURBANCE` (935) compared 935 first
when `TASK_NONE` was written first, and 200 first (as in the original) once the 935 case was written first;
`ComputeSexyPedResponse`, with `TASK_NONE` first and 1212 second, compares 200 first either way. The difference
between them isn't known (the 935 case has a block with a reference local). If the value order doesn't come out,
swap the cases.
