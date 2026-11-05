# arm64: a fully inlined call's DW_AT_call_line places a statement with no rows

Family: 4.11

**Symptom:** a constructor's last stores come out in another order on arm64 (`CTrain::CTrain`: the original stores
0x4f8, the status bits, the two linked pointers, the physical flags, then the cruise speed; ours almost the reverse),
and permuting the IR's stores doesn't reproduce it. One of the stores is an inlined setter (`SetStatus`) whose code
has only the header's rows, so the line table doesn't say where the call was.

**Try:** `tools/locals.py` on the function: the inlined call's `DW_AT_call_line` (210 here) still places the
statement, between the pointers (208) and the autopilot line (212). With `SetStatus(...)` moved there (and the
chained assignments lines 208 and 212's columns show) both constructors matched.
