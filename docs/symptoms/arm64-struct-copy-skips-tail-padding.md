# A struct copy that skips the tail padding

Family: 4.9

**Symptom:** on arm64 the original copies a struct whole, tail padding included (`ldur q0, [sp, #0x28]`, last
chunk ending at `sizeof`), and ours stops at the last member (`[sp, #0x24]`, 4 bytes short). armv7 can't tell when
the struct has no tail padding there. Clang copies only a record's data size for an assignment (`*p = s;`), and
for a non-POD record (here `tMissionSlotSettings`, whose `CVector` has a user-provided constructor) the data size
leaves out the tail padding; a `memcpy` of `sizeof` copies all of it.

**Try:** `memcpy(dst, &src, sizeof(T))`: `CAudioEngine::Load` (savegame_overlay.cpp, #1876) matched that way, as a
FAKEMATCH (#1955) until something shows whether the original wrote a memcpy or had a POD type there.
