# Member loaded before the first test of an `&&`

Family: 4.2

**Symptom:** in `(f > 3.0f && m_member.z < -0.8f) || (...)`, the original tests `f` first but loads the member before
that test (in its compare block the member's `vldr` comes before the constant's, and nothing else of the test moved),
lays the `||`'s second half out after the body, and is 8 bytes longer; ours loads the member after the `f` test and
keeps the second half inline.

**Try:** write the member test first, `(m_member.z < -0.8f && f > 3.0f)`: the load is then unconditional, the compiler
still tests `f` first, and machine sinking leaves the load at the top of the second block (`CPed::KillPedWithCar`'s
`m_vecDamageNormal.z` test; `&` instead of `&&` gives the same code). To check the idea first, move the load into the
block before the first test in the IR and compile that (`docs/decompiling.md`'s IR experiments).
