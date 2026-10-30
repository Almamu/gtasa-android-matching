# An `&&` of a small-int test and a null-pointer test: the body is placed far away

Family: 4.2

**Symptom:** `if ((mipLevel == 0) && (raster->cpPixels == NULL)) { ...; return TRUE; } break;` puts the body after the
rest of the function, with `movs r5, #0; b ret` as the fall-through; the original tests the same two things in the
same order but falls through into the body, with the null test if-converted into the first one
(`lsls r0, r5, #0x18; mov.w r5, #0; itt eq; ldreq.w r0, [r8, #4]; cmpeq r0, #0; bne ret`). The size is off by tens
of bytes from the layout alone.

**Try:** the pointer test first: `if ((!raster->cpPixels) && (mipLevel == 0))`. The code still tests `mipLevel` first,
but the branch weights change and the body follows. The line table said so: the `itt` block carries the column of
`raster` (left) and the `lsls` that of the `&&` (`_rwOpenGLRasterLock`, baintogl.cpp line 612). `&` instead of `&&`
also matched, but the columns contradict it.
