# A save size passed through the local that was saved before it

Family: 4.4

**Symptom:** A function saves a structure's size (`SizeOfSaveStructure`) and then the structure; ours passes the size
from the stack (`ldr r1, [sp, #..]`) or keeps the copy's `memcpy` a call, and comes out shorter or longer
(`CGangWars::Save` 500 bytes against 636).

**Try:** Pass `sizeof(TheStructure)` to `SaveDataToWorkBuffer`/`LoadDataFromWorkBuffer`, not the local: with a
constant size the template's `malloc`/`memcpy` copy is split into field stores (`CGangWars::Save`/`Load`,
`CPlayerInfo::Save`/`Load`).
