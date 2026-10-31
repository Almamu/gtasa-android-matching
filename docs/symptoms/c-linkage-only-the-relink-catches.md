# A function with C linkage declared as C++: funcdiff matches, the relink doesn't

Family: 4.10

**Symptom:** every function of a unit matches with `tools/funcdiff.py`, but `make` with the unit under `src/`
differs from `.hash`/`.dynsym`/`.dynstr` on (extra symbols, everything after them shifted).

**Try:** check the linkage of what the unit calls: `llvm-nm -D lib/armeabi-v7a/libGTASA.so | grep NAME` shows an
unmangled `T NAME` for a C function. funcdiff ignores call targets, so a C++ declaration of a C function (mangled
name) still counts as matching. `AEAudioHardwarePC.cpp` declared OpenAL Soft's Android additions `AudioSetHRTF` and
`PauseOpenSLES` outside `extern "C"`; in `AL/alc.h`'s `extern "C"` block the build was identical.
