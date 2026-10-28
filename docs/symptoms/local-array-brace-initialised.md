# A local array kept in registers

Family: 4.9

**Symptom:** A local array of vectors stays in registers in the original. Ours stores it to the stack and reloads
it, and ours is a lot longer.
- For example, `CVector d[4]` read through a `uint32 *` for sign bits, then as floats.
- Ours fills it element by element (`d[0] = a - b; ...`).

**Try:** Initialise the array in its declaration: `CVector d[4] = {a - b, c - a, ...};`.
- In `CCollision::TestLineBox_DW`, the element-by-element version kept a 0x30-byte frame. The brace-initialised
  one came out the original's size, with only two operand swaps left.
- The initialisers' order still changes the scheduling: try their permutations, and index the reads to match.
