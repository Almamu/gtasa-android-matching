# Two `return false` exits, one with the zero set before the test

Family: 4.2

**Symptom:** the original sets the return register before a test (`mov.w r0, #0; it ne; cmpne ...; beq`) so that
one failing path jumps straight to the epilogue, and has a second `movs r0, #0` exit; ours merges both false paths
into one exit and is 4 bytes shorter.

**Try:** an early return instead of wrapping the body in the opposite `if`: `if (level == LEVEL_GENERIC ||
!bInMemory) return false;` then the body at the function's depth (the line table gives the body's statements
column 2). `CStreaming::StreamAmbulanceAndMedic` and `StreamFireEngineAndFireman` matched.
