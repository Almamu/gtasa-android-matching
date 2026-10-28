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
