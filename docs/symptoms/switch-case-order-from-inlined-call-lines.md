# A dispatch switch's case order, from its callees' call lines

Family: 4.10

**Symptom:** a unit whose functions all match has calls between its own functions (`b.w`/`bl` the assembler
resolves inside `.text`) that differ, and `llvm-nm -n` of ours and the original show some handlers in other places:
clang creates each `llvm::Function` at its first reference, so a dispatcher's `switch` of calls sets the order of the
handlers defined after it, and a case in another place moves its handler.

**Try:** read the original's case order off the line table: `tools/locals.py` lists the inlined handlers with their
call lines, and the rows before each `b.w`/`bl` of `tools/lines.py` give the others; sort the case groups by those
lines. `CEventHandler::ComputeEventResponseTask` (#116): `EVENT_VEHICLE_TO_STEAL` (line 889) after
`EVENT_PED_ENTERED_MY_VEHICLE`, `EVENT_SEEN_COP` (927) right after the `ACQUAINTANCE_PED_HATE/DISLIKE` group,
`EVENT_COP_CAR_BEING_STOLEN` (1011) after `EVENT_VEHICLE_ON_FIRE`, `EVENT_FIRE_NEARBY` (1044) before
`EVENT_SEEN_PANICKED_PED`; the three functions whose branches differed then matched.
