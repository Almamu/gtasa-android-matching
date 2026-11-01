# A macro's two pointer arguments swapped: the DWARF registers say which is which

Family: 4.11

**Symptom:** a swap loop (`SWAPELEMENTS(a, b, size)` with locals `_l`, `_r`) matches only with the macro's
declarations reordered (`_r` before `_l`), which `tools/dwcmp.py` then flags (the DWARF lists `_l` first); the
vectorised copy's runtime alias checks and its end pointers come out in the other order.

**Try:** read the macro locals' location lists (`llvm-dwarfdump --name=FUNC --show-children`): in
`_rxSelectionSort` the original's `_l` lives in minKeyPtr's register and `_r` in elem's, so the call is
`SWAPELEMENTS(minKeyPtr, elem, elementSize)` with the macro unchanged; the DWARF's `t1` before `t0` then fixed the
body as `t1 = *_r; t0 = *_l; *_r = t0; *_l = t1;` (code and DWARF both match).
