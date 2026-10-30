# Damping written in each early exit, not once after them

Family: 4.3

**Symptom:** a pair of scaled vectors (`m_vecTurnSpeed *= 0.9f; m_vecMoveSpeed *= 0.9f`) before several returns comes
out vectorised over other lanes in ours (move.z with turn, instead of move.xyz then turn.x).

**Try:** write the scaling in each early-exit path (codegen tail-merges the copies), turn first
(`CVehicle::CanPedJumpOutCar`).
