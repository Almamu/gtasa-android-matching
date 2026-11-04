# A one-store tail merged in ours shows which arm comes last in the source

Family: 4.2

**Symptom:** two branches end in the same store; ours has one of them jump into the other's last instruction (`b` into
a `str w8` it shares), the original keeps both (`str w8; b end`). The IR has both stores, so it's the branch folder.

**Try:** the arms the other way round. The branch folder merges any number of instructions into a block that falls
through to the join, so whichever arm ends just before the join decides it. The DWARF's line numbers show the order
(`ResetHydraulicRegion` inlined at 122, `TouchPosition` declared at 138): `if (!m_bActive) ... else ...` in
`CWidgetRegionHydraulics::Update`. `CPlantMgr::Update` the same: `if (!(++n & 31)) Call(false); else Call(true);`, the
line of each inlined call tells which came first.
