# The ABS macro's compare lets the SLP vectoriser pair a dot product

Family: 4.6

**Symptom:** arm64 only: the original computes a dot product's `y` and `z` products as one `fmul v3.2s` (two `ldur d`
loads, then `mov s3, v3.s[1]`), ours with scalar `fmul`/`fmadd`, and the function is 4 bytes short. The result goes
through `CMaths::Abs(1.0f + x)`, and `tools/locals.py` lists no inlined `CMaths::Abs` in the original.

**Why:** LLVM 5's SLP vectoriser only starts from roots: stores, void calls and compares. `ABS(a)` (`a < 0 ? -a : a`)
puts an `fcmp` on the dot product's result, from which the vectoriser walks back and pairs `y*y'` with `z*z'`;
`CMaths::Abs` is `llvm.fabs`, which is no root.

**Try:** the `ABS` macro where the DWARF has no inlined `CMaths::Abs`. `CVehicle::ApplyBoatWaterResistance`
(Vehicle.cpp) matched both builds with `fDragDv = 1.0f / ABS(1.0f + fDragDv);`.
