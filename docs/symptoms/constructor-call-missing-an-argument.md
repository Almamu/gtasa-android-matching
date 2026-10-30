# A constructor call that leaves an argument out

Family: 4.4

**Symptom:** A `new CTaskX(...)` passes its arguments through conversions that don't fit the locals' types (a float
local tested `!= 0` for a `bool` parameter, an `int` converted to `float`, a `float` to `int`), and the last argument
is a static nobody loaded.

**Try:** The original's call skips one argument, so each following one lands in the next parameter (converted) and
the last comes from a default argument: `CTaskComplexFleeAnyMeans::CreateTask` leaves out `m_bAttackWhileFleeing`,
and `fEntityPosChangeThreshold` defaults to `CTaskComplexSmartFleeEntity::ms_fEntityPosChangeThreshold`. Map each
argument register or stack slot to the local it was loaded from before assuming the locals are in parameter order.
