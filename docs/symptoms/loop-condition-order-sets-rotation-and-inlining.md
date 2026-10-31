# Loop condition order decides how far the loop rotates (and whether callers inline it)

Family: 4.5

**Symptom:** a `while (a && b)` loop whose body only sometimes changes `a`'s variable comes out 8 bytes short: ours
keeps `b`'s test in a header block that one latch jumps back to, the original duplicates it into the entry (if-converted
with `a`'s test: `itt ne; ldrne; cmpne`) and into every latch, with the loop-invariant setup after both tests. A
caller that inlines ours calls the original's (the extra copies push it over the inline threshold), so the callers
differ too.

**Try:** the other operand order, and check it against the line table's columns (the first operand's test takes the
`&&`'s column). `TextureDatabaseRuntime::DeleteTextures` matched with `while (deletionQueue.n() && deleted < toDelete)`
(its `&&` at column 27 with one tab), and with it `UpdateStreaming` (which calls it) and both destructors (which
inline it).
