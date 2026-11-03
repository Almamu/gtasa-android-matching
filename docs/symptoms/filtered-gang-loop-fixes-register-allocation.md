# Filtered gang loop fixes register allocation

Family: 4.9

**Symptom:** An unrolled accumulation loop matches except for one table pointer's
reload and two registers. The schedule inside the arithmetic block agrees, and
reordering declarations or sums does not fix allocation.

**Try:** Check whether the original filtered a larger set of entries. In
`CTheZones::FillZonesWithGangColours`, the line-table columns show a conditional
level inside the gang loop, and the tables contain ten entries. Iterating those
ten entries and filtering indices 0, 1 and 2 matches; an unconditional three-entry
loop does not. The filter disappears, but changes block order before register
allocation, so local instruction order alone does not determine the allocation.
