# A copy whose loads all come before its stores is memmove

Family: 4.9

**Symptom:** a block copy (vld1/ldm pairs) where every load comes before the first store, also where it's inlined
into a caller; `memcpy`, a struct copy or an inline copy helper interleave the loads and stores, or schedule them
differently once inlined.

**Try:** `memmove`. The DAG lowers `memcpy` with each store chained only to the incoming chain, so the scheduler
mixes them; `memmove`'s stores all wait for a token factor of every load. A helper (`CopyOnlyMatrix`) would also
leave an inlined record, so check the DWARF has none and the line has one statement (a call at the statement's
column). `CMatrix::operator=` (both overloads) and the copy constructor that inlines it (#204).
