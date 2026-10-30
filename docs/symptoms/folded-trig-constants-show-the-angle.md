# Folded sin/cos constants with other last bits

Family: 4.6

**Symptom:** an unrolled loop's `CMaths::Sin`/`Cos` of constant angles fold to literal pool floats, and ours has
different ones (`-0.70710683` against `-0.70710689`), or the same set used in other places (X's multiply takes the
constant Y's takes in the original).

**Try:** compute the candidates in Python with float32 rounding at each step (`struct.pack('f', x)`) for each way of
writing the angle, and compare with the original's pool: in `CPlayerCrossHair::Render` only `Rotation + Four * (PI /
2.0f)` gave the original's five values (`Rotation - Four * ...` gives four), and then X used `Sin` and Y `Cos`.
