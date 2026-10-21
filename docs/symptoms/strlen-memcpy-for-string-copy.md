**Symptom:** the original copies a string with `strlen` followed by `__aeabi_memcpy` of the length plus one; ours calls
`strcpy` (or the reverse).

**Try:** `memcpy(dst, src, strlen(src) + 1)` written out. Clang keeps `strcpy` as a call and only turns it into
`memcpy` when the source is a literal (then both give the same inlined copy). `CAnimManager::LoadAnimFile(const char *)`.
