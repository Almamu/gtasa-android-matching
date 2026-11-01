# A statement written before a local array's declaration

Family: 4.3

**Symptom:** a function's entry block loads its globals' GOT entries in another order (the literal pool has two
entries swapped) and the first float set-up is scheduled differently, while the rest of the function matches; the
line table puts a store (or call) on a line *before* the declaration line of the function's local arrays.

**Try:** write that statement before the arrays' declaration, as the line numbers say: clang emits the arrays'
`llvm.lifetime.start` markers where they're declared, and a store before them stays before them in the entry block,
which changes the schedule. `CSprite::RenderBufferedOneXLUSprite` matched with `CSprite::m_bFlushSpriteBufferSwitchZTest
= false;` (line 340, column 43 for the qualified name) before `RwReal x[4], y[4], u[4], v[4];` (349); after the
declaration, no order of the following statements fixed it (permuter).
