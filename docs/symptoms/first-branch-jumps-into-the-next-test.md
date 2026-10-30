# The first branch jumps into the middle of the next statement

Family: 4.2

**Symptom:** after an `if` block that sets a flag, the original branches into the code that follows the `else` in
our draft (a `b` past the flag's re-test into its body), and is 4 bytes shorter; ours returns from the first block
or lays the two out as alternatives.

**Try:** no `else`: the later statements run after the first block too, and jump threading skips the test the
first block made true. `CPad::ProcessStoppie` matched with `if (IsDoubleTapped(...) == true) { bStoppie = true;
fStartStoppieTimer = 0.0f; } if (bStoppie) fStartStoppieTimer += ...; if (bStoppie && IsTouched(...) == true) ...`.
