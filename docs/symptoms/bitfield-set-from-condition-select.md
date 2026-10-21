**Symptom:** a one-bit field set from a condition is a select in the original (`bic r, flags, #bit` then
`it ne; orrne r, flags, #bit`) and a shift-and-insert in ours (`lsrs`, `bfi`, `eor`).

**Try:** an `if`/`else` that assigns `true` and `false`, not `bf = a && !b` or `bf = b ? false : a`
(`CVehicle::SetEngineOn`, seen in `CRemote::GivePlayerRemoteControlledCar`).
