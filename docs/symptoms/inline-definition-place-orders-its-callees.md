# An inline function's definition place orders its callees

Family: 4.10

**Symptom:** a function matches except for an in-unit tail call or branch, and `llvm-nm` shows an out-of-line
callee placed earlier in our `.text` than in the original's (`CPedGroupIntelligence::FlushTasks` came right after
`SetTask` instead of after `ProcessIgnorePlayerGroup` and `CPedGroups::GetPedsGroup`).

**Try:** a function lands where it is first referenced, and a reference inside an `inline` function's body counts
where that body is defined, not where the inline is first called. `defsites.py` put the inline
`CPedGroupIntelligence::ComputeDefaultTasks` (FlushTasks's first caller in our draft) at line 1619, after
`ProcessIgnorePlayerGroup`: moving its definition there, and moving the `EVENT_DANGER` case after
`EVENT_PLAYER_COMMAND_TO_GROUP` in `CGroupEventHandler::ComputeEventResponseTasks` (which placed
`ComputeResponseDanger`), gave the original's symbol order. Compare the two objects' `llvm-nm | sort` lists.
