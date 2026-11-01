# Switch lookup tables in another order in .rodata

Family: 4.10

**Symptom:** the unit's `.rodata` holds the same switch tables as the original's (`.Lswitch.table.N`) but in another
order, with the padding before a 16-byte-aligned table (more than 128 bits) in another place; every function
matches.

**Try:** the tables are made by the late SimplifyCFG pass, run over the functions in module order and over each
function's blocks in order; an inlined helper's switch makes its own table in each caller, and ConstantMerge then
keeps the *last* duplicate (`IsBetterCanonical` prefers any later `unnamed_addr` one), whose position is the
table's. So the order is decided by the last function that builds each table, and inside it by the order of the
blocks: `CCamera::SetZoomValueCamStringScript` had its `if` arms the other way round (the inlined
`SetZoomValueFollowPedScript` at line 14534, `GetArrPosForVehicleType` at 14540), which put the float table before
the int one. Check the inlined calls' lines with `tools/locals.py`.
