# A loop bound read from another array with the same count

Family: 4.9

**Symptom:** a large function off by register allocation from the prologue (the original spills `this` and keeps a
count from the top of the function live, or spilled, to the end); a late loop counts down from that early count,
where ours uses a count loaded after a call.

**Try:** find which array's `n()` the late loop is bounded by: two arrays filled to the same size at different
times give the same count, but the compiler only knows the early one's value from its fill. In
`TextureDatabaseRuntime::SortEntries` the clean-up loop over `newThumbs` is `for (i = 0; i < sortedArray.n(); i++)`
(sortedArray filled before `qsort`, newThumbs after): with `newThumbs.n()` the function was 68 bytes short, with
`sortedArray.n()` it matches.
