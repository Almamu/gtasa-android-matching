# A switch's pointer lookup table shows which case reads which global

Family: 4.10

**Symptom:** a unit whose functions all match differs in `.rel.dyn`: `R_ARM_ABS32` relocations in `.data.rel.ro`
name the same globals in another order (`ms_fHangingOffsetHorz, ms_fHangingOffsetHorz, ms_fAtEdgeOffsetHorz, ...`).
SimplifyCFG turned a switch that assigns from globals into a table of their addresses; the code only indexes it.

**Try:** read the table from the original's relocations (`readelf -rW`, index = case value minus the first case) and
regroup the switch's cases to match: in `CTaskSimpleClimb::ProcessPed` grab and pull-up use the hanging offsets,
stand-up and vault the at-edge ones, and only the finished states the stand-up/vault offsets. This is a logic fix
`funcdiff.py` can't see.
