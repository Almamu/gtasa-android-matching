# A search loop's "found" value is the count plus one

Family: 4.5

**Symptom:** a search loop that ends itself by setting its counter (`for (j = 0; j < n; j++) if (a[j] == x) j = n;`)
where the original has `addeq r3, r11, #1` before the loop's `adds r3, #1` and ours `moveq r3, r11`; the function is
a few bytes off from the branches the select moves.

**Try:** the source assigns `n + 1`: `j = numClustersToRequest + 1;` (the test after the loop, `j ==
numClustersToRequest`, is false either way). `RxPipelineInsertDebugNode` (`wip/RWMBR/SDK/src/pipe/p2/p2define.cpp`)
matched; its other loop (`i = before->numOutputs;`) already matched with the count itself, so check each loop's
`addeq`.
