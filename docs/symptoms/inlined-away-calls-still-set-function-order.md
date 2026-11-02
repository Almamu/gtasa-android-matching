# Inlined-away calls still set a unity build's function order

Family: 4.10

**Symptom:** a big unit (a unity build like `OSWrapperInt.cpp`) has many same-size functions that differ only in the
offsets of their branches to other functions of the same section (`b.w`/`bl` the assembler resolved, no relocation),
and the main `.text` holds the same functions as the original's in a slightly different order: a few small functions
(`AND_TouchInitialize`, `OS_ThreadSleep`, `GetThiz`, `GetJavaVM`, `TouchSense::getHapticsLevel`) sit at their own
definition in ours but right after some caller in the original. funcdiff can't say which function is out of place;
comparing the two objects' symbol order (`llvm-readelf -s` of `build/cc/...` and `build/split/obj/...`, sorted by
address) can.

**Try:** `tools/dwcmp.py lib/armeabi-v7a/libGTASA.so OBJ` over the whole object and read its `calls-missing`: clang
places a function where it's first referenced, and a call it inlines later still counts. The original called
`AND_TouchInitialize()` (empty) from `NVEventAppMain`, `OS_ThreadSleep` from `OS_SystemCheckPause` (we called
`usleep`), `AND_GetAppId()` from `OS_SystemGetAppId` (we had a copy of its body), `OS_BillingIsPurchased` from
`OS_BillingPurchaseRequest`, and `GetThiz()` (itself `return NVEventGetPlatformAppHandle();`) where we read the
global; fixing those calls moved 19 functions into place at once. A function defined inside its class (an inline
static member whose address is taken, `ANDThreadData::Destroy`) goes to a COMDAT section of its own instead of `.text`.
Also: a `TODO` that says "every source order gives the same" for a function whose only difference is a local branch
target was probably written while the layout was off (`NvFGets`' if/else order matched at once once it was right).
