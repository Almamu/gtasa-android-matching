# A static bool's tests and stores inverted, the static in .bss instead of .data

Family: 4.8

**Symptom:** a function-local `static bool8 X = true` that is set to `true`/`false` in two branches: our code
branches the other way (the blocks for `X` and `!X` swapped) and stores the opposite constants, and our `X` is in
`.bss` where the original's is in `.data` with the value 1.

**Try:** a non-constant store. With only constant stores, GlobalOpt shrinks the static to a flag meaning "not the
initial value" (in `.bss`); `X = !X` in one branch keeps the original variable (`CRadar::DrawYouAreHereSprite`:
`ToDisplayPlayer = !ToDisplayPlayer;` where it turns off, `= true` where it turns on; toggling in both branches
didn't match). Check the static's section in the original (`nm`: `d` vs `b`).
