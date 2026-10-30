# One commuted multiply after a shared damping call

Family: 4.6

**Symptom:** a vector integration matches except for one `vmul.f32`'s operand order; an extra timestep local before
`Pow` fixes it, but that local is absent from the DWARF. The `Pow` inline's call line belongs inside an earlier
branch even though the machine code has one shared call.

**Try:** put the damping multiply and its `Pow` in each return-force branch, using that branch's damping factor,
then integrate with `CTimer::GetTimeStep()` directly. In `CBouncingPanel::ProcessPanel`, the compiler merges the
three damping paths back into the original shared call and reproduces all 856 bytes without the extra local.
Hoisting the multiply out of the branches and selecting its factor first changes the later z-product's operand
order. The original `Pow`/`operator*=` call line is 538, immediately after the hanging-return update at 537.
