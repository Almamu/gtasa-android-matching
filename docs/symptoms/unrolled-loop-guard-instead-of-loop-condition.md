# Unrolled loop exits paired one iteration off: a guard instead of the loop condition

Family: 4.5

**Symptom:** a fully unrolled copy loop whose exits alternate `cmp rN, #k+1; ... blt` and a `beq` on the flags of a
`subs rX, rN, #k`, one iteration out of step with the original (ours `beq` where it has `blt`, same size).

**Try:** the second exit test as an `if` inside the body instead of in the `for` condition: `for (i = 1; i <= 10;
i++) if ((n - i) >= 0) {...}` rather than `for (i = 1; i <= 10 && n - i >= 0; i++)`. The line table shows it: the
compares sit on an `if(` line inside the loop (`CAEAudioHardware::GetBeatInfo`, 1393:8 and 1428:9 with the
subtraction at col 19/20). A `break` form (`if (n - i < 0) break;`) was worse.
