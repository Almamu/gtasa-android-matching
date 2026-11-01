# The found action inside a search loop sets the unrolled compares' polarity

Family: 4.5

**Symptom:** a fully unrolled search (`for (i = 0; i < 13; i++) if (slot[i].ammo > 0) break;`) matches except that
the first two copies' compares are `cmp #0; ble` / `cmp #1; blt` in the other order.

**Try:** do the found action inside the loop (`if (...) { SetCurrentWeapon(i); break; }` then `if (i == 13)` for the
not-found case) instead of testing `i < 13` after the loop, and read the field directly when the line table has no
inlined getter (`CTaskComplexDestroyCar::ControlSubTask`; the columns put the call one tab deeper than the not-found
call).
