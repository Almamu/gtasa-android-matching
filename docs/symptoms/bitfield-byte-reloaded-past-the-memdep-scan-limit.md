# A bitfield byte is reloaded before its last write (GVN's scan limit)

Family: 4.8

**Symptom:** a long constructor is a few dozen bytes longer than the original: a bitfield byte is loaded early, then
reloaded and masked again much later, where the original loads it once and stores it once (`& 0x80`).
`-mllvm -memdep-block-scan-limit=N` with N a little above 100 gives the original's code (diagnostic only).

**Try:** another field of the same byte written in between. GVN's MemoryDependence stops scanning after 100
instructions; a write halfway splits the distance into two short hops that are both forwarded. The column of the
original's first load names the first field written (a field name's length shows in the column). `CVehicle::
CVehicle` matched with `OverrideLights = 0;` first (line 297, column 17), `BombOnBoard = 0;` in the middle and
`WinchType = 0;` last. Leftover blocks from deleted empty loops don't split the scan: GVN merges them first.
