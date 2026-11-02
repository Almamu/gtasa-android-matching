# Byte stores merged into one word fill the line table's gaps

Family: 4.3

**Symptom:** a run of stores to one object comes out in another order (a byte store scheduled after a float store
instead of before it), and the run ends in one 32-bit store that covers four byte fields. The line table has gaps
between the statements that do have rows (147, 149, 152 with nothing at 148, 150, 151).

**Try:** the merged byte stores have no rows of their own, so they can sit in those gaps. Put them there, one per
missing line, and check the merged store's column (it takes one of the merged stores' locations).
`CRemote::GivePlayerRemoteControlledCar` and `TakeRemoteControlOfCar`: `TempAction = 0; DrivingMode = 0;
CruiseSpeed = ActualSpeed = 9; Mission = 0;` then, after a blank line, `OldLane = NewLane = 0;` (the word store's
column is the inner `=`, as in the original). `tools/permuter.py --exhaustive` found the order.
