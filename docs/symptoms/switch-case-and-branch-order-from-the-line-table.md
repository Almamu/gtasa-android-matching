# Case and if/else order from the line table decide a predicated call

Family: 4.1

**Symptom:** a same-size function differs only where a short block with a call is if-converted (`itt ne;
addne; blne`) in ours and branched around in the original (`beq join; add; blx; b join`), or where one spill is
scheduled one instruction later.

**Try:** order the switch cases and if/else arms as the line table does, even when the layout already agrees.
`CTaskSimpleSwim::ProcessSwimAnims` matched once its cases followed the original's lines (JUMP first, then DIVE,
UNDERWATER, BREAST, CRAWL, IDLE last), the DIVE/BREAST/CRAWL cases were written `if (m_nSwimAnim != X) { blend }
else { ... }` (the blend lines come first) and the first test was `if (!m_bAddedIdleAnim) { ... } else if (...)`;
`ProcessSwimmingResistance`'s spill moved into place with the JUMP case before DIVE. Use `tools/lines.py` without
`--obj` and read the line numbers in address order: a block at a high line laid out early is a later case.
