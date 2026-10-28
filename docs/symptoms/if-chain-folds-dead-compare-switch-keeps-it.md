# The original compares a value it has just remapped

Family: 4.1

**Symptom:** the original remaps a parameter (13 to 0, 15 to 1) and later still compares it with 13. Ours drops
that test and the code behind it, so the function comes out much shorter.

**Try:** write the remap as a `switch` with no `default`, not an `if`/`else if` chain. Clang proves the later
compare dead after the `if` chain but not after the `switch`. In `CBike::BurstTyre`, the `if` chain made the
function 164 bytes shorter; the `switch` matches.
