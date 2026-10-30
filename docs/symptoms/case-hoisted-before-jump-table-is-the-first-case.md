# The values set before a jump table belong to the first case

Family: 4.1

**Symptom:** the original sets a pair of registers (`mov.w r8, #6; movs r4, #0`) before a switch's range check and
`tbh`. Ours sets other values there, or sets them after the check, and one case block's constants move.

**Try:** move the case whose values the original sets up front to the top of the switch. In
`CPopulation::AddPedInCar` (`wip/Code/Peds/Population.cpp`), every order of the cop cases with the plain cop cars
(`NewPedType = PEDTYPE_COP; NewPedOccupation = COPTYPE_NORMAL`) first matched, and no other order did (`--cases`
over the five groups, 120 orders checked). The line table still fixes where the cases with calls go. So permute
only the cases with no lines, and keep the ones the line table places.
