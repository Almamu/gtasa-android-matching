**Symptom:** a vector copied into a matrix row or other struct. The original copies three words with `ldm`/`stm`;
ours loads a `d` register and a word (`vldr d16` + `ldr`), and the source vector's stack slot moves to an 8-byte
boundary, which can grow the frame and spill a register around it.

**Try:** three component assignments, `m.xx = v.x; m.yx = v.y; m.zx = v.z;`, instead of `m.GetRight() = v`
(`ProcSurfaceInfo_c::AddObject`). The whole-vector assignment is a 12-byte copy that's lowered with the `d` register.
