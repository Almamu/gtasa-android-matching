**Symptom:** the original has `cmp r0, #0; beq` where ours has a `cbz` (2 bytes shorter), right after an inlined
function's call (`IsPartnerStillValid` inlined into `CTaskComplexPartner::CreateNextSubTask`), though the same inline
gives `cmp`/`beq` in another caller.

**Try:** a `DBG_VALUE` between the compare and the branch stops clang 5 from forming `cbz`: the original's inlined
parameters get their debug values there, ours at the top of the function. The inline's range and its parameters'
location lists in the original's DWARF (`llvm-dwarfdump --debug-info`, the `DW_TAG_inlined_subroutine`) show where;
`CreateNextSubTask`'s inline started after a test that wasn't the inline's own (`m_pPartner` at line 99), so the
source checks it first: `if (!m_pPartner || !IsPartnerStillValid(pPed))`. `ndk-clang++ ... -S` shows our
`@DEBUG_VALUE` comments.
