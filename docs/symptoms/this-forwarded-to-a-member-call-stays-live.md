# `this` forwarded to another member call stays live

Family: 4.4

**Symptom:** a caller loads an object's address (`TheCamera`) and passes it in `r0` to a same-unit member function,
where the original leaves `r0` holding whatever was there; the callee's own code looks right and only passes its
`this` on to another member function, which doesn't use it either.

**Try:** call the inner function through the global object instead of through `this`
(`TheCamera.ConeCastCollisionResolve(...)` in `CCamera::CameraColDetAndReact`). Dead argument elimination then sees
that neither function reads `this` and passes `undef` at every call site in the unit, so the callers stop loading
the object: `CCam::LookBehind`, `CCam::LookRight` and `CCam::Process_Fixed` matched that way. A use as an argument to
an external-linkage callee keeps the parameter live even when that callee's `this` is dead.
