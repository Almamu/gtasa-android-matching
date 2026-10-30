# Two inlined setters' stores in the other order

Family: 4.3

**Symptom:** two stores from inlined setters on the same object (`vstr` of a converted value, then `str` of an int)
come out in the opposite order to ours at the end of a function. Everything else matches.

**Try:** swap the two calls. The machine order can be the reverse of the source order, so check the DWARF instead
of guessing: `llvm-dwarfdump -c --name=MANGLED` gives each inlined setter's `DW_AT_call_line`. In
`CAECollisionAudioEntity::ReportWaterSplash(CPhysical *, float, Bool8)` the original calls `SetAudioEvent` (line 550)
before `SetClientVariable` (line 551), but its code stores the client variable first.
