# A minimum and maximum of two loaded values selected by address in ours

Family: 4.9

**Symptom:** the original loads two `Int16`s, compares them once and moves both results with one `itt lt`
(`mov r5, r3; mov sb, ip; itt lt; movlt r5, ip; movlt sb, r3`), sign-extending the selected value (`sxth`) when it
converts it. Ours selects an address or an array index (`it gt; movgt r1, r0`) and loads the value again, or tests
the condition twice.

**Try:** an `if`/`else` that assigns both: `if (Y1 < Y2) { MinY = Y1; MaxY = Y2; } else { MinY = Y2; MaxY = Y1; }`
(`CWaterLevel::TestTriangleToGetWaterLevel`). Two ternaries on the lvalues (`a < b ? a : b`) select the address,
and casting the operands doesn't help.
