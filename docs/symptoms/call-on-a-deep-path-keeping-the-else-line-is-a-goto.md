# A deep path's call that keeps another branch's line is a goto into that branch

Family: 4.2

**Symptom:** a path deep inside an `if` ends in the `else`'s call: it falls into the else's `vmov r0, s0` and
`blx`, and the `vmov` keeps the else statement's own line and column (not line 0), so in the IR that path ran the
else statement's code, not a call of its own merged later (`DILocation::getMergedLocation` gives line 0 to copies
of different lines). The path also skips the tests that follow the inner `if` without testing a flag. Ours, with
the call written on that path (`SpeedFX(...); bUseSpeedFX = false;`), ties the code differently: one `blx` shared
by three paths, the other call cold or hot in the wrong place (`CPostEffects::Render`'s SpeedFX block: the
fFwdSpeed path into 2830's `SpeedFX(m_fSpeedFXManualSpeedCurrentFrame)`: idiff 0.962 to 0.973, and to 0.996 with
`or-short-circuit-flag-load-phi-from-jump-threading.md`'s fix of the block after it).

**Try:** `goto label;` on that path and the label on the else's statement (`else { label: SpeedFX(...); }`). Before
that, rule out a re-test of the condition the else belongs to: when the value that path stores can't be proven to
pass it (a clamp that may give 0), the original would show the test.
