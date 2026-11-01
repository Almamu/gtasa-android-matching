# A 0 result kept in a callee-saved register across a call

Family: 4.2

**Symptom:** two arms each call the same function with different constant arguments; the original merges the calls
after register allocation (branch folding: each arm stores its own arguments, one shared `bl`), keeps the zero it
used for the arguments in `r4` across the call and returns it, or 1 after `cmp r0, #0; it eq; moveq r4, #1`. Ours
tail-duplicates the return (`ittt eq; moveq r0, #1; addeq sp; popeq`) and materialises the 0 again. Both keep the
two calls apart in IR: what differs is which edge carries the constant.

**Try:** the early exit inside each arm and the other value at the end of the scope: `if (Call(...)) return false;`
in both arms, then `return true;` before the scope's `}` (`CPed::OurPedCanSeeThisEntity`; the calls' column says
they aren't negated). Each call block then branches straight to the return on a hit, so the phi's 0 is copied in
that block and coalesced with the arguments' zero. `if (!Call(...)) return true;` per arm sends both edges through
the scope's lifetime-end blocks instead.
