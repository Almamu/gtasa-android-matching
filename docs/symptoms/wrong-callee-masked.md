**Symptom:** `funcdiff` says every function matches but `make` differs by a few bytes inside one of them, at a
branch (often a conditional tail call, `bne.w` into a PLT stub).

**Try:** check which function the original's branch reaches: `funcdiff` ignores the bytes the linker fills in, so a
call to the wrong function (with the same arguments) passes it. Disassemble the original around the target
(`llvm-objdump -d --start-address=...`): the `bx pc; nop` stub before a PLT entry belongs to the entry after it.
`CCustomCarPlateMgr::Shutdown` calls `CTxdStore::RemoveTxd`, not `RemoveTxdSlot`.
