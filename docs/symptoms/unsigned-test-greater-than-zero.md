**Symptom:** one more callee-saved register; the original tests an incremented `uint16` with `uxth rX, rX; cbz rX`
and reuses the truncated value for the size, while ours tests with `lsls r0, rX, #16` and keeps a second truncated
copy.

**Try:** `if (n > 0)` instead of `if (n)` (`CCollisionData::Copy`'s `nCompressedEntries`).
