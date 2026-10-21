**Symptom:** a constructor's run of zeroed members compiles to one `vst1`/memset-like store in ours, while the original
stores them one by one (`str rN, [r4, #...]`) and only merges a neighbouring run of non-zero constants into a `vst1`
from the constant pool.

**Try:** interleave the zero assignments with the non-zero ones as the line table orders them: clang merges only
zeroed members that are adjacent in the source. `CPlane::CPlane` sets `m_TakeOffDirection`, then the two flight
directions (zero), then the three heights (15, 25, 20); the three heights and the take-off direction become the
`vst1`, the flight directions stay separate stores.
