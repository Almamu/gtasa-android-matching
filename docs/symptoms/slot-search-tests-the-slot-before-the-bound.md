# A slot search loads the slot before it tests the index

Family: 4.5

**Symptom:** a free-slot search over a small array (`ScriptEffectSystemArray[32]`, `ScriptCheckpointArray[20]`,
`ScriptSearchLightArray[8]`) is a rotated loop in the original that loads the slot's flag with a post-incremented
pointer (`ldrb r3, [r2], #8`), then increments an index that starts at -1 and tests it (`cmp r1, #0x1f; bhi`)
before the flag. Ours, written `while ((Index < 32) && (Array[Index].bUsed))`, tests the index first, loads with
`ldrb.w r3, [r2, r1, lsl #3]`, and the 8- and 20-slot versions get unrolled or grow (728 bytes against 248).

**Try:** the flag first: `while ((Array[Index].bUsed) && (Index < 32)) Index++;` (it reads one slot past the end
when the array is full, as the original does). `CTheScripts::AddScriptEffectSystem`, `AddScriptSearchLight` and
`AddScriptCheckpoint` (script9.cpp) matched with it; the store after the loop has no found test either (see
`free-slot-search-stores-without-a-found-test.md`).
