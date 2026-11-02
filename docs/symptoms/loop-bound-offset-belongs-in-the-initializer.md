# A loop-bound offset belongs in the named initializer

Family: 4.8

**Symptom:** a float-to-integer conversion is sunk past an outer loop guard in the reconstruction, but the
original computes it before the guard. The original's named local has no DWARF location, while the draft gives
it the conversion's register or spill slot. In `CWeather::AddRain`, moving the conversion in optimized IR would
match, but the source placement alone does not prevent InstCombine sinking it.

**Try:** check whether the named local is the complete loop bound, including a constant offset. AddRain matches
with:

```cpp
const int32 Splash_Num = 15 + (int32)(CWeather::Rain * 2.0f);
// ...
for (j = 0; j < Splash_Num; j++)
```

The draft instead named only the conversion and used `j < Splash_Num + 15`. These are equivalent bounds, but the
IR starts with the addition in different blocks. In the draft, LICM/SimplifyCFG puts the addition in the outer
loop preheader; the subsequent InstCombine can sink its single-use conversion there. With the complete bound
in the initializer, the addition is initially beside the conversion before the guard, so that sink does not run.
The later loop rewrite creates both `converted > -15` and `converted + 14`, leaving multiple uses. The conversion
then stays before the guard, even when the later offset calculation moves into the preheader.

This also explains the DWARF: Splash_Num denotes the full bound, which is rewritten away, rather than the
conversion value that survives in a register and spill slot. Its extra location disappears in the matching
source. Convert the multiplication before adding 15; moving 15 inside the float-to-integer cast changes the
arithmetic and does not match.

The original conversion/multiply locations (1211:40 and 1211:55) also fit the longer initializer. A two-tab line
spelled `const int32 Splash_Num = 15 + (int32)(CWeather::Rain*2.0f);` reproduces both columns with the original
frontend. No second source use, helper or barrier is needed. The Windows compiler matches all 17 weather.o
functions, and grafting and relinking the object preserves the whole original ARMv7 library.
