# A switch helper whose out-of-line and inlined copies want different case orders

Family: 4.1

**Symptom:** A small `switch` returning bools matches out of line with one case order but its inlined copies (in
callers that test the result) compare the cases in another order, and every order of the cases (or of an if-chain)
breaks one of the two.

**Try:** Write the cases that return a bool expression as `if (b) return false; return true;` (and `if (b) return
true; return false;`) instead of `return !b;` / `return b;`: `CWorld::CameraToIgnoreThisObject` then matched out of
line and in its three inlined copies, with `case 0: return true;` written out and the cases in order 0-3.
