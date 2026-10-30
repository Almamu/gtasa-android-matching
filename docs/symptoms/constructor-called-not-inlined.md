# A member's constructor is called, not inlined

Family: 4.4

**Symptom:** our function calls `_ZN14CObjectScannerC1Ev` (or a scanner, timer, ... constructor) where the original
has the stores inline, and the constructor isn't in the original's symbol table at all.

**Try:** the constructor was defined in the class. In the DWARF its concrete `DW_TAG_subprogram` (the one with
`DW_AT_inline`) has only `DW_AT_specification`, no `DW_AT_decl_line` of its own: an out-of-class definition would
carry its own line. Give the header an in-class body (`CObjectScanner() {}`). In `PedIntelligence.h` this applied to
the vehicle/ped/object entity scanners, the potential-collision, sexy-ped and fire scanners, `CPedAcquaintanceScanner`
and `CCollisionEventScanner`; `CObjectPotentialCollisionScanner::ScanForObjectPotentialCollisionEvents` matched once
`CObjectScanner`'s was inline (#159).
