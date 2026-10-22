**Symptom:** `funcdiff` says a function matches but `make` differs by a few bytes in its literal pool: two GOT entries
(two globals read in the same expression) are in swapped order.

**Try:** the operand order of a macro that reads both globals, such as `MAX(a, b)` (it evaluates each operand twice
and the first use orders the pool): `MAX(CWeather::CloudCoverage, CWeather::Foggyness)` in `CClouds::Render`'s moon
and star brightness, while its cloudiness line keeps `MAX(CWeather::Foggyness, CWeather::CloudCoverage)`. Compare
the relocations of ours and the piece in order (`llvm-objdump -dr`, the `R_ARM` lines inside the function); entries
for the unit's own statics show up only in ours, since the piece has them resolved.
