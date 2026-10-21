**Symptom:** a float literal in the constant pool differs from the original's in the last bit (`0x3c75c28f` against
`0x3c75c290`); the code is otherwise identical.

**Try:** write the constant as the product the original folded, `0.15f * 0.1f` instead of `0.015f` (or a quotient,
`0.15f / 20.0f`); compute candidates with Python's `struct` to see which rounds to the original's bits
(`CHeli::ProcessFlyingCarStuff`'s rotor thresholds are fractions of the 0.15 full speed).
