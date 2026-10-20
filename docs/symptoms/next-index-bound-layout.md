**Symptom:** an `if (x < 1) x++;` (or `x <= 0`) gives the right instructions but the enclosing `else` block is laid
out after the function's tail in the original and inline in ours.

**Try:** the bound written against the next index, `if (x + 1 < 2) x++;` (`CLoadingScreen::DoPCScreenChange`: the
next splash of `m_aSplashes[2]`). It changes the branch weights the block placement sees.
