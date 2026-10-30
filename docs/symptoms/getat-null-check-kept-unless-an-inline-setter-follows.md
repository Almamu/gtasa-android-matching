# GetAt's null check kept unless an inline setter uses the result first

Family: 4.4

**Symptom:** the original reads a pool slot with no flag or sign check (`lsrs; mla` straight to the use), ours
keeps `GetAt`'s `index >= 0` and flag-byte tests and a null path, although both dereference the result at once.

**Try:** write the first use through the inline accessor the DWARF lists in that case (`pVehicle->SetCanBeDamaged(true)`
instead of `pVehicle->m_nVehicleFlags.bCanBeDamaged = true`). SimplifyCFG drops a phi's null input only when the
phi's first user (the most recently created use) is a load/store/GEP in the same block; inlining the setter creates
that GEP after the virtual call's use, a direct bitfield store doesn't. In `ProcessCommands1800To1899` case 1804
(`script10.cpp`), 94 bytes became the original's 74. `tools/locals.py`'s inlined list per case (or a diff of the
inlined subroutines per case) finds the accessors.
