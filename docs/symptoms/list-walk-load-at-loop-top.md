**Symptom:** a walk over a linked list is longer than the original's, whose loop loads the next link at its top
(`ldr r0, [r0]; cbz/cmp r0`) and starts from the list head itself, with no separate first load.

**Try:** start from the head link and load the next one in the condition:
`ListLink *pList = &pData->m_list; while ((pList = pList->pNext) != NULL) { ... }` (`RpAnimBlendClumpGetAssociation`).
When the original does load the first link separately, a `for` loop or a `while` with a local for the element
(`CAnimBlendAssociation *pAnim = ...`) keeps the two loads apart (`RpAnimBlendGetNextAssociation`).
