# A loop bound tested with != keeps one counter phi

Family: 4.5

**Symptom:** an inner `for (n = 0; n < count - 1; n++)` inside a loop that decrements `count` gives the outer loop
a second phi for `count` (an extra spill, the inner exit compared with `count - 1` in a register); the original
compares the inner counter with `count` itself and keeps one `count - 1` on the stack for the outer test.

**Try:** `n != count - 1`. With `<`, IndVarSimplify's LFTR rewrites the exit test against a new IV for
`count - 1` (`%indvars.iv`); an `icmp ne` exit needs no LFTR and LSR then folds the bound into the counter.
`_rxSelectionSort` matches this way, but its line table's column for the `-` (41) fits `<` better than `!=`
(42), so it is marked FAKEMATCH: **unconfirmed**; check another loop of the same shape before relying on it.
