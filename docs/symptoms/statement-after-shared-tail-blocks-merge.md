**Symptom:** two branches end in the same inlined code (here `RenderQueue::ApplyQueued` from a queue macro), the
original jumps from one into the other's copy (`b` into the middle of the twin), ours keeps both copies and the
function is tens of bytes longer.

**Try:** move any statement that follows the shared tail in one branch to before it. `EmuShader::AssignShader`
cleared `newRenderFlags &= ~1` after queueing the alpha test; written first in its branch (where the line table puts
it), the two `ApplyQueued` tails merged and the function matched (992 → 936 bytes).
