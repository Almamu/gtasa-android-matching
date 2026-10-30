# Minimum of three components picked by address

Family: 4.6

**Symptom:** the original keeps a local vector's components in stack slots and picks the smallest by selecting
their addresses, then loads once; ours promotes the vector to registers and uses `vmin`/selects.

**Try:** write the nested comparison out, `d.x < d.y ? (d.x < d.z ? d.x : d.z) : (d.y < d.z ? d.y : d.z)`, instead
of `MIN(MIN(d.x, d.y), d.z)` (`CCamera::CameraColDetAndReact`). With the macro, early SimplifyCFG merges both copies
of the inner `MIN` into one address select plus a load, which tells SROA that loading through the select is safe, so
the vector gets promoted; the written-out form leaves the components on the stack.
