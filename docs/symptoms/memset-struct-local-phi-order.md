**Symptom:** a long function whose struct local is kept in registers and stack slots (SROA) stores the initial values
of its fields before the main loop in another order: ours from the last field to the first, the original from the
first to the last, with the same slots. Reordering the field assignments in the source changes nothing.

**Try:** clear the struct with `memset(&s, 0, sizeof(s))` and then set only the non-zero fields. The memset slices
the alloca in offset order. `TextureDatabase::LoadEntry`'s `newEntry` matched that way, all 1796 bytes, after
member-by-member assignments had left the first 12 instructions out of order.
