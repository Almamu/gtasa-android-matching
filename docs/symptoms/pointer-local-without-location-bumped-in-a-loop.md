# A pointer local with no location, bumped in a loop

Family: 4.5

**Symptom:** an inner loop indexes a row with `[base, x]` and ours has the same loop, but the accumulators' phis
come out in another order (other registers for the sums, the zero initialisations scheduled in another order); the
DWARF lists a pointer local in the outer loop's scope (`const RwUInt8 *cur`) with **no location** at all, next to a
loop counter that has one.

**Try:** the pointer is copied from the row (`cur = pixel`) and bumped in the inner loop (`&palette[*cur++]`); LSR
folds it into `base + x`, which drops its location. Indexing with the counter (`pixel[x]`) gives the same loop but
fewer phis in the inner loop, and so another phi order (`_rwRGBAFromImage8`, which matched; `docs/symptoms/
loop-counter-with-a-register-location-means-bumped-pointers.md` is the case where the counter itself has the
location).
