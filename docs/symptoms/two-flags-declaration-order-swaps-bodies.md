# Two loop flags declared in the other order swap the loop's bodies

Family: 4.9

**Symptom:** a `while (!bA || !bB)` loop that sets one flag in each of two `if` bodies comes out the same size but
with the two bodies laid out the other way round (and which flag is kept inverted in its stack slot swapped);
changing the loop condition's order or the assignments' order changes nothing.

**Try:** swap the two names on their shared declaration line (the DWARF can't tell: it lists locals by their first
value, not their declaration). `CText::Load` and `CText::LoadMissionText` matched only with
`Bool8 bReadKeyChunk, bReadTextChunk;` (the DWARF lists `bReadTextChunk` first, from its initialisation).
