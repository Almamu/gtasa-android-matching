**Symptom:** a loop that calls a helper until a counter (passed by reference) drops below a limit reloads the
counter at the latch right after storing it (`strb r0, [r4]; ldrb r0, [r4]`), where ours forwards the stored value
(`uxtb`) and loads it again on the other path; or the copy inlined into a caller isn't rotated (its test sits at the
loop top and the entry jumps to it).

**Try:** write the loop as tail recursion: `if (n >= max) { ...; return F(same arguments); } return true;`. Clang's
tail-call elimination makes a loop whose header is the whole function entry, which GVN and loop rotation treat
differently from a `while`. `CWanted::CanCopJoinPursuit` (both the static helper and the member that inlines it).
