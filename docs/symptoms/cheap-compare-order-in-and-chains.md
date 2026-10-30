# Cheap compares in an && chain moved ahead of loads and calls

Family: 4.2

**Symptom:** an `&&` chain whose machine order doesn't follow any obvious source order (`pos < 1`, then a pointer
state load, then `pos > 0`), or matches in branch order but with registers swapped: clang speculates cheap
compares (`i < 8`, `pos < 1.0f`) ahead of loads, so the order in the binary isn't the source's.

**Try:** every order of the operands (there are few): `SelectScreen::Render` and `Update` matched only with
`i == items.n() - 1 && renderLastAtBottom && i < 8` (with `i < 8` first the `n` load came out late, with the flag
last the y/alpha registers swapped); `SettingSelection::HandleInput` with `state == OSPS_ButtonPressed && pos >
0.0f && pos < 1.0f`. A flag tested before a virtual call (`flag && !IsScrolling()`) made clang tail-duplicate the
next block (8 bytes short); the original's `cmp r5, #0; it eq; cmpeq r0, #0` after the call came from
`!IsScrolling() && flag` (`SelectScreen::Update`).
