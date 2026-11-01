# A loop's invariant loads hoisted only when their use comes before the first exit

Family: 4.2

**Symptom:** the original loads a loop-invariant vector (the camera position, through `GetPosition()`'s
matrix-or-placement select) once before the loop; ours loads it inside the loop, after the first early exit, because
the only use is on the path past that exit (InstCombine sinks the loads there, and LICM can no longer hoist them).

**Try:** test the condition that uses the invariant value first: in `CActiveOccluder::IsPointBehindOccluder`
`if (DotPr * DotPrCam >= 0.0f || CMaths::Abs(DotPr) < Radius) return false;` (the inlined `Abs` is on a later line
than the test, 952 against 947) puts `DotPrCam`'s loads before the first branch, and the machine code still tests
`Abs` first. It matched the function, and its inlined copies in `IsEntityOccluded` (64 bytes shorter) and
`IsPositionOccluded`.
