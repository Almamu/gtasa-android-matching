# Bool flags with location lists where ours have `const 0`: assignments the optimiser merged away

Family: 4.11

**Symptom:** a set of bool flags assigned in a `switch` (and tested in one `||` chain) gets other `DW_AT_const_value`
/ `DW_AT_location` attributes than the original's: the original has location lists (`0`, then `1` from one case's
block on) for flags our draft never sets, and `const 0` for flags our draft does set. The code may be the same or
differ only in register allocation.

**Try:** set the flags the original's DWARF gives location lists in the case whose block the list's `1` starts in.
Flags that are true in exactly the same cases have identical phis, which are merged before jump threading, so the
extra assignments can leave the `||` chain's code unchanged while every one of them keeps a location list; flags
whose `true` block was threaded away come out `const 0`. In `CRope::Update` the original lists
`bPickUpObjects4..7` and `bPickUpRCTiger` with one identical location list and `bPickUpObjects1/2` as `const 0`:
case 3 sets `bPickUpObjects5`, `6` and `7` too, which gave exactly that pattern (compare with
`llvm-dwarfdump --name=MANGLED --show-children` on both).
