# The other operand of an equality, read later

Family: 4.9

**Symptom:** The original loads a value on its own on the path where two pointers compared equal, with a
`mov r0, r2` (a phi of the other operand) before it jumps to a switch. Ours hoists that load, and the other path's
load of the same global, into the compare block. That makes ours a few instructions shorter. Changing the
compare's operand order or the statement order doesn't help.

**Try:** Read the other operand of the comparison later in the function. In `CHud::DrawVehicleName` and
`DrawAreaName`, case 4 sets the name to print from `m_pLastVehicleName` (`m_pLastZoneName`), not from the current
name. After the `if (m_pVehicleName != m_pLastVehicleName) { ...; m_pLastVehicleName = m_pVehicleName; }`, that
read is the stored value on one path and the loaded `m_pLastVehicleName` on the other. The resulting phi keeps
SimplifyCFG from hoisting the two paths' common load. Look for a `mov` between two loaded values on the "equal"
path.
