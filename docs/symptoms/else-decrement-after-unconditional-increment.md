# A skipped character undone by `numRead--` in an `else`

Family: 4.5

**Symptom:** a read loop (`fgets`-style) is the same size, but the newline test and the length bound come in the other
order (ours tests the bound right after `numRead++`), and `'\r'` returns to the read without a bound test in both.
`while`/`for`/`do` shapes with the increment inside `if (c != '\r')` don't move it.

**Try:** what the line table says: the increment's line comes before the `'\r'` test's, so it's unconditional, and
the skip undoes it: `numRead++; if (charRead != '\r') { if (charRead == '\n') break; } else { numRead--; }` in a
`while (numRead < maxLen-1)` loop (`_rwES2fgets`, `es2bafsys.inl`). The location list confirms it: `numRead` has a
gap exactly at the `'\n'` compare in both builds (`tools/dwcmp.py --loclists`). `if (c == '\r') numRead--; else if
(c == '\n') break;` gives a nested loop with a `switch` instead.
