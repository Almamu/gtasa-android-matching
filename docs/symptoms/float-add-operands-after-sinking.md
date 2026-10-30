# Float add operands swapped after two branches merge

Family: 4.6

**Symptom:** Two branches that both add to the same value end in one shared `vadd` (the branches' adds were sunk
into their join), and its operands are the other way round from the original's (`vadd s4, s4, s20` against
`vadd s4, s20, s4`).

**Try:** Write the same expression shape in both branches. In `FrameUpdateCallBackWithVelocityExtractionSkinned`
`t.z += posn.z * (...)` / `t.z += posn.z` sank as `phi + vec.z`; `t.z = vec.z + posn.z * (...)` / `t.z = vec.z +
posn.z` gave the original's `vec.z + phi`. The original also loads `posn.z` once before the branch, which needs
`posn.z` to be the first thing read in both branches (`posn.z * (vec.z * 2.5f + 2.0f)`, not the factor first).
