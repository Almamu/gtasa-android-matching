**Symptom:** ours keeps a member's address in a register (`add.w r1, r4, #0x58`) and later stores through it
(`vstr s0, [r1]`), where the original stores with an immediate offset (`[r4, #0x58]`) every time. In the IR it is a
`phi` of two identical GEPs: SimplifyCFG sank the two branches' stores to the same member into one.

**Try:** make one branch a read-modify-write of the member: `if (c) m_currTime = A; else m_currTime += dt;` rather
than `m_currTime = dt + m_currTime;` (`FxSystem_c::Update`). Check the IR (`tools/cc.sh ... -S -emit-llvm`) for
`phi float*`.
