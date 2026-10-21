**Symptom:** a loop over a string (`pU[I] != 0` and `I < 255`) loads the character at the top of each iteration in
the original (`ldrh r, [base, I, lsl #1]; cbz`), with only the bound test at the bottom; ours loads the next
character at the bottom, or walks a pointer, and comes out a few bytes off.

**Try:** test the bound before the character: `while (pU && I < 255 && pU[I] != 0)`, not
`while (pU && pU[I] != 0 && I < 255)` (`GxtCharToAscii`, `GxtCharToAsciiForSaveLoad`).
