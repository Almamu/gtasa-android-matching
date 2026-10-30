# The && operand order decides whether a call is duplicated into both arms of an earlier if

Family: 4.2

**Symptom:** after an `if (b) A(); else B();`, a call (`id = Open()`) and an early return on `id == 0 && !b`: ours
duplicates the call into both arms (jump threading, since `b` is known in each arm) and tests the two values with
two branches; the original keeps one call and tests both with `cmp; it eq; cmpeq; beq`.

**Try:** swap the `&&` operands so the test of `b` comes first (`if (!b && id == 0)`). Tested second, the `&&`
folds into `or (icmp ne id, 0), b` (two instructions), cheap enough for jump threading's threshold of 6 with the
call (4); tested first, it folds into `and (icmp eq), (xor b, true)` (three), which isn't threaded. The line
table's column on the first operand's branch is the `&&`'s, so it gives the left operand's length (a tab counts as
one column). `CTouchInterface::LoadFromFile` (`bFullLoad==0 && nFileID==0`, column 19). Likewise
`CTouchInterface::GetWidgetValue2`: the original tests `m_pWidgets[WidgetID]` first (`if ( m_pWidgets[WidgetID] &&
pfValue0 && pfValue1 )`, columns 28 and 7), and the pointer tests get hoisted above its load either way, but only
that order gives the original's registers.
