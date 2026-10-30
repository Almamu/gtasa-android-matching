# A flag set in switch cases tested with `cmp r0, #1`

Family: 4.8

**Symptom:** a value set to 0 or 1 in a `switch`'s cases is tested afterwards with `cmp r0, #1; bne` where ours has
`cbz`/`cbnz`, and a later condition combines it with `ands r0, r3; cmp r0, #1`.

**Try:** the DWARF's locals: the flag was an `int32` (`fxSystemHitType`) compared `== 1` / `== 0`, next to an
unrelated `bool8 hasExploded` declared later (`CObject::ObjectDamage`). Locals whose location lists switch between
constants 0 and 1 at the points the code sets the flag name it.
