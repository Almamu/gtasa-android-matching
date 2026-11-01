# Spilled vector components stored from one zero register: the locals are uninitialised

Family: 4.11

**Symptom:** a loop function keeps "best so far" vectors on the stack. The original stores one `movs r1, #0` to
every slot before the loop (the loop counter's zero and five float components) and one component (a `.z` kept in a
VFP register) is never set before the loop; ours materialises `movs r1, #0` again per component and loads `0.0`
into the VFP register, 12 bytes longer.

**Cause:** the original's vectors are declared without an initialiser (`CVector vecBestPosition,
vecBestPositionCar;`): after SROA each component's loop phi starts at `undef`, the register allocator spills the
undefined values with whatever the register holds (the counter's zero), and the component that stays in a register
gets no instruction at all. `CVector v(0.0f, 0.0f, 0.0f)` gives each spilled component its own zero constant. In
`CPed::PositionAnyPedOutOfCollision` (#154) this took the function from 568 to the original's 556 bytes; the DWARF
lists both vectors with no location, so it says nothing either way.

**Try:** when a component the code reads after the loop is never initialised in the original (a register with no
definition on the entry path), drop the vector's initialiser.
