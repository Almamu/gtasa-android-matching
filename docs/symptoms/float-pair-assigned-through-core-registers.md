**Symptom:** ours carries a 2D vector's components in core registers (`vmov r0, s0`, selects and spills on `r`
registers, a bigger stack frame) where the original keeps them in `s` registers and sets them with `vmovne.f32`.

**Try:** assign the fields one by one instead of a whole-struct copy: `vec2DToLeft.x = 999.9f; vec2DToLeft.y =
999.9f;` rather than `vec2DToLeft = CVector2D(999.9f, 999.9f);`. The struct copy becomes an `i64`/`i32` memcpy that
keeps the values integers (`CCarEnterExit::GetNearestCarDoor`).
