# Conditional member reads across two update stages

Family: 4.3

**Symptom:** an absolute-value threshold OR test should conditionally load a member, then reload it in the shared
update block. Ours speculates the load, if-converts the tests and is four bytes short. Volatile casts match but
the original member is not volatile.

**Try:** separate acceleration and damping into two successive `if (flags & mask)` stages instead of grouping
both operations into one flag branch. In `CDoor::Process`, the first stage updates angular velocity, with the
threshold test in its `else`; the second stage applies the flag-specific damping. This preserves the conditional
read and reload without volatile access and matches all 1,104 bytes. The original line table places the
threshold at 123 between the first stage at 118 and the damping stage's fRate declaration at 130.
