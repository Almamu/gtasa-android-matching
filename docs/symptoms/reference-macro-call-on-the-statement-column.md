# A CleanUpOldReference call on the statement's column is a macro with an `if`

Family: 4.4

**Symptom:** a `p->CleanUpOldReference(&p)` (or `RegisterReference`) call sits at the statement's column in the line
table, not the method name's (`tools/lines.py --cols`), sometimes with the null test and a load after the call on the
same row; ours has the call at the method name's column. Bytes may already match, or a load the original keeps
(`CGameLogic::Update`: in two of three copies, the vehicle pointer and status byte reloaded before
`SetStatus(STATUS_ABANDONED)`, so the test wasn't if-converted) is gone in ours.

**Try:** `CLEAR_REFERENCE(p)` from `Core/Entity.h` (`if (p) { (p)->CleanUpOldReference((CEntity **)&(p)); }`; the name
is unconfirmed). Every token of a macro takes the expansion's column. The `if` matters even where the pointer is known
non-null and the test folds later: its join makes GVN PRE the next statement's load (a row-less load after the call,
continuing the call's row), and the join's pointer is then a phi whose incoming value went through GVN's
nonlocal `inttoptr` coercion, so a later block's field address no longer must-alias the test's and its loads stay
(`-debug-only=gvn`: "GVN REMOVING PRE LOAD", then "clobbered by store"). Seen in gamelogic.cpp (Update,
RestorePlayerStuffDuringResurrection) and remote.cpp (TakeRemoteControlOfCar).
