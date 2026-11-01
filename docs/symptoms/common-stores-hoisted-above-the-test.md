# Stores before a test that reads the old value: the stores are in both branches

Family: 4.3

**Symptom:** a block of stores at line 0 (merged) is followed by a test of a field the stores could alias
(`newStrip->stripLen & 1`), and the original tests the value loaded before the stores where ours reloads it after
them; the branch's own stores (`j = 2` or `j = 3`) follow. `TriStripJoin` (bameshop.cpp): 612 bytes against 616.

**Try:** an if/else whose two branches both start with the stores (`if ((len & 1) && maintainWinding) { s1; s2;
s3; j = 3; } else { s1; s2; j = 2; }`): SimplifyCFG's `HoistThenElseCodeToIf` moves the common stores above the
branch, after the condition's load, and merges their lines to 0. The operand order matters too: the columns put
the `&` before the `&&` (`(newStrip->stripLen & 1) && maintainWinding`, lines 1795, 1822 and 1848), although the code
tests `maintainWinding` first (Reassociate sorts the `i1` operands); written `maintainWinding && (...)` the
conditions fold into one branch before the hoist and the function grows. With both, and `stripPtr == tempStrip` for
the last test's operand order, `TriStripJoin` matches.
