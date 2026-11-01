# Global reloaded after a call between its assignments

Family: 4.3

**Symptom:** the original stores a global, calls something, then reloads the global for a `+=`; ours keeps the
value in a register and stores once (or stores later). The call between them is one the source made before the
`+=`: a call that can write memory (`rand()`) forces the reload, a `readnone` one (`sinf` with `-fno-math-errno`,
which instruction selection also schedules freely) doesn't.

**Try:** find the call between the store and the reload in the original and move its statement before the `+=`. In
`CWaterLevel::RenderWater` the inlined `GetRandomNumberInRange` calls are on lines 2247 and 2248: both random
numbers are assigned first (`HighLightU = Random(); HighLightV = Random();`), then `HighLightU += Sin(Arg) * 0.1f;
HighLightV += Cos(Arg) * 0.1f;` (both `*` at the same column).
