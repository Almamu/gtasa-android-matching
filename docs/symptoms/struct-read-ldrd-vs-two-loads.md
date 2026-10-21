**Symptom:** an 8-byte header read from a buffer is one `ldrd` in ours, two `ldr` in the original (the second one
scheduled a few instructions later).

**Try:** `memcpy(&tag, pBuffer, sizeof(ColTag))` instead of a struct assignment from a cast pointer
(`tag = *(ColTag *)pBuffer`); `CFileLoader::LoadCollisionFile`.
