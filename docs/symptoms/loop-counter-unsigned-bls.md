**Symptom:** a search loop's counter starts at 0 and the loop ends with `cmp rN, #42; bls` in the original, where
ours starts it at -1 and tests `blt` (the compiler rotated the signed loop differently).

**Try:** an unsigned or narrow counter: `for (uint16 i = 0; i < PEDSTAT_NUM; i++)` (`CPedStats::GetPedStatInfo`; the
DWARF gives `GetPedStatType`'s counter as `uint16`, and the sibling function used the same type).
