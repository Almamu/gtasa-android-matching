**Symptom:** a long function (1 KB or more) with the right instructions but blocks, flag `phi`s and literal-pool
entries in another order, which no local reordering fixes.

**Try:** rewrite it from `tools/locals.py`'s list as it stands: every named local in its block, named constants
(`const float fSpeedInc = 0.0125f;` and so on), the `bool`s the code sets, a position taken once into a local that the
later code reads. `CTaskComplexWalkAlongsidePed::ControlSubTask` went from a dozen block differences to matching that
way, and `CTaskComplexBeInCouple::ControlSubTask`'s give-up test matched in size with the squared distance in its own
local.
