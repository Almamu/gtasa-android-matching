# A vector local filled member by member

**Symptom:** a CVector local passed by reference (here to `CWorld::ProcessVerticalLine`) is filled with the
original computing and storing x, then y, then z, reusing one VFP register; ours loads all three source values first
and stores them together at the end, or adds a `+ 0.0f` to x and y when the source adds a vector.

**Try:** assign the members one by one, from the raw values rather than through an accessor that returns a CVector:
`TestCoors.x = CoorX / 8.0f; TestCoors.y = CoorY / 8.0f; TestCoors.z = CoorZ / 8.0f + 1.0f;`
(`CTrainNode::GetLightingFromCollision`). `TestCoors = GetCoors(); TestCoors.z += 1.0f;` and
`TestCoors = CVector(x, y, z + 1.0f)` both scheduled the loads together.
