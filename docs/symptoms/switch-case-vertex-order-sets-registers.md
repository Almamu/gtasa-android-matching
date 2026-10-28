# Switch cases that fill the same variables come out with other registers

Family: 4.9

**Symptom:** A `switch` sets the same handful of floats in every case. An example is the triangle tests' 2D
projections in `fVertex1A`..`fVertex3B`, chosen by `m_nPrincipalAxis`. Ours is the same size, but the registers
the cases load into, and the edge tests' operands, are permuted.

**Try:** Two things, in order.
- Inside each case, keep the statements in vertex-index order. In the cases that flip the winding, assign
  `fVertex3` from `m_nIndex2` before `fVertex2` from `m_nIndex3`, rather than reordering by the target.
- Then permute the order of the float declarations. They come from one line in the DWARF, so any order is the
  source's. `tools/permuter.py` with the declarations split one per line between the markers found it:
  - `ProcessLineTriangle` and `TestLineTriangle` matched with `float fVertex3A, fVertex1B, fVertex1A, fVertex3B,
    fVertex2A, fVertex2B;`;
  - `ProcessVerticalLineTriangle` matched with `fVertex1A, fVertex1B, fVertex3A, fVertex3B, fVertex2A, fVertex2B`.
