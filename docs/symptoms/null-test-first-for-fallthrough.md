**Symptom:** `if (x > 0.0f && p == NULL) { allocate }` matches except for the block layout. Ours puts the early exit
first (and duplicates the epilogue), where the original falls through into the allocation.

**Try:** swap the conditions so the pointer test comes first in the source: `if (p == NULL && x > 0.0f)`. The
code still tests `x` first, but the branch weights change (`FxSystemBP_c::SetBoundingSphere`).
