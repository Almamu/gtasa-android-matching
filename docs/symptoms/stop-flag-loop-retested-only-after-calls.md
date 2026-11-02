# A `while (!flag)` loop that re-tests the flag on some paths only

Family: 4.5

**Symptom:** a worker loop goes back to waiting from some paths without testing its stop flag, and from others
(after a call) reloads and tests it first (`ldrb r0, [r4, #0x1c]; cbz r0, wait`); every path that sets the flag jumps
straight to the exit. It looks like `for (;;)` with a `break` on a few paths (`TouchSense::run`, TouchSenseImm.cpp).

**Try:** `while (!m_stopThread)` with no breaks but the one the line table shows, and `m_stopThread = true;` (no
`break`) where the loop ends. GVN knows the flag is still false on paths that only store to other fields since the
last test, and true right after the store, so jump threading drops the loop test on exactly those paths; a call that
may write it keeps the re-test. The line table gives it away: the loop's line (`429:2`, `while`) and the flag's load
on it, with the body one tab deeper (#806).
