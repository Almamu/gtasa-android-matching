**Symptom:** a short search loop over a two- or three-entry array (`while (i < 2 && !used[i]) i++;`) is fully
unrolled in ours and stays a loop in the original.

**Try:** the array test before the bound, `while (!used[i] && i < 2)` (it reads one past the array on the last
step, as the original does). `CMenuSystem::SwitchOffMenu` and `InputStandardMenu` matched that way.
