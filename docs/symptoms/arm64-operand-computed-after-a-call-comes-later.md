# arm64 computes an operand after a call: it comes after the call's term in the source

Family: 4.6

**Symptom:** in `a + (b - a) * f(x)`, ours computes `b - a` before the `sinf` call (and keeps it in a callee-saved
register), the original after it, keeping `a` and `b` instead; or a constant/global multiplied with a call's result is
loaded before the call in ours, after it in the original. The whole right-hand side often has one column (a macro).

**Try:** write the call's term first: `startFOV + ((CMaths::Sin(...) + 1.0f) * 0.5f) * (newFOV - startFOV)`,
`lessFOV += (...sine term...) * pS->gLessFOV`, `(MIN(t, 1000.0f) / 1000.0f) * CMaths::Sin(...)`. clang evaluates
operands left to right and nothing moves pure arithmetic across a call later. Camera.cpp's DW cameras (PlaneSpotter,
CamManCam, HeliChase), `ProcessPedsDeadBaby`; the same for one `Front = CVector(-cos * cos, -cos * sin, sin);` whose
three stores come after the last call (`Process_Rocket`, `Process_FollowPedWithMouse`).
