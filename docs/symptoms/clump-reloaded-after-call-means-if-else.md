# An argument reloaded after a call in another argument

Family: 4.4

**Symptom:** a call takes a ternary on another call's result as an argument, for example
`BlendAnimation(clump, group, GetFirstAssociation(clump, flag) ? A : B, 8.0f)`. The original loads `clump` again
after the inner call and selects the animation with `it eq; moveq`; ours loads `clump` once before the inner call,
keeps it in a callee-saved register and selects the other way round.

**Try:** an `if`/`else` with the outer call in each branch:
`if (GetFirstAssociation(clump, flag)) p = BlendAnimation(clump, group, A, 8.0f); else p = BlendAnimation(clump,
group, B, 8.0f);`. Clang merges the two calls into one with a select, and evaluates their arguments after the test.
`CWeapon::GenerateDamageEvent` matched that way (the DWARF puts the test on line 1404 and the call on 1407).
