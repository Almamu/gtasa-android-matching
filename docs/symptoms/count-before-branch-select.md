**Symptom:** a counter updated with a select before a branch on the same test (`cmp r2, #0; it ne; addne r9, #1;
beq`), where ours increments inside the branch.

**Try:** two `if`s on the same condition: `if (p) n++;` then `if (p) { ... }`. The first becomes a select, the second
keeps the branch; the line table shows them on different lines (`NumOfOptionsFoundWithOrder` in
`CMenuManager::DrawControllerBound`).
