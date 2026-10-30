# Stores from if/else arms sunk pairwise in the original, one at a time in ours

Family: 4.3

**Symptom:** each arm of an if/else chain fills a small local array, and the original stores the arms' last values
through shared indexed stores (`strb r4, [r10, r12]` with `r12` set to 0 or 1 per arm, then one more for the last
byte), while ours shares fewer stores or none (`OS_ConvertUTF16toUTF8`'s 2- and 3-byte UTF-8 cases).

**Try:** set the arms' other locals (`charWidth = 2;`) before the array stores, not after. The first SimplifyCFG
runs before SROA, when a local's assignment is still a store to an alloca, and it doesn't sink past one; with the
assignment first, the arms end in the array stores and sink as in the original. Then check which expressions it
merged too: the arms' computations must differ in shape (the original's `(c & 0x1F << 6) >> 6`, from the line
table's columns) or they're sunk with them.
