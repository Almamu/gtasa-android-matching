# arm64: `cmp #C; b.ge` where ours has `cmp #C-1; b.gt`

Family: 4.2

**Symptom:** armv7 matches; on arm64 one compare against a constant differs by one with the other condition (the
original `cmp w8, #0x3e4; b.ge`, ours `cmp w8, #0x3e3; b.gt`), everything else aligned. InstCombine canonicalises
`x >= 996` to `x > 995`, so the original's IR still had `x < 996` with the branch taken on its negation.

**Try:** the negated test: `if (!(CGeneral::GetRandomNumberInRange(0, 1000) < 996))` in
`CTaskSimpleCarDrive::ProcessArmBopping` (TaskCar.cpp; an empty `if (x < 996) ; else ...` gives the same code). The
same function's other `>= 996` test is `cmp #0x3e4; b.lt` in both builds, so check each site.
