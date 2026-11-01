# A store sunk with a sibling branch's stores: the else is an else-if with its own copy

Family: 4.3

**Symptom:** an if/else-if/else chain where the else-if branch stores `x = 0` and the else branch stores `x = 8000`
after a nested `if (!b) { message; }`: ours sinks the else-if's store together with the two jump-threaded 8000
stores into one store through a pointer phi (SimplifyCFG sinking; the address then lives in a register and a
pre-indexed load appears), 8 bytes longer; the original keeps the 0 store in its block and only merges the two
8000 stores (line 0).

**Try:** write the else as `else if (!b) { message; x = 8000; } else x = 8000;`: the message statements then sit
at the else-if body's depth in the line table's columns (no extra nesting level), and only the two 8000 stores
are merged. `CTaskComplexProstituteSolicit::ControlSubTask` (TaskGangs.cpp, lines 5227-5238).
