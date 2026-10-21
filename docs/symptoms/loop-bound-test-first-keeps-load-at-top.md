**Symptom:** a loop over a string (`pU[I] != 0` and `I < 255`) loads the character at the top of each iteration in
the original (`ldrh r, [base, I, lsl #1]; cbz`), with only the bound test at the bottom; ours loads the next
character at the bottom, or walks a pointer, and comes out a few bytes off.

**Try:** test the bound before the character: `while (pU && I < 255 && pU[I] != 0)`, not
`while (pU && pU[I] != 0 && I < 255)` (`GxtCharToAscii`, `GxtCharToAsciiForSaveLoad`).

The converse: when the original loads the next character at the bottom (`ldrb r1, [r4], #1` next to the bound test)
and tests both conditions before the loop, ours keeps the character test in the loop's header; put the character
first. `CFileMgr::ReadLine` matched with `while (*curChar != '\n' && curPos < maxLen)`, where its `if '\r' ... else
advance` body also comes out as two nested loops (one over plain characters, one restarted after each removed
`'\r'`); `curPos < maxLen && *curChar != '\n'`, a `for`, `continue` or index forms all gave one loop.
